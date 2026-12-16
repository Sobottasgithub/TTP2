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
#include <typeinfo>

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

      std::visit([packet](const auto& payload) {
        using PacketType = std::decay_t<decltype(payload)>;

        std::cout << "------ " << typeid(PacketType).name() << " ------" << std::endl;
        std::cout << "ID: " << packet.id << std::endl;
        if constexpr (std::is_same_v<PacketType, ttp2::Packet::Standard>) {
          std::cout << "Payload: " << payload.payload << std::endl;
        } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::File>) {
          std::cout << "FilePath" << payload.filePath << std::endl;
          std::cout << "Start: " << payload.start << " End: " << payload.end << std::endl; 
          std::cout << "File: " << payload.payload->ToString() << std::endl;
        } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Viewport>
                           || std::is_same_v<PacketType, ttp2::Packet::ViewportRequest>) {
          std::cout << "xStart: " << payload.xStart << " xEnd: "<< payload.xEnd << std::endl;
          std::cout << "yStart: " << payload.yStart << " yEnd: "<< payload.yEnd << std::endl;
          if constexpr(std::is_same_v<PacketType, ttp2::Packet::Viewport>) {
            std::cout << "Viewport: "<< payload.payload->ToString() << std::endl;
          }
        } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::TqlQuery>) {
          std::cout << "Query: " << payload.query << std::endl;
        } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Error>) {
          std::cout << "Code: " << payload.code << std::endl;
          std::cout << "Message: " << payload.message << std::endl;
        } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::FloatingNode>) {
          std::cout << "IsFloating: " << payload.isFloating << std::endl;
        } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::Ls>) {
          std::cout << "RequestId: " << payload.requestId << std::endl;
          std::cout << "Directory: " << payload.directory << std::endl;
        } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::LsSolution>) {
          std::cout << "RequestId: " << payload.requestId << std::endl;
          std::cout << "Content: " << std::flush;
          for (const std::string& item : payload.content) {
              std::cout << item << std::flush;
          }
          std::cout << std::endl;
          std::cout << "Status: " << payload.status << std::endl;
        } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::CopyFromLocal>) {
          std::cout << "FilePath: " << payload.filePath << std::endl;
          std::cout << "Start: " << payload.start << " End: " << payload.end << std::endl;
          std::cout << "File: " << payload.payload->ToString() << std::endl;
        } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::Mkdir>
                             || std::is_same_v<PacketType, ttp2::Packet::tdfs::Cd>) {
          std::cout << "RequestId: " << payload.requestId << std::endl;
          std::cout << "DirPath: " << payload.dirPath << std::endl;
          std::cout << "CurrentDirPath: " << payload.currentDirPath << std::endl;
          std::cout << "Status: " << payload.status << std::endl;
        } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::Rm>) {
          std::cout << "RequestId: " << payload.requestId << std::endl;
          std::cout << "Path: " << payload.path << std::endl;
          std::cout << "Recursive: " << payload.recursive << std::endl;
          std::cout << "Status: " << payload.status << std::endl;
        } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::Error>) {
          std::cout << "RequestId: " << payload.requestId << std::endl;
          std::cout << "Message: " << payload.message << std::endl;
          std::cout << "Code: " << payload.code << std::endl;
          std::cout << "Status: " << payload.status << std::endl;
        }
        std::cout << "-------------------------------------" << std::endl;
      }, packet.payload);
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

    switch (tdfsOption) {
      case 0: {
        std::cout << "Back!" << std::endl;
        return;
      } case 1: {
        ttp2::Packet::tdfs::Ls ls;
        ls.requestId = 1;
        ls.directory = "/home/test";
        packet.payload = ls;
      } case 2: {
        ttp2::Packet::tdfs::LsSolution lsSolution;
        lsSolution.requestId = 1;
        lsSolution.content = {"item1.txt", "item2.txt", "dir1/"};
        lsSolution.status = false;
        packet.payload = lsSolution;
      } case 3: {
        std::shared_ptr<arrow::Table> table = test::Helpers::openCsvFile();
        ttp2::Packet::tdfs::CopyFromLocal copyFromLocal;
        copyFromLocal.start = 0;
        copyFromLocal.end = table->num_rows();
        copyFromLocal.payload = table;
        packet.payload = copyFromLocal;
      } case 4: {
        ttp2::Packet::tdfs::Cd cd;
        cd.status = false;
        packet.payload = cd;
      } case 5: {
        ttp2::Packet::tdfs::Rm rm;
        rm.path = "/home/test";
        rm.recursive = true;
        packet.payload = rm;
      } case 6: {
        ttp2::Packet::tdfs::Error error;
        error.code = 100;
        error.status = false;
        error.message = "ERROR";
        error.requestId = 20;
        packet.payload = error;
      } default: {
        std::cout << "Invalid!" << std::endl;
        return;
      }
    }
    this->clientSessionController->pushRequest(packet);
    std::cout << "Done!" << std::endl;
  }
}
