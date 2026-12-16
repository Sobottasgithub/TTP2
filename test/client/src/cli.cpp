#include "cli.h"
#include "utils/benchmark.h"
#include "utils/helpers.h"

#include "packet_types.h"
#include "tdfs_packet_types.h"

#include <arrow/csv/options.h>
#include <arrow/table.h>
#include <iostream>
#include <string>
#include <netinet/in.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <thread>
#include <arrow/csv/api.h>
#include <arrow/io/api.h>
#include <variant>

namespace test {
  Cli::Cli() {
    std::string ipAddress = test::Helpers::requestString("Server ipv4 (string): ");
    int port = test::Helpers::requestInt("Server port (int): ");
    
    this->clientSessionController = std::make_shared<ttp2::ClientSessionController>(ipAddress, port);

    // INFO: Wait for conn
    while (!this->clientSessionController->isInitCompleat()) {}

    std::shared_ptr<ttp2::ClientSessionController> clientSessionController = this->clientSessionController;
    std::thread networkThread([clientSessionController]() {
        clientSessionController->networkingSession();
    });

    while (this->clientSessionController->isConnected()) {
      int option = test::Helpers::requestInt("Choose option\n(0) Exit\n(1) Send message\n(2) Read messages\n(3) Benchmark\n(4) Open file\n(5) peek index\n(6) Viewport\n(7) TqlQuery\n(8) Error\n(9) TDFS\nnumber: ");
      if (option == 0) {
        this->clientSessionController->disconnect();

        if(networkThread.joinable()) {
          networkThread.join();
        }
        std::cout << "Terminate!" << std::endl;
        return;
      } else if (option == 1) {
        sendMessagePacket();
      } else if (option == 2) {
        readMessages();
      } else if (option == 3) {
        benchmark();
      } else if (option == 4) {
        filePacket();
      } else if (option == 5) {
        peekIndex();
      } else if (option == 6) {
        viewportPacket();
      } else if (option == 7) {
        tqlQueryPacket();
      } else if (option == 8) {
        errorPacket();
      } else if (option == 9) {
        tdfsOptions();
      } else {
          std::cout << "Invalid!" << std::endl;
      }
    }
    
    networkThread.join();
    std::cout << "Terminated!" << std::endl;
  }

  void Cli::readMessages() {
    if (!this->clientSessionController->hasResponse()) {
        std::cout << "No Messages!" << std::endl;
        return;
    }
    while(this->clientSessionController->hasResponse()) {
      ttp2::Packet::Packet packet = this->clientSessionController->popResponse();

      if (std::holds_alternative<ttp2::Packet::Standard>(packet.payload)) {
        ttp2::Packet::Standard standard = std::get<ttp2::Packet::Standard>(packet.payload);
        std::cout << "------ Message ------" << std::endl;
        std::cout << "ID: " << packet.id << std::endl;
        std::cout << "Payload: " << standard.payload << std::endl;
        std::cout << "---------------------" << std::endl;
      } else if (std::holds_alternative<ttp2::Packet::File>(packet.payload)) {
        ttp2::Packet::File file = std::get<ttp2::Packet::File>(packet.payload);
        std::cout << "------ File  ------" << std::endl;
        std::cout << "ID: " << packet.id << std::endl;
        std::cout << file.payload->ToString() << std::endl;
        std::cout << "---------------------" << std::endl;
      } else if (std::holds_alternative<ttp2::Packet::Viewport>(packet.payload)) {
        ttp2::Packet::Viewport viewport = std::get<ttp2::Packet::Viewport>(packet.payload);
        std::cout << "------ Message Viewport------" << std::endl;
        std::cout << "ID: " << packet.id << std::endl;
        std::cout << viewport.payload->ToString() << std::endl;
        std::cout << "---------------------" << std::endl;
      } else if (std::holds_alternative<ttp2::Packet::TqlQuery>(packet.payload)) {
        ttp2::Packet::TqlQuery tqlQuery = std::get<ttp2::Packet::TqlQuery>(packet.payload);
        std::cout << "------ TQL Query ------" << std::endl;
        std::cout << "ID: " << packet.id << std::endl;
        std::cout << "Query: " << tqlQuery.query << std::endl;
        std::cout << "---------------------" << std::endl;
      } else if (std::holds_alternative<ttp2::Packet::Error>(packet.payload)) {
        ttp2::Packet::Error error = std::get<ttp2::Packet::Error>(packet.payload);
        std::cout << "------ Error ------" << std::endl;
        std::cout << "ID: " << packet.id << std::endl;
        std::cout << "Code: " << error.code << std::endl;
        std::cout << "Message: " << error.message << std::endl;
        std::cout << "---------------------" << std::endl;
      } else if (std::holds_alternative<ttp2::Packet::tdfs::Ls>(packet.payload)) {
        ttp2::Packet::tdfs::Ls ls = std::get<ttp2::Packet::tdfs::Ls>(packet.payload);
        std::cout << "------ TDFS LS ------" << std::endl;
        std::cout << "ID: " << packet.id << std::endl;
        std::cout << "RequestId: " << ls.requestId << std::endl;
        std::cout << "Directory: " << ls.directory << std::endl;
        std::cout << "---------------------" << std::endl;
      } else if (std::holds_alternative<ttp2::Packet::tdfs::LsSolution>(packet.payload)) {
        ttp2::Packet::tdfs::LsSolution lsSolution = std::get<ttp2::Packet::tdfs::LsSolution>(packet.payload);
        std::cout << "------ TDFS LS Solution ------" << std::endl;
        std::cout << "ID: " << packet.id << std::endl;
        std::cout << "RequestId: " << lsSolution.requestId << std::endl;
        std::cout << "CONTENT: " << std::flush;
        for (const std::string& item : lsSolution.content) {
            std::cout << item << std::flush;
        }
        std::cout << std::endl;
        std::cout << lsSolution.status << std::endl;
        std::cout << std::endl;
        std::cout << "---------------------" << std::endl;
      } else if (std::holds_alternative<ttp2::Packet::tdfs::CopyFromLocal>(packet.payload)) {
        ttp2::Packet::tdfs::CopyFromLocal copyFromLocal = std::get<ttp2::Packet::tdfs::CopyFromLocal>(packet.payload);
        std::cout << "------ TDFS CopyFromLocal ------" << std::endl;
        std::cout << "ID: " << packet.id << std::endl;
        std::cout << copyFromLocal.payload->ToString() << std::endl;
        std::cout << "---------------------" << std::endl;
      } else if (std::holds_alternative<ttp2::Packet::tdfs::Cd>(packet.payload)) {
        std::cout << "------ TDFS Cd ------" << std::endl;
        ttp2::Packet::tdfs::Cd cd = std::get<ttp2::Packet::tdfs::Cd>(packet.payload);
        std::cout << "TDFS cd: " << cd.status << std::endl;
        std::cout << "---------------------" << std::endl;
      } else if (std::holds_alternative<ttp2::Packet::tdfs::Rm>(packet.payload)) {
        std::cout << "------ TDFS Rm ------" << std::endl;
        ttp2::Packet::tdfs::Rm rm = std::get<ttp2::Packet::tdfs::Rm>(packet.payload);
        std::cout << "TDFS rm path: " << rm.path << std::endl;
        std::cout << "TDFS recursive bool: " << rm.recursive << std::endl;
        std::cout << "---------------------" << std::endl;
      } else if (std::holds_alternative<ttp2::Packet::tdfs::TdfsError>(packet.payload)) {
        std::cout << "------ TDFS TdfsError ------" << std::endl;
        ttp2::Packet::tdfs::TdfsError tdfsError = std::get<ttp2::Packet::tdfs::TdfsError>(packet.payload);
        std::cout << "TDFS error: " << tdfsError.message << std::endl;
        std::cout << "TDFS code: " << tdfsError.code << std::endl;
        std::cout << "TDFS status: " << tdfsError.status << std::endl;
        std::cout << "TDFS requestId: " << tdfsError.requestId << std::endl;
        std::cout << "---------------------" << std::endl;
      }
    }
  }
  
  void Cli::sendMessagePacket() {
    std::string payload = test::Helpers::requestString("(string) Payload: ");

    ttp2::Packet::Packet packet;
    ttp2::Packet::Standard standard;
    standard.payload = payload;
    packet.payload = standard;
    this->clientSessionController->pushRequest(packet);
  }

  void Cli::benchmark() {
    std::shared_ptr<ttp2::ClientSessionController> clientSessionController = this->clientSessionController;
    benchmark::Benchmark benchmark(clientSessionController);
  }
    
  void Cli::filePacket() {
    std::shared_ptr<arrow::Table> table = test::Helpers::openCsvFile();
    ttp2::Packet::Packet packet;
    ttp2::Packet::File file;
    file.start = 0;
    file.end = table->num_rows();
    file.payload = table;
    packet.payload = file;
    this->clientSessionController->pushRequest(packet);

    std::cout << "Done!" << std::endl;
  }
  
  void Cli::peekIndex() {
    int responseQueueSize = this->clientSessionController->getResponseQueueSize();
    int index = 0;
    do {
        std::cout << "Peek index: 0 to " << responseQueueSize << " | -1 to exit" << std::endl;
        index = test::Helpers::requestInt("(int) index: ");
    } while (index < -1 || index > responseQueueSize);

    if (index == -1) {
        return;
    }

    ttp2::ClientSessionController::PacketInfo packetInfo = this->clientSessionController->peekResponse(index);
    std::cout << "--- PacketInfo ---" << std::endl;
    std::string payloadType = "";
    if (std::holds_alternative<ttp2::Packet::Standard>(packetInfo.payloadType))
        payloadType = "Standard";
    else if (std::holds_alternative<ttp2::Packet::File>(packetInfo.payloadType))
        payloadType = "File";
    else if (std::holds_alternative<ttp2::Packet::Viewport>(packetInfo.payloadType))
        payloadType = "Viewport";
    else
        payloadType = "Invalid";

    std::cout << "id: " << packetInfo.id << "\npacketType: " << payloadType.c_str() << std::endl;
    std::cout << "---    ---     ---" << std::endl;
  }
  
  void Cli::viewportPacket() {
    std::shared_ptr<arrow::Table> table = test::Helpers::openCsvFile();
    ttp2::Packet::Packet packet;
    ttp2::Packet::Viewport viewport;
    viewport.xStart = 0;
    viewport.xEnd = table->num_rows();
    viewport.yStart = 0;
    viewport.yEnd = table->num_columns();
    viewport.payload = table;
    packet.payload = viewport;
    this->clientSessionController->pushRequest(packet);

    std::cout << "Done!" << std::endl;
  }
  
  void Cli::tqlQueryPacket() {
    ttp2::Packet::Packet packet;
    ttp2::Packet::TqlQuery tqlQuery;
    std::string query = test::Helpers::requestString("Query >");
    tqlQuery.query = query;
    packet.payload = tqlQuery;
    this->clientSessionController->pushRequest(packet);
    std::cout << "Done!" << std::endl;
  }
  
  void Cli::errorPacket() {
    ttp2::Packet::Packet packet;
    ttp2::Packet::Error error;
    error.message = "ERROR!";
    error.code = 404;
    packet.payload = error;
    this->clientSessionController->pushRequest(packet);
    std::cout << "Done!" << std::endl;
  }
  
  void Cli::tdfsOptions() {
    int tdfsOption = test::Helpers::requestInt("(0) back\n(1) ls\n(2) ls Solution\n(3) CopyFromLocal\n(4) Cd\n(5) Rm\n(6) TDFS Error\noption:");
    ttp2::Packet::Packet packet;

    if (tdfsOption == 0) {
      std::cout << "Back!" << std::endl;
    } else if (tdfsOption == 1) {
      ttp2::Packet::tdfs::Ls ls;
      ls.requestId = 1;
      ls.directory = "/home/test";
      packet.payload = ls;
      this->clientSessionController->pushRequest(packet);
      std::cout << "Done!" << std::endl;
    } else if (tdfsOption == 2) {
      ttp2::Packet::tdfs::LsSolution lsSolution;
      lsSolution.requestId = 1;
      lsSolution.content = {"item1.txt", "item2.txt", "dir1/"};
      lsSolution.status = false;
      packet.payload = lsSolution;
      this->clientSessionController->pushRequest(packet);
      std::cout << "Done!" << std::endl;
    } else if (tdfsOption == 3) {
      std::shared_ptr<arrow::Table> table = test::Helpers::openCsvFile();
      ttp2::Packet::tdfs::CopyFromLocal copyFromLocal;
      copyFromLocal.start = 0;
      copyFromLocal.end = table->num_rows();
      copyFromLocal.payload = table;
      packet.payload = copyFromLocal;
      this->clientSessionController->pushRequest(packet);

      std::cout << "Done!" << std::endl;
    } else if (tdfsOption == 4) {
      ttp2::Packet::tdfs::Cd cd;
      cd.status = false;
      packet.payload = cd;
      this->clientSessionController->pushRequest(packet);

      std::cout << "Done!" << std::endl;
    } else if (tdfsOption == 5) {
      ttp2::Packet::tdfs::Rm rm;
      rm.path = "/home/test";
      rm.recursive = true;
      rm.interactive = true;
      packet.payload = rm;
      this->clientSessionController->pushRequest(packet);
      std::cout << "Done!" << std::endl;
    } else if (tdfsOption == 6) {
      ttp2::Packet::tdfs::TdfsError tdfsError;
      tdfsError.code = 100;
      tdfsError.status = false;
      tdfsError.message = "ERROR";
      tdfsError.requestId = 20;
      packet.payload = tdfsError;
      this->clientSessionController->pushRequest(packet);
      std::cout << "Done!" << std::endl;
    } else {
      std::cout << "Invalid!" << std::endl;
    }
  }
}
