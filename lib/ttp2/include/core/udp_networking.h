#ifndef UDP_NETWORKING_H
#define UDP_NETWORKING_H

#include <string>
#include <sys/epoll.h>
#include <tuple>
#include <tablog.h>

#include "../packets/packet_types.h"

namespace ttp2 {
  class UdpNetworking {
    protected:
      std::shared_ptr<tablog::Tablog> logger;

      std::span<const unsigned char> encryptSecret = {};
      std::span<const unsigned char> decryptSecret = {};
      bool useEncryption = false;
      bool useDecryption = false;

      int sendSocket;
      int receiveSocket;
      int epollFd;

      int autoId = 0;

      void createServerSocket(const char *ip, int port);
      void sendMessageTo(std::string ip, int port, const char *buffer, size_t size);
      std::tuple<std::string, int, Packet::Packet> receivePacketFrom();
      void sendPacketTo(std::string ip, int port, ttp2::Packet::Packet packet);
  };
}

#endif
