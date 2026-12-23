#include "../include/peer_session_controller.h"
#include "../include/packets/packet_types.h"

#include <mutex>
#include <optional>
#include <stdexcept>
#include <thread>
#include <sys/epoll.h>
#include <unistd.h>

#include <tabcrypt.h>

#include <tablog.h>
#include <tablog_registry.h>

namespace ttp2 {
  PeerSessionController::PeerSessionController(const char *ip, int port, const std::span<const unsigned char> secret) {
    std::string name = "Peer - TTP2";
    tablog::TablogRegistry* registry = &tablog::TablogRegistry::getInstance();
    this->logger = std::make_shared<tablog::Tablog>();

    if (secret.size() != 0) {
      if (secret.size() != tabcrypt::KEY_SIZE) {
        throw std::invalid_argument("Wrong secret size");
      }
      
      this->encryptSecret = secret;
      this->decryptSecret = secret;
      this->useEncryption = true;
      this->useDecryption = true;
    }

    struct LoglevelConfig {
      std::string color = "";
      bool visible = true;
    };
    tablog::Tablog::LoglevelConfig debugConfig;
    debugConfig.visible = false;
    this->logger->configure(name, true, true, true, false, "", std::nullopt, debugConfig);
    registry->registerLogger(name, logger);

    this->createServerSocket(ip, port);
  }
  
  void PeerSessionController::networkingSession() {
    std::thread sendSessionThread([this]() {
        this->sendSession();
    });

    std::thread receiveSessionThread([this]() {
        this->receiveSession();
    });
 
    if (sendSessionThread.joinable()) {
      sendSessionThread.join();
    }

    if (receiveSessionThread.joinable()) {
      receiveSessionThread.join();
    }
  }
  
  void PeerSessionController::receiveSession() {
    static const int maxEvents = 100;
    epoll_event events[maxEvents];

    while (isConnected()) {
      int receivedEvents = epoll_wait(this->epollFd, events, maxEvents, 1000);
      if (receivedEvents == -1) {
        if (errno == EINTR) continue;
        break;
      }

      for (int index = 0; index < receivedEvents; ++index) {
        if (events[index].data.fd == this->receiveSocket) {
          auto [ip, port, packet] = receivePacketFrom();

          AddressedPacket addressedPacket;
          addressedPacket.ip = ip;
          addressedPacket.port = port;
          addressedPacket.packet = packet;

          {
            // INFO: Lock both mutex here.
            //       One is only for popReceivedPacket()
            std::lock_guard<std::mutex> lock(receiveMutex);
            std::lock_guard<std::mutex> popLock(popReceiveMutex);
            receivedQueue.push_back(addressedPacket);
          }
          receiveConditionalVariable.notify_one();
        }
      }
    }
  }
  
  void PeerSessionController::sendSession() {
    while (isConnected()) {
      {
        std::unique_lock<std::mutex> lock(sendMutex);
        sendConditionalVariable.wait(lock, [this] {
          return !this->sendQueue.empty() || !isConnected();
        });

        if (!isConnected()) {
          break;
        }

        if (this->sendQueue.size() > 0) {
          AddressedPacket addressedPacket = this->sendQueue.at(0);
          this->sendQueue.erase(this->sendQueue.begin());
          sendPacketTo(addressedPacket.ip, addressedPacket.port, addressedPacket.packet);
        }
      }
    }
  }

  void PeerSessionController::sendPacket(AddressedPacket addressedPacket) {
    {
      std::lock_guard<std::mutex> lock(sendMutex);
      sendQueue.push_back(addressedPacket);
    }
    sendConditionalVariable.notify_one();
  }
  
  PeerSessionController::AddressedPacket PeerSessionController::popReceivedPacket() {
    // INFO: Implement conditionalVariable wait here because if we popReceivedPacket at
    // index we already know a packet exists. If we do popReceivedPacket we want to wait
    // for the next one
    std::unique_lock<std::mutex> lock(popReceiveMutex);
    receiveConditionalVariable.wait(lock, [this] {
      return hasPacket() || !isConnected();
    });

    if (!isConnected()) {
      return PeerSessionController::AddressedPacket();
    }

    return popReceivedPacket(0);
  }

  PeerSessionController::AddressedPacket PeerSessionController::popReceivedPacket(int index) {
    std::lock_guard<std::mutex> lock(receiveMutex);
    AddressedPacket addressedPacket;
    if (receivedQueue.size() > index) {
      addressedPacket = this->receivedQueue.at(index);
      this->receivedQueue.erase(this->receivedQueue.begin() + index);
      return addressedPacket;
    }
    return addressedPacket;
  }

  int PeerSessionController::receiveQueueSize() {
    std::lock_guard<std::mutex> lock(receiveMutex);
    return this->receivedQueue.size();
  }
  
  bool PeerSessionController::hasPacket() {
    std::lock_guard<std::mutex> lock(receiveMutex);
    if (this->receivedQueue.size() > 0) {
      return true;
    }
    return false;
  }

  PeerSessionController::PacketInfo PeerSessionController::peekReceivedQueue() {
    return peekReceivedQueue(0);
  }

  PeerSessionController::PacketInfo PeerSessionController::peekReceivedQueue(int index) {
    PacketInfo packetInfo;
    if (receiveQueueSize() <= index) {
      return packetInfo;
    }

    std::lock_guard<std::mutex> lock(receiveMutex);
    AddressedPacket addressedPacket = this->receivedQueue.at(index);
    packetInfo.ip = addressedPacket.ip;
    packetInfo.port = addressedPacket.port;


    if (std::holds_alternative<ttp2::Packet::CommonPacket>(addressedPacket.packet.packet)) {
      ttp2::Packet::CommonPacket commonPacket = std::get<ttp2::Packet::CommonPacket>(addressedPacket.packet.packet);
      packetInfo.id = commonPacket.id;
      packetInfo.payloadType = commonPacket.payload;
    } else if (std::holds_alternative<ttp2::Packet::TdfsPacket>(addressedPacket.packet.packet)) {
      ttp2::Packet::TdfsPacket tdfsPacket = std::get<ttp2::Packet::TdfsPacket>(addressedPacket.packet.packet);
      packetInfo.id = tdfsPacket.id;
      packetInfo.payloadType = tdfsPacket.payload;
    }
    return packetInfo;
  }

  bool PeerSessionController::isConnected() {
    std::lock_guard<std::mutex> lock(connectedMutex);
    return this->connected;
  }
  
  void PeerSessionController::disconnect() {
    {
      std::lock_guard<std::mutex> lock(connectedMutex);
      logger->log(tablog::DEBUG, "Disconnect");
      this->connected = false;
    }
    close(this->sendSocket);
    close(this->receiveSocket);
    close(this->epollFd);
    sendConditionalVariable.notify_all();
  }
}
