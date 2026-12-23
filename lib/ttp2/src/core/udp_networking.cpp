#include "../../include/core/udp_networking.h"

#include "../../include/helpers/asn1_decode.h"
#include "../../include/helpers/asn1_encode.h"

#include <bits/stdc++.h> 
#include <stdexcept>
#include <stdlib.h> 
#include <string>
#include <tablog.h>
#include <unistd.h> 
#include <string.h> 
#include <sys/types.h> 
#include <sys/socket.h> 
#include <arpa/inet.h> 
#include <netinet/in.h>

#include <tabcrypt.h>

namespace ttp2 {
  void UdpNetworking::createServerSocket(const char *ip, int port) {
    // INFO: configure receive socket
    if ((this->receiveSocket = socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK, 0)) < 0) {
      throw std::runtime_error("Failed creating the server socket"); 
    }

    struct sockaddr_in serverAddress;
    memset(&serverAddress, 0, sizeof(serverAddress)); 
      
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = inet_addr(ip);
    serverAddress.sin_port = htons(port);
      
    if (bind(this->receiveSocket,
        (const struct sockaddr *)&serverAddress,
        sizeof(serverAddress)) < 0 ) { 
      throw std::runtime_error("bind failed");
    }

    this->epollFd = epoll_create1(0);
    if (this->epollFd < 0) {
      close(this->receiveSocket);
      throw std::runtime_error("epoll_create1 failed");
    }

    epoll_event event{};
    event.events = EPOLLIN | EPOLLET;
    event.data.fd = this->receiveSocket;
    if (epoll_ctl(this->epollFd, EPOLL_CTL_ADD, this->receiveSocket, &event) < 0) {
      close(this->receiveSocket);
      close(this->epollFd);
      throw std::runtime_error("epoll_ctl failed");
    }

    // INFO: configure send socket
    this->sendSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if (this->sendSocket < 0) {
      close(this->receiveSocket);
      close(this->epollFd);
      throw std::runtime_error("Socket creation failed");
    }

    struct sockaddr_in sendAddress;
    memset(&sendAddress, 0, sizeof(sendAddress)); 
    sendAddress.sin_family = AF_INET;
    sendAddress.sin_addr.s_addr = inet_addr(ip);
    // INFO: put send port on port + 1 so that the recieving end can calc the port of the
    //       receiving peer that has send the request. This may not be perfect
    sendAddress.sin_port = htons(port+1); 

    struct timeval timeValue;
    timeValue.tv_sec = 1;
    timeValue.tv_usec = 0;
    if (setsockopt(this->sendSocket, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeValue, sizeof(timeValue)) < 0) {
      close(this->sendSocket);
      close(this->receiveSocket);
      close(this->epollFd);
      throw std::runtime_error("Set timeout socket option failed");
    }

    if (bind(this->sendSocket,
        (const struct sockaddr *)&sendAddress,
        sizeof(sendAddress)) < 0 ) {
      close(this->sendSocket);
      close(this->receiveSocket);
      close(this->epollFd);
      throw std::runtime_error("bind send failed");
    }
  }

  std::tuple<std::string, int, Packet::Packet> UdpNetworking::receivePacketFrom() {
    Packet::Packet packet;
    sockaddr_in clientAddress{};
    socklen_t clientLength = sizeof(clientAddress);

    ssize_t bytes = recvfrom(this->receiveSocket, nullptr, 0, MSG_PEEK | MSG_TRUNC, 
                             (struct sockaddr*)&clientAddress, &clientLength);
    if (bytes < 0) {
      logger->log(tablog::ERROR, "Error while receiving");
      return {"", -1, packet};
    }
    std::vector<unsigned char> buffer(bytes);
    bytes = recvfrom(this->receiveSocket, buffer.data(), buffer.size(), 0, 
                     (struct sockaddr*)&clientAddress, &clientLength);
    if (bytes < 0) {
      logger->log(tablog::ERROR, "Error while consuming packet");
      return {"", -1, packet};
    }
    
    char clientIP[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &(clientAddress.sin_addr), clientIP, INET_ADDRSTRLEN);
    uint16_t clientPort = ntohs(clientAddress.sin_port);

    uint32_t networkSize;
    if (this->useDecryption) {
      std::vector<unsigned char> decryptedBuffer(buffer.size() - tabcrypt::OVERHEAD);
      tabcrypt::Error status = tabcrypt::decrypt(this->decryptSecret, buffer, decryptedBuffer);
      if (status != tabcrypt::Error::None) {
        logger->log(tablog::ERROR, "Error when decrypting");
      }

      memcpy(&networkSize, decryptedBuffer.data(), sizeof(uint32_t));
      uint32_t derLen = ntohl(networkSize);
      std::vector<char> derBuffer(
          reinterpret_cast<const char*>(decryptedBuffer.data() + sizeof(uint32_t)),
          reinterpret_cast<const char*>(decryptedBuffer.data() + sizeof(uint32_t) + derLen)
      );

      packet = asn1::decode::Decode::decode(derBuffer);
    } else {
      memcpy(&networkSize, buffer.data(), sizeof(uint32_t));
      uint32_t derLen = ntohl(networkSize);
      std::vector<char> derBuffer(
          reinterpret_cast<const char*>(buffer.data() + sizeof(uint32_t)),
          reinterpret_cast<const char*>(buffer.data() + sizeof(uint32_t) + derLen)
      );

      packet = asn1::decode::Decode::decode(derBuffer);
    }
    
    // INFO: ACKNOWLEDGE
    const char *ackMessage = "1"; 
    sendto(this->receiveSocket, (const char *)ackMessage, strlen(ackMessage),  
            MSG_CONFIRM, (const struct sockaddr *)&clientAddress, clientLength);
    
    return {clientIP, clientPort, packet};
  }

  void UdpNetworking::sendPacketTo(std::string ip, int port, ttp2::Packet::Packet packet) {
    if (std::holds_alternative<ttp2::Packet::CommonPacket>(packet.packet)) {
      ttp2::Packet::CommonPacket commonPacket = std::get<ttp2::Packet::CommonPacket>(packet.packet);
      if (commonPacket.id == -1) {
        commonPacket.id = autoId;
        autoId++;
      }
      packet.packet = commonPacket;
    } else if (std::holds_alternative<ttp2::Packet::TdfsPacket>(packet.packet)) {
      ttp2::Packet::TdfsPacket tdfsPacket = std::get<ttp2::Packet::TdfsPacket>(packet.packet);
      if (tdfsPacket.id == -1) {
        tdfsPacket.id = autoId;
        autoId++;
      }
      packet.packet = tdfsPacket;
    }

    std::vector<unsigned char> encodedPacket = asn1::encode::Encode::encode(packet.packet);

    uint32_t dataLen = static_cast<uint32_t>(encodedPacket.size());
    uint32_t networkSize = htonl(dataLen);

    std::vector<unsigned char> finalBuffer;    
    finalBuffer.resize(sizeof(uint32_t) + encodedPacket.size());

    std::memcpy(finalBuffer.data(), &networkSize, sizeof(uint32_t));
    std::memcpy(finalBuffer.data() + sizeof(uint32_t), encodedPacket.data(), encodedPacket.size());

    if (this->useEncryption) {
      std::vector<unsigned char> encryptedBuffer(finalBuffer.size() + tabcrypt::OVERHEAD);
      tabcrypt::Error status = tabcrypt::encrypt(this->encryptSecret, finalBuffer, encryptedBuffer);
      if (status != tabcrypt::Error::None) {
        logger->log(tablog::ERROR, "Error when decrypting");
      }
      sendMessageTo(ip,
                    port,
                    reinterpret_cast<const char*>(encryptedBuffer.data()), 
                    encryptedBuffer.size()
                   );
    } else {
      sendMessageTo(ip,
                    port,
                    reinterpret_cast<const char*>(finalBuffer.data()), 
                    finalBuffer.size()
                   );
    }
  }
  
  void UdpNetworking::sendMessageTo(std::string ip, int port, const char *buffer, size_t size) {
    struct sockaddr_in serverAddress;
    memset(&serverAddress, 0, sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(port);
    serverAddress.sin_addr.s_addr = inet_addr(ip.c_str());

    int maxResendCount = 10;
    while (maxResendCount > 0) {
      sendto(this->sendSocket, buffer, size, MSG_CONFIRM,
             (const struct sockaddr *)&serverAddress, sizeof(serverAddress));

      // INFO: ACKNOWLEDGE
      char receiveBuffer[4];
      socklen_t len = sizeof(serverAddress);
      int bytesReceived = recvfrom(this->sendSocket, receiveBuffer, 4, MSG_WAITALL,
                           (struct sockaddr *)&serverAddress, &len);

      if (bytesReceived < 0) {
        if (errno == EWOULDBLOCK || errno == EAGAIN) {
          // std::cout << "Receive timed out!" << std::endl;
        } else {
          throw std::runtime_error("recvfrom error");
        }
        maxResendCount--;
      } else {
        if (receiveBuffer[0] == '1') { 
          break;
        }
        maxResendCount--;
      }
    }
  }
}
