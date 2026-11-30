#ifndef CLIENT_SESSION_CONTROLLER_H
#define CLIENT_SESSION_CONTROLLER_H

#include "core/tcp_networking.h"
#include <sys/epoll.h>

namespace ttp2 {
  class ClientSessionController: public TcpNetworking
  {
      public:
        ClientSessionController(std::string ipV4, int port, const std::span<const unsigned char> secret = {});
        ClientSessionController(int &socket, const std::span<const unsigned char> secret = {});
        void networkingSession();
        void disconnect() override;
        bool isInitCompleat();

      private:
        int socket;

        int epollFd;
        struct epoll_event serverEvent;

        std::mutex initCompleatMutex;
        bool initCompleat = false;

        void sendRequestSession();
        void receiveResponseSession();

        using TcpNetworking::hasRequest;
        using TcpNetworking::popRequest;
        using TcpNetworking::getRequestQueueSize;
        using TcpNetworking::pushResponse;

        using TcpNetworking::sendMessage;
        using TcpNetworking::sendPacket;
        using TcpNetworking::receiveMessage;

        using TcpNetworking::peekRequest;
  };
}

#endif
