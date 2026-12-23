#include "cli.h"
#include "benchmark.h"
#include "helpers.h"

#include "peer_session_controller.h"
#include "packets/packet_types.h"

#include <arrow/table.h>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <variant>
#include <filesystem>
#include <arrow/csv/options.h>
#include <arrow/csv/api.h>
#include <arrow/io/file.h>

namespace test {
  Cli::Cli() {
    std::string ip = requestString("Server ip: ");
    int port = requestInt("Server port: ");
    
    auto peerSessionController = std::make_shared<ttp2::PeerSessionController>(ip.c_str(), port);
    std::thread networkingSession([peerSessionController]() {
      peerSessionController->networkingSession();
    });
    
    while (peerSessionController->isConnected()) {
      int option = requestInt("(0) exit\n(1) send\n(2) receive\n(3) receive pos\n(4) benchmark\n(5) File\n(6) Peek\nchoose option: ");
      
      std::string receiverIp = "";
      int receiverPort = 0;
      std::string message = "";
      ttp2::PeerSessionController::AddressedPacket addressPacket;
      ttp2::Packet::Packet packetWrapper;
      ttp2::Packet::CommonPacket packet;
      ttp2::Packet::Common::Standard standardPacket;

      switch (option) {
        case 0: {
          peerSessionController->disconnect();
          continue;
        } case 1: {
          receiverIp = requestString("Server ip: ");
          receiverPort = requestInt("Server port: ");
          message = requestString("Message: ");

          standardPacket.payload = message;
          packet.payload = standardPacket;
          addressPacket.ip = receiverIp.c_str();
          addressPacket.port = receiverPort;
          packetWrapper.packet = packet;
          addressPacket.packet = packetWrapper;

          peerSessionController->sendPacket(addressPacket);
          continue;
        } case 2: {
          while (peerSessionController->hasPacket()) {
            ttp2::PeerSessionController::AddressedPacket receivedPacket = peerSessionController->popReceivedPacket();
            displayReceived(receivedPacket);
          }
          continue;
        } case 3: {
          int receivedPacketQueueSize = peerSessionController->receiveQueueSize();
          if (receivedPacketQueueSize == 0) {
            std::cout << "No packets received yet" << std::endl;
            continue;
          }
          std::cout << "(max index start: 0 end: " + std::to_string(receivedPacketQueueSize-1) + "\n-1 to cancel" << std::endl;
          int index = requestInt("Packet index: ");
          if (index <= -1 || index >= receivedPacketQueueSize) {
            continue;
          }

          ttp2::PeerSessionController::AddressedPacket receivedPacket = peerSessionController->popReceivedPacket(index);
          displayReceived(receivedPacket);

          continue;
        } case 4: {
          std::thread benchmarkThread([this, &peerSessionController] {
            benchmark::Benchmark benchmark(peerSessionController);
          });

          if (benchmarkThread.joinable()) {
            benchmarkThread.join();
          }
          std::cout << "Done..." << std::endl;
          continue;          
        } case 5: {
          receiverIp = requestString("Server ip: ");
          receiverPort = requestInt("Server port: ");

          ttp2::Packet::Common::File file;
          file.payload = openCsvFile();
          packet.payload = file;
          addressPacket.ip = receiverIp.c_str();
          addressPacket.port = receiverPort;
          packetWrapper.packet = packet;
          addressPacket.packet = packetWrapper;

          peerSessionController->sendPacket(addressPacket);
          continue;
        } case 6: {
          int receivedPacketQueueSize = peerSessionController->receiveQueueSize();
          if (receivedPacketQueueSize == 0) {
            std::cout << "No packets received yet" << std::endl;
            continue;
          }
          std::cout << "(max index start: 0 end: " + std::to_string(receivedPacketQueueSize-1) + "\n-1 to cancel" << std::endl;
          int index = requestInt("Peek index: ");
          if (index <= -1 || index >= receivedPacketQueueSize) {
            continue;
          }
          ttp2::PeerSessionController::PacketInfo packetInfo = peerSessionController->peekReceivedQueue(index);

          std::cout << "------- PEEK -------" << std::endl;
          std::cout << "IP: " << packetInfo.ip << std::endl;
          std::cout << "PORT: " << packetInfo.port << std::endl;
          std::cout << "ID: " << packetInfo.id << std::endl;
          std::cout << "--------------------" << std::endl;
          
          continue;
        } default: {
          std::cout << "Unknown option!" << std::endl;
        }
      }
    }

    if (networkingSession.joinable()) {
      networkingSession.join();
    }
  }

  void Cli::displayReceived(ttp2::PeerSessionController::AddressedPacket receivedPacket) {
    std::cout << "-------------Start-------------" << std::endl;
    std::cout << "IP: " << receivedPacket.ip << std::endl;
    std::cout << "PORT: " << receivedPacket.port << std::endl;

    ttp2::Packet::payloadVariants payloadVariant;
    if (std::holds_alternative<ttp2::Packet::CommonPacket>(receivedPacket.packet.packet)) {
      ttp2::Packet::CommonPacket commonPacket = std::get<ttp2::Packet::CommonPacket>(receivedPacket.packet.packet);
      payloadVariant = commonPacket.payload;
    } else if (std::holds_alternative<ttp2::Packet::TdfsPacket>(receivedPacket.packet.packet)) {
      ttp2::Packet::TdfsPacket tdfsPacket = std::get<ttp2::Packet::TdfsPacket>(receivedPacket.packet.packet);
      payloadVariant = tdfsPacket.payload;
    }
    
    if (std::holds_alternative<ttp2::Packet::Common::Standard>(payloadVariant)) {
      ttp2::Packet::Common::Standard standard = std::get<ttp2::Packet::Common::Standard>(payloadVariant);
      std::cout << "Payload: " << standard.payload << std::endl;
    } else if (std::holds_alternative<ttp2::Packet::Common::File>(payloadVariant)) {
      ttp2::Packet::Common::File file = std::get<ttp2::Packet::Common::File>(payloadVariant);
      std::cout << "FILE: " << file.payload->ToString() << std::endl;
    }
    std::cout << "------------- End -------------" << std::endl;
  }

  std::shared_ptr<arrow::Table> Cli::openCsvFile() {
    std::string filePath { "" };
    do {
      if (filePath.length() > 0 && !std::filesystem::exists(filePath)) {
          std::cout << "Incorrect filepath!" << std::endl;
      }
      filePath = requestString("(string) Filepath: ");
    } while (!std::filesystem::exists(filePath));

    arrow::io::IOContext ioContext = arrow::io::default_io_context();

    arrow::Result<std::shared_ptr<arrow::io::ReadableFile>> maybeFile = arrow::io::ReadableFile::Open(filePath);
    std::shared_ptr<arrow::io::InputStream> fileInput = *maybeFile;

    arrow::csv::ReadOptions readOptions = arrow::csv::ReadOptions::Defaults();
    arrow::csv::ParseOptions parseOptions = arrow::csv::ParseOptions::Defaults();
    arrow::csv::ConvertOptions convertOptions = arrow::csv::ConvertOptions::Defaults();

    arrow::Result<std::shared_ptr<arrow::csv::TableReader>> maybeReader = arrow::csv::TableReader::Make(ioContext,
                                                    fileInput,
                                                    readOptions,
                                                    parseOptions,
                                                    convertOptions);
    if (!maybeReader.ok()) {
     std::cout << "Error while instantiating TableReader!" << std::endl;
    }
    std::shared_ptr<arrow::csv::TableReader> reader = *maybeReader;

    arrow::Result<std::shared_ptr<arrow::Table>> maybeTable = reader->Read();
    if (!maybeTable.ok()) {
      std::cout << "Error while read table from CSV file!" << std::endl;
    }
    std::shared_ptr<arrow::Table> table = *maybeTable;
    return table;
  }
}
