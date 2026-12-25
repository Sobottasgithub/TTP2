#include "../include/ttp2/client_session_controller.h"

#include "../include/ttp2/packet_types.h"

#include <stdexcept>
#include <tablog.h>

#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <unistd.h>
#include <thread>
#include <sys/epoll.h>
#include <netinet/tcp.h>
#include <poll.h>

#include <tabcrypt.h>

namespace ttp2 {
  ClientSessionController::ClientSessionController(std::string ipV4, int port, const std::span<const unsigned char> secret) {
    configureLogger("TTP2");

    if (secret.size() != 0) {
      if (secret.size() != tabcrypt::KEY_SIZE) {
        throw std::invalid_argument("Wrong secret size");
      }
  
      this->encryptSecret = secret;
      this->decryptSecret = secret;
      this->useEncryption = true;
      this->useDecryption = true;
    }

    // WARNING: ::socket is used here because otherwise it would interfere with (int) this->socket
    this->socket = ::socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);

    int flag = 1;
    setsockopt(this->socket, IPPROTO_TCP, TCP_NODELAY, (char *)&flag, sizeof(int));

    sockaddr_in serverAddress;
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(port);
    serverAddress.sin_addr.s_addr = inet_addr(ipV4.c_str());

    int connectionResult = connect(this->socket, (struct sockaddr*) &serverAddress, sizeof(serverAddress));

    if (connectionResult < 0) {
      if (errno == EINPROGRESS) {
        struct pollfd pfd;
        pfd.fd = this->socket;
        pfd.events = POLLOUT;

        // Wait max 10 Seconds for connection
        int pollResult = poll(&pfd, 1, 10000);

        if (pollResult > 0) {
          int socketError = 0;
          socklen_t len = sizeof(socketError);
          getsockopt(this->socket, SOL_SOCKET, SO_ERROR, &socketError, &len);

          if (socketError != 0) {
            logger->log(tablog::ERROR, "Connection failed!");
            throw std::runtime_error("Connection failed!");
          }
        } else {
          logger->log(tablog::ERROR, "Connection failed!");
          throw std::runtime_error("Connection failed!");
        }
      } else {
        logger->log(tablog::ERROR, "Connection failed!");
        throw std::runtime_error("Connection failed!");
      }
    }
    
    if (connectionResult < 0 && errno != EINPROGRESS) {
      logger->log(tablog::ERROR, "Connection failed!");
      throw std::runtime_error("Connection failed!");
    }

    {
      std::lock_guard<std::mutex> lock(this->initCompleatMutex);
      this->initCompleat = true;
    }
  }

  bool ClientSessionController::isInitCompleat() {
    std::lock_guard<std::mutex> lock(this->initCompleatMutex);
    return this->initCompleat;
  }

  ClientSessionController::ClientSessionController(int &socket, const std::span<const unsigned char> secret) {
    configureLogger("TTP2");
    this->socket = socket;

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

  void ClientSessionController::networkingSession() {
    epollFd = epoll_create1(0);
    if (epollFd == -1) {
        logger->log(tablog::ERROR, "Failed to create epoll!");
    }

    serverEvent.events = EPOLLIN;
    serverEvent.data.fd = socket;
    if (epoll_ctl(epollFd, EPOLL_CTL_ADD, socket, &serverEvent) == -1) {
        logger->log(tablog::ERROR, "Failed to set epoll_ctl for client!");
        return;
    }

    std::thread sendRequestSessionThread([this]() {
      this->sendRequestSession();
    });

    std::thread receiveResponseSessionThread([this]() {
      this->receiveResponseSession();
    });

    if (sendRequestSessionThread.joinable()) {
      sendRequestSessionThread.join();
    }

    if (receiveResponseSessionThread.joinable()) {
      receiveResponseSessionThread.join();
    }
  }

  void ClientSessionController::receiveResponseSession() {
    const int MAX_EVENTS = 100;

    while (isConnected()) {
      struct epoll_event incomingEvents[MAX_EVENTS];
      int eventCount = epoll_wait(epollFd, incomingEvents, MAX_EVENTS, 1000);

      if (eventCount < 0) {
        if (errno == EINTR) continue;
        break;
      }
    
      for (int index = 0; index < eventCount; ++index) {
        int fd = incomingEvents[index].data.fd;
        if (incomingEvents[index].events & (EPOLLHUP | EPOLLERR)) {
          sessionBuffers.erase(fd);
          close(fd);
          continue;
        }
        if (incomingEvents[index].events & EPOLLIN) {
          Packet::Packet packet = receiveMessage(fd);
          if (packet.id == -1) {
            continue;
          }
          pushResponse(packet);
        }
      }
    }
  }

  void ClientSessionController::sendRequestSession() {
    while (isConnected()) {
      std::unique_lock<std::mutex> lock(requestMutex);
      requestConditionVariable.wait(lock, [this] { return !requestQueue.empty() || !isConnected(); });

      if (!isConnected()) {
        return;
      }
    
      Packet::Packet firstRequest = requestQueue[0];
      requestQueue.erase(requestQueue.begin());

      int responseCode = sendPacket(socket, firstRequest);
    }
  }

  void ClientSessionController::disconnect() {
    {
      std::lock_guard<std::mutex> lock(connectedMutex);
      close(this->socket);
      connected = false;
    }

    responseConditionVariable.notify_all();
    requestConditionVariable.notify_all();
  }
}
