#include "../../include/helpers/asn1_encode.h"
#include "../../include/helpers/asn1_helpers.h"
#include "../../include/helpers/asn1_tdfs_encode.h"
#include "../../include/packets/tdfs_packet_types.h"
#include "../../include/packets/packet_types.h"

#include <stdexcept>
#include <variant>

namespace ttp2::asn1::encode {
  static asn1_node definition = nullptr;
  
  std::vector<unsigned char> Encode::encode(ttp2::Packet::payloadVariants payload, int id) {
    asn1_node packet = nullptr;
    char errorDescription[ASN1_MAX_ERROR_DESCRIPTION_SIZE];

    if (definition == nullptr) {
      if (asn1_array2tree(packets_asn1_tab, &definition, errorDescription) != ASN1_SUCCESS) {
        std::string errorDescriptionString = errorDescription;
        throw std::invalid_argument("Error in encode when loading asn1: " + errorDescriptionString);
      }
    }

    asn1_create_element(definition, "Packets.Packet", &packet);
    packet = ttp2::Asn1Helpers::asn1EncodePayload(id, packet, "id");

    std::visit([&packet](const auto& payload) {
      using PacketType = std::decay_t<decltype(payload)>;
      if constexpr (std::is_same_v<PacketType, ttp2::Packet::Standard>) {
        packet = encodeStandard(packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::File>) {
        packet = encodeFile(packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::ViewportRequest>) {
        packet = encodeViewportRequest(packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Viewport>) {
        packet = encodeViewport(packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::TqlQuery>) {
        packet = encodeTqlQuery(packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Error>) {
        packet = encodeError(packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Universal>) {
        packet = encodeUniversal(packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::FloatingNode>) {
        packet = tdfs::encodeFloatingNode(packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::Ls>) {
        packet = tdfs::encodeLs(packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::LsSolution>) {
        packet = tdfs::encodeLsSolution(packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::CopyFromLocal>) {
        packet = tdfs::encodeCopyFromLocal(packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::Mkdir>) {
        packet = tdfs::encodeMkdir(packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::Cd>) {
        packet = tdfs::encodeCd(packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::Rm>) {
        packet = tdfs::encodeRm(packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::Error>) {
        packet = tdfs::encodeTdfsError(packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::CopyToLocal>) {
        packet = tdfs::encodeCopyToLocal(packet, payload);
      } else {
        throw std::invalid_argument("Error encoding payload: Unknown type!");
      }
    }, payload);

    int derLen = 0;
    asn1_der_coding(packet, "", nullptr, &derLen, nullptr);
    std::vector<unsigned char> buffer(derLen);
    if (asn1_der_coding(packet, "", buffer.data(), &derLen, errorDescription) !=
        ASN1_SUCCESS) {
      std::string errorDescriptionString = errorDescription;
      throw std::invalid_argument("Error while encoding packet: " + errorDescriptionString);
      abort();
    }

    asn1_delete_structure(&packet);

    return buffer;
  }

  asn1_node Encode::encodeStandard(asn1_node packet, ttp2::Packet::Standard standard) {
    // Write structure
    int status = asn1_write_value(packet, "payload", "standard", 0);

    if (status != ASN1_SUCCESS) {
      throw std::invalid_argument("ASN1 set payload as standard failed!");
    }

    // Write contents
    return ttp2::Asn1Helpers::asn1EncodePayload(standard.payload, packet, "payload.standard.payload");
  }
  
  asn1_node Encode::encodeFile(asn1_node packet, ttp2::Packet::File file) {
    // Write structure
    int status = asn1_write_value(packet, "payload", "file", 0);

    if (status != ASN1_SUCCESS) {
      throw std::invalid_argument("ASN1 set payload as file failed!");
    }

    // Write contents
    std::string filePathString = file.filePath;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(filePathString, packet, "payload.file.filePath");

    int start = file.start;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(start, packet, "payload.file.start");

    int end = file.end;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(end, packet, "payload.file.end");

    std::shared_ptr<arrow::Table> table = file.payload;
    std::shared_ptr<arrow::Buffer> buffer = ttp2::Asn1Helpers::tableToBuffer(table);
    if (buffer->size() > 0) {
      packet = ttp2::Asn1Helpers::asn1EncodePayload(buffer->data(), buffer->size(), packet, "payload.file.payload");
    }

    return packet;
  }
  
  asn1_node Encode::encodeViewportRequest(asn1_node packet, ttp2::Packet::ViewportRequest viewportRequest) {
    // Write structure
    int status = asn1_write_value(packet, "payload", "viewportRequest", 0);

    if (status != ASN1_SUCCESS) {
      throw std::invalid_argument("ASN1 set payload as viewport request failed!");
    }

    // Write content
    // X
    int xStart = viewportRequest.xStart;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(xStart, packet, "payload.viewportRequest.xStart");
    int xEnd = viewportRequest.xEnd;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(xEnd, packet, "payload.viewportRequest.xEnd");

    // Y
    int yStart = viewportRequest.yStart;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(yStart, packet, "payload.viewportRequest.yStart");
    int yEnd = viewportRequest.yEnd;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(yEnd, packet, "payload.viewportRequest.yEnd");
    return packet;
  }
  
  asn1_node Encode::encodeViewport(asn1_node packet, ttp2::Packet::Viewport viewport) {
    // Write structure
    int status = asn1_write_value(packet, "payload", "viewport", 0);

    if (status != ASN1_SUCCESS) {
      throw std::invalid_argument("ASN1 set payload as viewport failed!");
    }

    // Write content
    // X
    int xStart = viewport.xStart;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(xStart, packet, "payload.viewport.xStart");
    int xEnd = viewport.xEnd;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(xEnd, packet, "payload.viewport.xEnd");

    // Y
    int yStart = viewport.yStart;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(yStart, packet, "payload.viewport.yStart");
    int yEnd = viewport.yEnd;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(yEnd, packet, "payload.viewport.yEnd");

    std::shared_ptr<arrow::Table> table = viewport.payload;
    std::shared_ptr<arrow::Buffer> buffer = ttp2::Asn1Helpers::tableToBuffer(table);
    packet = ttp2::Asn1Helpers::asn1EncodePayload(buffer->data(), buffer->size(), packet, "payload.viewport.payload");
    return packet;
  }
  
  asn1_node Encode::encodeTqlQuery(asn1_node packet, ttp2::Packet::TqlQuery tqlQuery) {
    // Write structure
    int status = asn1_write_value(packet, "payload", "tqlQuery", 0);
    if (status != ASN1_SUCCESS) {
      throw std::invalid_argument("ASN1 set payload as tql query failed!");
    }

    // Write content
    std::string query = tqlQuery.query;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(query, packet, "payload.tqlQuery.query");
    return packet;
  }

  asn1_node Encode::encodeError(asn1_node packet, ttp2::Packet::Error error) {
    // Write structure
    int status = asn1_write_value(packet, "payload", "error", 0);
    if (status != ASN1_SUCCESS) {
      throw std::invalid_argument("ASN1 set payload as error failed!");
    }

    // Write content
    int errorCode = error.code;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(errorCode, packet, "payload.error.code");

    std::string errorMessage = error.message;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(errorMessage, packet, "payload.error.message");
    
    return packet;
  }

  asn1_node Encode::encodeUniversal(asn1_node packet, ttp2::Packet::Universal universal) {
    // Write structure
    int status = asn1_write_value(packet, "payload", "universal", 0);

    if (status != ASN1_SUCCESS) {
      throw std::invalid_argument("ASN1 set payload as universal failed!");
    }

    // Write contents
    int type = universal.type;
    packet = ttp2::Asn1Helpers::asn1EncodePayload(type, packet, "payload.universal.type");
    packet = ttp2::Asn1Helpers::asn1EncodePayload(universal.bytes.data(), universal.bytes.size(), packet, "payload.universal.bytes");

    return packet;
  }
}
