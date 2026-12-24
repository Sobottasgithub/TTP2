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
      int status = asn1_read_value(packet, "packet", packetTypeName, &packetBranchSize);
      std::string packetTypeNameString = packetTypeName;

      if (packetTypeNameString == "commonPacket") {
        ttp2::Packet::CommonPacket commonPacket;
        const std::string identifier = "packet.commonPacket";
        commonPacket.id = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".id").c_str());
        commonPacket.payload = decodePayloadVariants(packet, identifier);
        data.packet = commonPacket;
      } else if (packetTypeNameString == "tdfsPacket") {
        ttp2::Packet::TdfsPacket tdfsPacket;
        const std::string identifier = "packet.tdfsPacket";
        tdfsPacket.id = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".id").c_str());
        tdfsPacket.requestId = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".requestId").c_str());
        tdfsPacket.status = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, (identifier + ".status").c_str());
        tdfsPacket.payload = decodePayloadVariants(packet, identifier);
        data.packet = tdfsPacket;
      }
    } else {
      throw std::invalid_argument("Error decoding ASN1");
    }

    asn1_delete_structure(&packet);

    return data;
  }

  ttp2::Packet::payloadVariants Decode::decodePayloadVariants(asn1_node& packet, const std::string& identifier) {
    ttp2::Packet::payloadVariants payloadVariant;
    char typeName[64];
    int branchSize = sizeof(typeName);
    int status = asn1_read_value(packet, (identifier + ".payload").c_str(), typeName, &branchSize);
    std::string typeNameString = typeName;
    if (typeNameString == "standard") {
      payloadVariant = decodeStandard(packet, identifier);
    } else if (typeNameString == "file") {
      payloadVariant = decodeFile(packet, identifier);
    } else if (typeNameString == "viewportRequest") {
      payloadVariant = decodeViewportRequest(packet, identifier);
    } else if (typeNameString == "viewport") {
      payloadVariant = decodeViewport(packet, identifier);
    } else if (typeNameString == "tqlQuery") {
      payloadVariant = decodeTqlQuery(packet, identifier);
    } else if (typeNameString == "error") {
      payloadVariant = decodeError(packet, identifier);
    } else if (typeNameString == "universal") {
      payloadVariant = decodeUniversal(packet, identifier);
    } else if (typeNameString == "floatingNode") {
      payloadVariant = Tdfs::decodeFloatingNode(packet, identifier);
    } else if (typeNameString == "ls") {
      payloadVariant = Tdfs::decodeLs(packet, identifier);
    } else if (typeNameString == "lsSolution") {
      payloadVariant = Tdfs::decodeLsSolution(packet, identifier);
    } else if (typeNameString == "copyFromLocal") {
      payloadVariant = Tdfs::decodeCopyFromLocal(packet, identifier);
    } else if (typeNameString == "mkdir") {
      payloadVariant = Tdfs::decodeMkdir(packet, identifier);
    } else if (typeNameString == "cd") {
      payloadVariant = Tdfs::decodeCd(packet, identifier);
    } else if (typeNameString == "rm") {
      payloadVariant = Tdfs::decodeRm(packet, identifier);
    } else if (typeNameString == "tdfsError") {
      payloadVariant = Tdfs::decodeTdfsError(packet, identifier);
    } else if (typeNameString == "copyToLocal") {
      payloadVariant = Tdfs::decodeCopyToLocal(packet, identifier);
    } else {
      throw std::invalid_argument("Error decoding payload: Unknown type!");
    }
    return payloadVariant;
  }

  ttp2::Packet::Common::Standard Decode::decodeStandard(asn1_node& packet, const std::string identifier) {
    ttp2::Packet::Common::Standard standard;
    standard.payload = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, (identifier + ".payload.standard.payload").c_str());
    return standard;
  }
  
  ttp2::Packet::Common::File Decode::decodeFile(asn1_node& packet, const std::string identifier) {
    ttp2::Packet::Common::File file;
    file.filePath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, (identifier + ".payload.file.filePath").c_str());
    file.start = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.file.start").c_str());
    file.end = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.file.end").c_str());

    std::vector<uint8_t> buffer = ttp2::Asn1Helpers::asn1DecodePayloadBuffer(packet, (identifier + ".payload.file.payload").c_str());
    // const uint8_t* bufferConst = buffer.data();
    file.payload = ttp2::Asn1Helpers::bufferToTable(buffer.data(), buffer.size());

    return file;
  }

  ttp2::Packet::Common::ViewportRequest Decode::decodeViewportRequest(asn1_node& packet, const std::string identifier) {
    ttp2::Packet::Common::ViewportRequest viewportRequest;

    viewportRequest.xStart = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.viewportRequest.xStart").c_str());
    viewportRequest.xEnd = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.viewportRequest.xEnd").c_str());
    viewportRequest.yStart = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.viewportRequest.yStart").c_str());
    viewportRequest.yEnd = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.viewportRequest.yEnd").c_str());

    return viewportRequest;
  }
  
  ttp2::Packet::Common::Viewport Decode::decodeViewport(asn1_node& packet, const std::string identifier) {
    ttp2::Packet::Common::Viewport viewport;
    viewport.xStart = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.viewport.xStart").c_str());
    viewport.xEnd = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.viewport.xEnd").c_str());
    viewport.yStart = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.viewport.yStart").c_str());
    viewport.yEnd = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.viewport.yEnd").c_str());
    std::vector<uint8_t> buffer = ttp2::Asn1Helpers::asn1DecodePayloadBuffer(packet, (identifier + ".payload.viewport.payload").c_str());
    viewport.payload = ttp2::Asn1Helpers::bufferToTable(buffer.data(), buffer.size());

    return viewport;
  }
  
  ttp2::Packet::Common::TqlQuery Decode::decodeTqlQuery(asn1_node& packet, const std::string identifier) {
    ttp2::Packet::Common::TqlQuery tqlQuery;
    tqlQuery.query = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, (identifier + ".payload.tqlQuery.query").c_str());
    return tqlQuery;
  }

  ttp2::Packet::Common::Error Decode::decodeError(asn1_node& packet, const std::string identifier) {
    ttp2::Packet::Common::Error error;
    error.code = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.error.code").c_str());
    error.message = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, (identifier + ".payload.error.message").c_str());
    return error;
  }

  ttp2::Packet::Common::Universal Decode::decodeUniversal(asn1_node& packet, const std::string identifier) {
    ttp2::Packet::Common::Universal universal;
    universal.type = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.universal.type").c_str());
    universal.bytes = ttp2::Asn1Helpers::asn1DecodePayloadBuffer(packet, (identifier + ".payload.universal.bytes").c_str());
    return universal;
  }
}
