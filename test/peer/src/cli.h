#ifndef CLI_H
#define CLI_H

#include <arrow/table.h>
#include "ttp2/peer_session_controller.h"

namespace test {
  class Cli {
    public:
      Cli();
    private:
      void displayReceived(ttp2::PeerSessionController::AddressedPacket receivedPacket);
      std::shared_ptr<arrow::Table> openCsvFile();
  };
}

#endif
