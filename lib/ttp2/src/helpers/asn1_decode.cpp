#include "../../include/helpers/asn1_decode.h"
#include "../../include/helpers/asn1_helpers.h"
#include "../../include/helpers/asn1_tdfs_decode.h"
#include "../../include/packets/tdfs_packet_types.h"

#include <libtasn1.h>
#include <stdexcept>

namespace ttp2::asn1::decode {
  static asn1_node definition = nullptr;
  
  ttp2::Packet::Packet Decode::decode(std::vector<char> derBuffer) {
    char errorDescription[ASN1_MAX_ERROR_DESCRIPTION_SIZE];
    ttp2::Packet::Packet data;
    asn1_node packet = nullptr;

    if (definition == nullptr) {
      if (asn1_array2tree(packets_asn1_tab, &definition, errorDescription) != ASN1_SUCCESS) {
        throw std::runtime_error(errorDescription);
      }
    }

    asn1_create_element(definition, "Packets.Packet", &packet);

    if (asn1_der_decoding(&packet, derBuffer.data(), derBuffer.size(), errorDescription) ==
        ASN1_SUCCESS) {

      char packetTypeName[64];
      int packetBranchSize = sizeof(packetTypeName);
      int status = asn1_read_value(packet, "payload", packetTypeName, &packetBranchSize);
      std::string packetTypeNameString = packetTypeName;

      if (packetTypeNameString == "commonPacket") {
        ttp2::Packet::CommonPacket commonPacket;
        commonPacket.id = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (packetTypeNameString + ".id").c_str());

        char typeName[64];
        int branchSize = sizeof(typeName);
        status = asn1_read_value(packet, (packetTypeNameString + ".payload").c_str(), typeName, &branchSize);
        std::string typeNameString = typeName;
        if (typeNameString == "standard") {
          commonPacket.payload = decodeStandard(packet, packetTypeNameString);
        } else if (typeNameString == "file") {
          commonPacket.payload = decodeFile(packet, packetTypeNameString);
        } else if (typeNameString == "viewportRequest") {
          commonPacket.payload = decodeViewportRequest(packet, packetTypeNameString);
        } else if (typeNameString == "viewport") {
          commonPacket.payload = decodeViewport(packet, packetTypeNameString);
        } else if (typeNameString == "tqlQuery") {
          commonPacket.payload = decodeTqlQuery(packet, packetTypeNameString);
        } else if (typeNameString == "error") {
          commonPacket.payload = decodeError(packet, packetTypeNameString);
        } else if (typeNameString == "universal") {
          commonPacket.payload = decodeUniversal(packet, packetTypeNameString);
        } else if (typeNameString == "floatingNode") {
          commonPacket.payload = Tdfs::decodeFloatingNode(packet, packetTypeNameString);
        } else if (typeNameString == "ls") {
          commonPacket.payload = Tdfs::decodeLs(packet, packetTypeNameString);
        } else if (typeNameString == "lsSolution") {
          commonPacket.payload = Tdfs::decodeLsSolution(packet, packetTypeNameString);
        } else if (typeNameString == "copyFromLocal") {
          commonPacket.payload = Tdfs::decodeCopyFromLocal(packet, packetTypeNameString);
        } else if (typeNameString == "mkdir") {
          commonPacket.payload = Tdfs::decodeMkdir(packet, packetTypeNameString);
        } else if (typeNameString == "cd") {
          commonPacket.payload = Tdfs::decodeCd(packet, packetTypeNameString);
        } else if (typeNameString == "rm") {
          commonPacket.payload = Tdfs::decodeRm(packet, packetTypeNameString);
        } else if (typeNameString == "tdfsError") {
          commonPacket.payload = Tdfs::decodeTdfsError(packet, packetTypeNameString);
        } else if (typeNameString == "copyToLocal") {
          commonPacket.payload = Tdfs::decodeCopyToLocal(packet, packetTypeNameString);
        } else {
          throw std::invalid_argument("Error decoding payload: Unknown type!");
        }
        data.packet = commonPacket;
      }
    } else {
      throw std::invalid_argument("Error decoding ASN1");
    }

    asn1_delete_structure(&packet);

    return data;
  }

  ttp2::Packet::Common::Standard Decode::decodeStandard(asn1_node packet, const std::string identifier) {
    ttp2::Packet::Common::Standard standard;
    standard.payload = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, (identifier + ".payload.standard.payload").c_str());
    return standard;
  }
  
  ttp2::Packet::Common::File Decode::decodeFile(asn1_node packet, const std::string identifier) {
    ttp2::Packet::Common::File file;
    file.filePath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, (identifier + ".payload.file.filePath").c_str());
    file.start = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.file.start").c_str());
    file.end = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.file.end").c_str());

    std::vector<uint8_t> buffer = ttp2::Asn1Helpers::asn1DecodePayloadBuffer(packet, (identifier + "payload.file.payload").c_str());
    // const uint8_t* bufferConst = buffer.data();
    file.payload = ttp2::Asn1Helpers::bufferToTable(buffer.data(), buffer.size());

    return file;
  }

  ttp2::Packet::Common::ViewportRequest Decode::decodeViewportRequest(asn1_node packet, const std::string identifier) {
    ttp2::Packet::Common::ViewportRequest viewportRequest;

    viewportRequest.xStart = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.viewportRequest.xStart").c_str());
    viewportRequest.xEnd = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.viewportRequest.xEnd").c_str());
    viewportRequest.yStart = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.viewportRequest.yStart").c_str());
    viewportRequest.yEnd = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.viewportRequest.yEnd").c_str());

    return viewportRequest;
  }
  
  ttp2::Packet::Common::Viewport Decode::decodeViewport(asn1_node packet, const std::string identifier) {
    ttp2::Packet::Common::Viewport viewport;
    viewport.xStart = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.viewport.xStart").c_str());
    viewport.xEnd = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.viewport.xEnd").c_str());
    viewport.yStart = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.viewport.yStart").c_str());
    viewport.yEnd = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.viewport.yEnd").c_str());
    std::vector<uint8_t> buffer = ttp2::Asn1Helpers::asn1DecodePayloadBuffer(packet, (identifier + ".payload.viewport.payload").c_str());
    viewport.payload = ttp2::Asn1Helpers::bufferToTable(buffer.data(), buffer.size());

    return viewport;
  }
  
  ttp2::Packet::Common::TqlQuery Decode::decodeTqlQuery(asn1_node packet, const std::string identifier) {
    ttp2::Packet::Common::TqlQuery tqlQuery;
    tqlQuery.query = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, (identifier + ".payload.tqlQuery.query").c_str());
    return tqlQuery;
  }

  ttp2::Packet::Common::Error Decode::decodeError(asn1_node packet, const std::string identifier) {
    ttp2::Packet::Common::Error error;
    error.code = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.error.code").c_str());
    error.message = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, (identifier + ".payload.error.message").c_str());
    return error;
  }

  ttp2::Packet::Common::Universal Decode::decodeUniversal(asn1_node packet, const std::string identifier) {
    ttp2::Packet::Common::Universal universal;
    universal.type = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.universal.type").c_str());
    universal.bytes = ttp2::Asn1Helpers::asn1DecodePayloadBuffer(packet, (identifier + ".payload.universal.bytes").c_str());
    return universal;
  }
}
