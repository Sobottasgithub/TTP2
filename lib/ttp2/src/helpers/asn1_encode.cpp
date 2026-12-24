#include "../../include/helpers/asn1_encode.h"
#include "../../include/helpers/asn1_helpers.h"
#include "../../include/helpers/asn1_tdfs_encode.h"
#include "../../include/packets/tdfs_packet_types.h"
#include "../../include/packets/packet_types.h"

#include <stdexcept>
#include <variant>

namespace ttp2::asn1::encode {
  static asn1_node definition = nullptr;
  
  std::vector<unsigned char> Encode::encode(ttp2::Packet::packetVariants packet) {
    asn1_node asn1Packet = nullptr;
    char errorDescription[ASN1_MAX_ERROR_DESCRIPTION_SIZE];

    if (definition == nullptr) {
      if (asn1_array2tree(packets_asn1_tab, &definition, errorDescription) != ASN1_SUCCESS) {
        std::string errorDescriptionString = errorDescription;
        throw std::invalid_argument("Error in encode when loading asn1: " + errorDescriptionString);
      }
    }

    asn1_create_element(definition, "Packets.Packet", &asn1Packet);

    if (std::holds_alternative<ttp2::Packet::CommonPacket>(packet)) {
      ttp2::Packet::CommonPacket commonPacket = std::get<ttp2::Packet::CommonPacket>(packet);
      int status = asn1_write_value(asn1Packet, "packet", "commonPacket", 0);

      const std::string identifier = "packet.commonPacket";
      asn1Packet = ttp2::Asn1Helpers::asn1EncodePayload(commonPacket.id, asn1Packet, (identifier + ".id").c_str());
      encodePayloadVariants(asn1Packet, identifier, commonPacket.payload);
    } else if (std::holds_alternative<ttp2::Packet::TdfsPacket>(packet)) {
      ttp2::Packet::TdfsPacket tdfsPacket = std::get<ttp2::Packet::TdfsPacket>(packet);
      int status = asn1_write_value(asn1Packet, "packet", "tdfsPacket", 0);

      const std::string identifier = "packet.tdfsPacket";
      asn1Packet = ttp2::Asn1Helpers::asn1EncodePayload(tdfsPacket.id, asn1Packet, (identifier + ".id").c_str());
      asn1Packet = ttp2::Asn1Helpers::asn1EncodePayload(tdfsPacket.requestId, asn1Packet, (identifier + ".requestId").c_str());
      asn1Packet = ttp2::Asn1Helpers::asn1EncodePayload(tdfsPacket.status, asn1Packet, (identifier + ".status").c_str());
      
      encodePayloadVariants(asn1Packet, identifier, tdfsPacket.payload);
    }

    int derLen = 0;
    asn1_der_coding(asn1Packet, "", nullptr, &derLen, nullptr);
    std::vector<unsigned char> buffer(derLen);
    if (asn1_der_coding(asn1Packet, "", buffer.data(), &derLen, errorDescription) !=
        ASN1_SUCCESS) {
      std::string errorDescriptionString = errorDescription;
      throw std::invalid_argument("Error while encoding packet: " + errorDescriptionString);
      abort();
    }

    asn1_delete_structure(&asn1Packet);

    return buffer;
  }

  void Encode::encodePayloadVariants(asn1_node& asn1Packet, const std::string& identifier, ttp2::Packet::payloadVariants& payloadVariants) {
    std::visit([&asn1Packet, &identifier](const auto& payload) {
      using PacketType = std::decay_t<decltype(payload)>;
      if constexpr (std::is_same_v<PacketType, ttp2::Packet::Common::Standard>) {
        asn1Packet = encodeStandard(asn1Packet, payload, identifier);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Common::File>) {
        asn1Packet = encodeFile(asn1Packet, payload, identifier);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Common::ViewportRequest>) {
        asn1Packet = encodeViewportRequest(asn1Packet, payload, identifier);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Common::Viewport>) {
        asn1Packet = encodeViewport(asn1Packet, payload, identifier);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Common::TqlQuery>) {
        asn1Packet = encodeTqlQuery(asn1Packet, payload, identifier);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Common::Error>) {
        asn1Packet = encodeError(asn1Packet, payload, identifier);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Common::Universal>) {
        asn1Packet = encodeUniversal(asn1Packet, payload, identifier);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Tdfs::FloatingNode>) {
        asn1Packet = Tdfs::encodeFloatingNode(asn1Packet, payload, identifier);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Tdfs::Ls>) {
        asn1Packet = Tdfs::encodeLs(asn1Packet, payload, identifier);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Tdfs::LsSolution>) {
        asn1Packet = Tdfs::encodeLsSolution(asn1Packet, payload, identifier);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Tdfs::CopyFromLocal>) {
        asn1Packet = Tdfs::encodeCopyFromLocal(asn1Packet, payload, identifier);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Tdfs::Mkdir>) {
        asn1Packet = Tdfs::encodeMkdir(asn1Packet, payload, identifier);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Tdfs::Cd>) {
        asn1Packet = Tdfs::encodeCd(asn1Packet, payload, identifier);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Tdfs::Rm>) {
        asn1Packet = Tdfs::encodeRm(asn1Packet, payload, identifier);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Tdfs::Error>) {
        asn1Packet = Tdfs::encodeTdfsError(asn1Packet, payload, identifier);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Tdfs::CopyToLocal>) {
        asn1Packet = Tdfs::encodeCopyToLocal(asn1Packet, payload, identifier);
      } else {
        throw std::invalid_argument("Error encoding payload: Unknown type!");
      }
    }, payloadVariants);
  }

  asn1_node Encode::encodeStandard(asn1_node packet, ttp2::Packet::Common::Standard standard, const std::string identifier) {
    const std::string payloadIdentifier = identifier + ".payload";
    int status = asn1_write_value(packet, payloadIdentifier.c_str(), "standard", 0);
    if (status != ASN1_SUCCESS) {
      throw std::invalid_argument("ASN1 set payload as standard failed!");
    }

    return ttp2::Asn1Helpers::asn1EncodePayload(standard.payload, packet, (payloadIdentifier + ".standard.payload").c_str());
  }
  
  asn1_node Encode::encodeFile(asn1_node packet, ttp2::Packet::Common::File file, const std::string identifier) {
    const std::string payloadIdentifier = identifier + ".payload";
    int status = asn1_write_value(packet, payloadIdentifier.c_str(), "file", 0);
    if (status != ASN1_SUCCESS) {
      throw std::invalid_argument("ASN1 set payload as file failed!");
    }

    std::string filePathString = file.filePath;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(filePathString, packet, (payloadIdentifier + ".file.filePath").c_str());

    int start = file.start;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(start, packet, (payloadIdentifier + ".file.start").c_str());

    int end = file.end;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(end, packet, (payloadIdentifier + ".file.end").c_str());

    std::shared_ptr<arrow::Table> table = file.payload;
    std::shared_ptr<arrow::Buffer> buffer = ttp2::Asn1Helpers::tableToBuffer(table);
    if (buffer->size() > 0) {
      packet = ttp2::Asn1Helpers::asn1EncodePayload(buffer->data(), buffer->size(), packet, (payloadIdentifier + ".file.payload").c_str());
    }

    return packet;
  }
  
  asn1_node Encode::encodeViewportRequest(asn1_node packet, ttp2::Packet::Common::ViewportRequest viewportRequest, const std::string identifier) {
    const std::string payloadIdentifier = identifier + ".payload";
    int status = asn1_write_value(packet, payloadIdentifier.c_str(), "viewportRequest", 0);
    if (status != ASN1_SUCCESS) {
      throw std::invalid_argument("ASN1 set payload as viewport request failed!");
    }

    // Write content
    // X
    int xStart = viewportRequest.xStart;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(xStart, packet, (payloadIdentifier + ".viewportRequest.xStart").c_str());
    int xEnd = viewportRequest.xEnd;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(xEnd, packet, (payloadIdentifier + ".viewportRequest.xEnd").c_str());

    // Y
    int yStart = viewportRequest.yStart;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(yStart, packet, (payloadIdentifier + ".viewportRequest.yStart").c_str());
    int yEnd = viewportRequest.yEnd;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(yEnd, packet, (payloadIdentifier + ".viewportRequest.yEnd").c_str());
    return packet;
  }

  asn1_node Encode::encodeViewport(asn1_node packet, ttp2::Packet::Common::Viewport viewport, const std::string identifier) {
    const std::string payloadIdentifier = identifier + ".payload";
    int status = asn1_write_value(packet, payloadIdentifier.c_str(), "viewport", 0);
    if (status != ASN1_SUCCESS) {
      throw std::invalid_argument("ASN1 set payload as viewport failed!");
    }

    // Write content
    // X
    int xStart = viewport.xStart;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(xStart, packet, (payloadIdentifier + ".viewport.xStart").c_str());
    int xEnd = viewport.xEnd;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(xEnd, packet, (payloadIdentifier + ".viewport.xEnd").c_str());

    // Y
    int yStart = viewport.yStart;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(yStart, packet, (payloadIdentifier + ".viewport.yStart").c_str());
    int yEnd = viewport.yEnd;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(yEnd, packet, (payloadIdentifier + ".viewport.yEnd").c_str());

    std::shared_ptr<arrow::Table> table = viewport.payload;
    std::shared_ptr<arrow::Buffer> buffer = ttp2::Asn1Helpers::tableToBuffer(table);
    packet = ttp2::Asn1Helpers::asn1EncodePayload(buffer->data(), buffer->size(), packet, (payloadIdentifier + ".viewport.payload").c_str());
    return packet;
  }

  asn1_node Encode::encodeTqlQuery(asn1_node packet, ttp2::Packet::Common::TqlQuery tqlQuery, const std::string identifier) {
    const std::string payloadIdentifier = identifier + ".payload";
    int status = asn1_write_value(packet, payloadIdentifier.c_str(), "tqlQuery", 0);
    if (status != ASN1_SUCCESS) {
      throw std::invalid_argument("ASN1 set payload as tql query failed!");
    }

    // Write content
    std::string query = tqlQuery.query;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(query, packet, (payloadIdentifier + ".tqlQuery.query").c_str());
    return packet;
  }

  asn1_node Encode::encodeError(asn1_node packet, ttp2::Packet::Common::Error error, const std::string identifier) {
    const std::string payloadIdentifier = identifier + ".payload";
    int status = asn1_write_value(packet, payloadIdentifier.c_str(), "error", 0);
    if (status != ASN1_SUCCESS) {
      throw std::invalid_argument("ASN1 set payload as error failed!");
    }

    // Write content
    int errorCode = error.code;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(errorCode, packet, (payloadIdentifier + ".error.code").c_str());

    std::string errorMessage = error.message;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(errorMessage, packet, (payloadIdentifier + ".error.message").c_str());
    
    return packet;
  }

  asn1_node Encode::encodeUniversal(asn1_node packet, ttp2::Packet::Common::Universal universal, const std::string identifier) {
    const std::string payloadIdentifier = identifier + ".payload";
    int status = asn1_write_value(packet, payloadIdentifier.c_str(), "universal", 0);
    if (status != ASN1_SUCCESS) {
      throw std::invalid_argument("ASN1 set payload as universal failed!");
    }

    // Write contents
    int type = universal.type;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(type, packet, (payloadIdentifier + ".universal.type").c_str());
    packet = ttp2::Asn1Helpers::asn1EncodePayload(universal.bytes.data(), universal.bytes.size(), packet, (payloadIdentifier + ".universal.bytes").c_str());

    return packet;
  }
}
