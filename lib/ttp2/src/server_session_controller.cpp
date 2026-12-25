#include "../include/ttp2/server_session_controller.h"

#include "../include/ttp2/packet_types.h"

#include <tablog.h>

#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <ifaddrs.h>
#include <arpa/inet.h>
#include <thread>
#include <sys/epoll.h>

#include <tabcrypt.h>

namespace ttp2 {
  ServerSessionController::ServerSessionController(int serverSocket, int clientSocket, const std::span<const unsigned char> secret) {
    configureLogger("TTP2");
    this->serverSocket = serverSocket;
    this->clientSocket = clientSocket;

    if (secret.size() != 0) {
      if (secret.size() != tabcrypt::KEY_SIZE) {
        throw std::invalid_argument("Wrong secret size");
      }
      
      this->encryptSecret = secret;
      this->decryptSecret = secret;
      this->useEncryption = true;
      this->useDecryption = true;
    }
  }

  void ServerSessionController::networkingSession() {
    epollFd = epoll_create1(0);
    if (epollFd == -1) {
        logger->log(tablog::ERROR, "Failed to create epoll!");
    }

    clientEvent.events = EPOLLIN;
    clientEvent.data.fd = clientSocket;
    if (epoll_ctl(epollFd, EPOLL_CTL_ADD, clientSocket, &clientEvent) == -1) {
        logger->log(tablog::ERROR, "Failed to set epoll_ctl for client!");
        return;
    }

    std::thread receiveRequestSessionThread([this]() {
        this->receiveRequestSession();
    });

    std::thread sendResponseSessionThread([this]() {
        this->sendResponseSession();
    });
 
    if (receiveRequestSessionThread.joinable()) {
      receiveRequestSessionThread.join();
    }

    if (sendResponseSessionThread.joinable()) {
      sendResponseSessionThread.join();
    }
  }

  void ServerSessionController::sendResponseSession() {
    while (isConnected()) {
      std::unique_lock<std::mutex> lock(responseMutex);
      responseConditionVariable.wait(lock, [this] { return !responseQueue.empty() || !isConnected(); });

      if (!isConnected()) {
        return;
      }
    
      Packet::Packet firstResponse = responseQueue[0];
      responseQueue.erase(responseQueue.begin());

      int responseCode = sendPacket(clientSocket, firstResponse);
    }
  }

  void ServerSessionController::receiveRequestSession() {
    const int MAX_EVENTS = 100;
    while (isConnected()) {
      struct epoll_event incomingEvents[MAX_EVENTS];
      int eventCount = epoll_wait(epollFd, incomingEvents, MAX_EVENTS, 1000);
    
      for (int index = 0; index < eventCount; ++index) {
        int fd = incomingEvents[index].data.fd;
        if (incomingEvents[index].events & (EPOLLHUP | EPOLLERR | EPOLLRDHUP)) {
          sessionBuffers.erase(fd);
          close(fd);
          disconnect();
          continue;
        }
        if (incomingEvents[index].events & EPOLLIN) {
          Packet::Packet packet = receiveMessage(fd);
          if (packet.id == -1) {
            continue;
          }
          pushRequest(packet);
        }
      }
    }
  }
  
  void ServerSessionController::disconnect() {
    {
      std::lock_guard<std::mutex> lock(connectedMutex);
      close(this->clientSocket);
      connected = false;
    }

    responseConditionVariable.notify_all();
    requestConditionVariable.notify_all();
  }
}
