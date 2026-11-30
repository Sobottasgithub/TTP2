#ifndef SERVER_SESSION_CONTROLLER_H
#define SERVER_SESSION_CONTROLLER_H

#include "core/tcp_networking.h"
#include <netinet/tcp.h>
#include <sys/epoll.h>

namespace ttp2 {
  class ServerSessionController: public TcpNetworking
  {
      public:
        ServerSessionController(int serverSocket, int clientSocket, const std::span<const unsigned char> secret = {});
        void networkingSession();
        void disconnect() override;
        
      private:
        int serverSocket;
        int clientSocket;

        int epollFd;
        struct epoll_event clientEvent;

        void sendResponseSession();
        void receiveRequestSession();

        using TcpNetworking::hasResponse;
        using TcpNetworking::popResponse;
        using TcpNetworking::getResponseQueueSize;
        using TcpNetworking::pushRequest;

        using TcpNetworking::sendMessage;
        using TcpNetworking::sendPacket;
        using TcpNetworking::receiveMessage;

        using TcpNetworking::peekResponse;
  };
}

#endif
