#ifndef PEER_SESSION_CONTROLLER_H
#define PEER_SESSION_CONTROLLER_H

#include "core/udp_networking.h"
#include "packet_types.h"

#include <vector>
#include <mutex>
#include <condition_variable>

namespace ttp2 {
  class PeerSessionController : public UdpNetworking {
    public:
      struct AddressedPacket {
        std::string ip = "";
        int port = 0;
        Packet::Packet packet;
      };

      struct PacketInfo {
        std::string ip = "";
        int port = 0;
        int id = 0;
        int processId = 0;
        Packet::payloadVariants payloadType;
      };

      PeerSessionController(const char *ip, int port, const std::span<const unsigned char> secret = {});
      void networkingSession();

      void sendPacket(AddressedPacket addressedPacket);
      AddressedPacket popReceivedPacket();
      AddressedPacket popReceivedPacket(int index);
      int receiveQueueSize();
      bool hasPacket();

      PacketInfo peekReceivedQueue();
      PacketInfo peekReceivedQueue(int index);

      bool isConnected();
      void disconnect();

    private:
      std::mutex connectedMutex;
      std::mutex receiveMutex;
      std::mutex popReceiveMutex;
      std::mutex sendMutex;

      std::condition_variable sendConditionalVariable;
      std::condition_variable receiveConditionalVariable;

      std::vector<AddressedPacket> receivedQueue = {};
      std::vector<AddressedPacket> sendQueue = {};

      bool connected = true;
      
      void receiveSession();
      void sendSession();
  };
}

#endif
