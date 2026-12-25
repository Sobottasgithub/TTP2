#ifndef CLI_H
#define CLI_H

#include "ttp2/client_session_controller.h"
#include <memory>

namespace test {
  class Cli {
    public:
      Cli();
    private:
      std::shared_ptr<ttp2::ClientSessionController> clientSessionController;

      void send();
      void readMessages();
      void standardPacket();
      void benchmark();
      void filePacket();
      void peekIndex();
      void viewportPacket();
      void tqlQueryPacket();
      void errorPacket();
      void tdfsOptions();
  };
}

#endif
