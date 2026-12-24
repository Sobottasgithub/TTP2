#include "cli.h"
#include "packets/common_packet_types.h"
#include "utils/benchmark.h"
#include "utils/helpers.h"

#include "packets/packet_types.h"
#include "packets/tdfs_packet_types.h"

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
      int option = test::Helpers::requestInt("Choose option\n(0) Exit\n(1) Send\n(2) Read\n(3) Benchmark\n(4) Peek\n(5) TDFS\nnumber: ");
      switch (option) {
        case 0: {
          this->clientSessionController->disconnect();
          if(networkThread.joinable()) {
            networkThread.join();
          }
          std::cout << "Terminate!" << std::endl;
          return;
        } case 1: {
          send();
          continue;
        } case 2: {
          readMessages();
          continue;
        } case 3: {
          benchmark();
          continue;
        } case 4: {
          peekIndex();
          continue;
        } case 5: {
          tdfsOptions();
          continue;
        } default: {
          std::cout << "Invalid!" << std::endl;
          continue;
        }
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
      ttp2::Packet::Packet packetWrapper = this->clientSessionController->popResponse();

      if (std::holds_alternative<ttp2::Packet::CommonPacket>(packetWrapper.packet)) {
        ttp2::Packet::CommonPacket packet = std::get<ttp2::Packet::CommonPacket>(packetWrapper.packet);
        std::cout << "CommonPacketId: " << packet.id << std::endl;
        displayPayloadVariants(packet.payload);
      } else if (std::holds_alternative<ttp2::Packet::TdfsPacket>(packetWrapper.packet)) {
        ttp2::Packet::TdfsPacket packet = std::get<ttp2::Packet::TdfsPacket>(packetWrapper.packet);
        std::cout << "TdfsPacketId: " << packet.id << std::endl;
        std::cout << "RequestId: " << packet.requestId << std::endl;
        displayPayloadVariants(packet.payload);
      }
    }
  }

  void Cli::displayPayloadVariants(ttp2::Packet::payloadVariants& payload) {
    std::visit([](const auto& payload) {
      using PacketType = std::decay_t<decltype(payload)>;
      std::cout << "------ " << typeid(PacketType).name() << " ------" << std::endl;
      if constexpr (std::is_same_v<PacketType, ttp2::Packet::Common::Standard>) {
        std::cout << "Payload: " << payload.payload << std::endl;
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Common::File>) {
        std::cout << "FilePath" << payload.filePath << std::endl;
        std::cout << "Start: " << payload.start << " End: " << payload.end << std::endl; 
        std::cout << "File: " << payload.payload->ToString() << std::endl;
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Common::Viewport>
                         || std::is_same_v<PacketType, ttp2::Packet::Common::ViewportRequest>) {
        std::cout << "xStart: " << payload.xStart << " xEnd: "<< payload.xEnd << std::endl;
        std::cout << "yStart: " << payload.yStart << " yEnd: "<< payload.yEnd << std::endl;
        if constexpr(std::is_same_v<PacketType, ttp2::Packet::Common::Viewport>) {
          std::cout << "Viewport: "<< payload.payload->ToString() << std::endl;
        }
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Common::TqlQuery>) {
        std::cout << "Query: " << payload.query << std::endl;
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Common::Error>) {
        std::cout << "Code: " << payload.code << std::endl;
        std::cout << "Message: " << payload.message << std::endl;
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Tdfs::FloatingNode>) {
        std::cout << "IsFloating: " << payload.isFloating << std::endl;
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Tdfs::Ls>) {
        std::cout << "RequestId: " << payload.requestId << std::endl;
        std::cout << "Directory: " << payload.directory << std::endl;
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Tdfs::LsSolution>) {
        std::cout << "RequestId: " << payload.requestId << std::endl;
        std::cout << "Content: " << std::flush;
        for (const std::string& item : payload.content) {
            std::cout << item << std::flush;
        }
        std::cout << std::endl;
        std::cout << "Status: " << payload.status << std::endl;
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Tdfs::CopyFromLocal>) {
        std::cout << "RequetsId: " << payload.requestId << std::endl;
        std::cout << "FromFilePath: " << payload.fromFilePath << std::endl;
        std::cout << "ToFilePath: " << payload.toFilePath << std::endl;
        std::cout << "Start: " << payload.start << " End: " << payload.end << std::endl;
        std::cout << "File: " << payload.payload->ToString() << std::endl;
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Tdfs::Mkdir>) {
        std::cout << "RequestId: " << payload.requestId << std::endl;
        std::cout << "DirPath: " << payload.dirPath << std::endl;
        std::cout << "CurrentDirPath: " << payload.currentDirPath << std::endl;
        std::cout << "Status: " << payload.status << std::endl;
        std::cout << "CreateOnDir: " << payload.createOnNode << std::endl;
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Tdfs::Cd>) {
        std::cout << "RequestId: " << payload.requestId << std::endl;
        std::cout << "DirPath: " << payload.dirPath << std::endl;
        std::cout << "CurrentDirPath: " << payload.currentDirPath << std::endl;
        std::cout << "Status: " << payload.status << std::endl;
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Tdfs::Rm>) {
        std::cout << "RequestId: " << payload.requestId << std::endl;
        std::cout << "Path: " << payload.path << std::endl;
        std::cout << "Recursive: " << payload.recursive << std::endl;
        std::cout << "Status: " << payload.status << std::endl;
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Tdfs::Error>) {
        std::cout << "RequestId: " << payload.requestId << std::endl;
        std::cout << "Message: " << payload.message << std::endl;
        std::cout << "Code: " << payload.code << std::endl;
        std::cout << "Status: " << payload.status << std::endl;
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Tdfs::CopyToLocal>) {
        std::cout << "RequestId: " << payload.requestId << std::endl;
        std::cout << "FromFilePath: " << payload.fromFilePath << std::endl;
        std::cout << "ToFilePath: " << payload.toFilePath << std::endl;
        std::cout << "File: " << payload.payload->ToString() << std::endl;
      }
      std::cout << "-------------------------------------" << std::endl;
    }, payload);
  }

  void Cli::send() {
    int option = test::Helpers::requestInt("Choose option\n(0) Back\n(1) Standard\n(2) TqlQuery\n(3) Viewport\n(4) File\n(5) Error\nnumber: ");

    switch (option) {
      case 0: {
        return;
      } case 1: {
        standardPacket();
        return;
      } case 2: {
        tqlQueryPacket();
        return;
      } case 3: {
        viewportPacket();
        return;
      } case 4: {
        filePacket();
        return;
      } case 5: {
        errorPacket();
        return;
      }
    }
  }

  void Cli::standardPacket() {
    std::string payload = test::Helpers::requestString("(string) Payload: ");

    ttp2::Packet::Packet packetWrapper;
    ttp2::Packet::TdfsPacket packet;
    ttp2::Packet::Common::Standard standard;
    standard.payload = payload;
    packet.payload = standard;
    packetWrapper.packet = packet;
    this->clientSessionController->pushRequest(packetWrapper);
  }

  void Cli::benchmark() {
    std::shared_ptr<ttp2::ClientSessionController> clientSessionController = this->clientSessionController;
    benchmark::Benchmark benchmark(clientSessionController);
  }
    
  void Cli::filePacket() {
    std::shared_ptr<arrow::Table> table = test::Helpers::openCsvFile();
    ttp2::Packet::Packet packetWrapper;
    ttp2::Packet::CommonPacket packet;
    ttp2::Packet::Common::File file;
    file.start = 0;
    file.end = table->num_rows();
    file.payload = table;
    packet.payload = file;
    packetWrapper.packet = packet;
    this->clientSessionController->pushRequest(packetWrapper);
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
    if (std::holds_alternative<ttp2::Packet::Common::Standard>(packetInfo.payloadType))
        payloadType = "Standard";
    else if (std::holds_alternative<ttp2::Packet::Common::File>(packetInfo.payloadType))
        payloadType = "File";
    else if (std::holds_alternative<ttp2::Packet::Common::Viewport>(packetInfo.payloadType))
        payloadType = "Viewport";
    else
        payloadType = "Invalid";

    std::cout << "id: " << packetInfo.id << "\npacketType: " << payloadType.c_str() << std::endl;
    std::cout << "---    ---     ---" << std::endl;
  }
  
  void Cli::viewportPacket() {
    std::shared_ptr<arrow::Table> table = test::Helpers::openCsvFile();
    ttp2::Packet::Packet packetWrapper;
    ttp2::Packet::CommonPacket packet;
    ttp2::Packet::Common::Viewport viewport;
    viewport.xStart = 0;
    viewport.xEnd = table->num_rows();
    viewport.yStart = 0;
    viewport.yEnd = table->num_columns();
    viewport.payload = table;
    packet.payload = viewport;
    packetWrapper.packet = packet;
    this->clientSessionController->pushRequest(packetWrapper);
    std::cout << "Done!" << std::endl;
  }
  
  void Cli::tqlQueryPacket() {
    ttp2::Packet::Packet packetWrapper;
    ttp2::Packet::CommonPacket packet;
    ttp2::Packet::Common::TqlQuery tqlQuery;
    std::string query = test::Helpers::requestString("Query >");
    tqlQuery.query = query;
    packet.payload = tqlQuery;
    packetWrapper.packet = packet;
    this->clientSessionController->pushRequest(packetWrapper);
    std::cout << "Done!" << std::endl;
  }
  
  void Cli::errorPacket() {
    ttp2::Packet::Packet packetWrapper;
    ttp2::Packet::CommonPacket packet;
    ttp2::Packet::Common::Error error;
    error.message = "ERROR!";
    error.code = 404;
    packet.payload = error;
    packetWrapper.packet = packet;
    this->clientSessionController->pushRequest(packetWrapper);
    std::cout << "Done!" << std::endl;
  }
  
  void Cli::tdfsOptions() {
    int tdfsOption = test::Helpers::requestInt("(0) back\n(1) ls\n(2) ls Solution\n(3) CopyFromLocal\n(4) Cd\n(5) Rm\n(6) Mkdir\n(7) TDFS Error\n(8) CopyToLocal\noption:");
    ttp2::Packet::CommonPacket packet;

    switch (tdfsOption) {
      case 0: {
        std::cout << "Back!" << std::endl;
        break;
      } case 1: {
        ttp2::Packet::Tdfs::Ls ls;
        ls.requestId = 1;
        ls.directory = "/home/test";
        packet.payload = ls;
        break;
      } case 2: {
        ttp2::Packet::Tdfs::LsSolution lsSolution;
        lsSolution.requestId = 1;
        lsSolution.content = {"item1.txt", "item2.txt", "dir1/"};
        lsSolution.status = false;
        packet.payload = lsSolution;
        break;
      } case 3: {
        std::shared_ptr<arrow::Table> table = test::Helpers::openCsvFile();
        ttp2::Packet::Tdfs::CopyFromLocal copyFromLocal;
        copyFromLocal.requestId = 100;
        copyFromLocal.fromFilePath = "/test/";
        copyFromLocal.toFilePath = "/test2/";
        copyFromLocal.start = 0;
        copyFromLocal.end = table->num_rows();
        copyFromLocal.payload = table;
        packet.payload = copyFromLocal;
        break;
      } case 4: {
        ttp2::Packet::Tdfs::Cd cd;
        cd.status = false;
        packet.payload = cd;
        break;
      } case 5: {
        ttp2::Packet::Tdfs::Rm rm;
        rm.path = "/home/test";
        rm.recursive = true;
        packet.payload = rm;
        break;
      } case 6: {
        ttp2::Packet::Tdfs::Mkdir mkdir;
        mkdir.createOnNode = true;
        mkdir.dirPath = "/test";
        mkdir.currentDirPath = "/test2";
        mkdir.status = false;
        mkdir.requestId = 100;
        packet.payload = mkdir;
        break;
      } case 7: {
        ttp2::Packet::Tdfs::Error error;
        error.code = 100;
        error.status = false;
        error.message = "ERROR";
        error.requestId = 20;
        packet.payload = error;
        break;
      } case 8: {
        std::shared_ptr<arrow::Table> table = test::Helpers::openCsvFile();
        ttp2::Packet::Tdfs::CopyToLocal copyToLocal;
        copyToLocal.fromFilePath = "from/test/path";
        copyToLocal.toFilePath = "to/test/path";
        copyToLocal.requestId = 420;
        copyToLocal.payload = table;
        packet.payload = copyToLocal;
        break;
      } default: {
        std::cout << "Invalid!" << std::endl;
        return;
      }
    }
    ttp2::Packet::Packet packetWrapper;
    packetWrapper.packet = packet;
    this->clientSessionController->pushRequest(packetWrapper);
    std::cout << "Done!" << std::endl;
  }
}
