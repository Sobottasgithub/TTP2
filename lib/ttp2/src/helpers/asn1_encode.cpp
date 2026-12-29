#include "../../include/ttp2/helpers/asn1_encode.h"
#include "../../include/ttp2/helpers/asn1_helpers.h"
#include "../../include/ttp2/helpers/asn1_tdfs_encode.h"
#include "../../include/ttp2/tdfs_packet_types.h"
#include "../../include/ttp2/packet_types.h"

#include <stdexcept>
#include <type_traits>
#include <variant>

namespace ttp2::asn1::encode {
  static asn1_node definition = nullptr;
  
  std::vector<unsigned char> Encode::encode(ttp2::Packet::Packet& packet) {
    asn1_node asn1Packet = nullptr;
    char errorDescription[ASN1_MAX_ERROR_DESCRIPTION_SIZE];

    if (definition == nullptr) {
      if (asn1_array2tree(packets_asn1_tab, &definition, errorDescription) != ASN1_SUCCESS) {
        std::string errorDescriptionString = errorDescription;
        throw std::invalid_argument("Error in encode when loading asn1: " + errorDescriptionString);
      }
    }

    asn1_create_element(definition, "Packets.Packet", &asn1Packet);
    asn1Packet = ttp2::Asn1Helpers::asn1EncodePayload(packet.id, asn1Packet, "id");
    asn1Packet = ttp2::Asn1Helpers::asn1EncodePayload(packet.requestId, asn1Packet, "requestId");
    asn1Packet = ttp2::Asn1Helpers::asn1EncodePayload(packet.processId, asn1Packet, "processId");

    std::visit([&asn1Packet](const auto& payload) {
      using PacketType = std::decay_t<decltype(payload)>;
      if constexpr (std::is_same_v<PacketType, ttp2::Packet::Standard>) {
        asn1Packet = encodeStandard(asn1Packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::File>) {
        asn1Packet = encodeFile(asn1Packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::ViewportRequest>) {
        asn1Packet = encodeViewportRequest(asn1Packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Viewport>) {
        asn1Packet = encodeViewport(asn1Packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::TqlQuery>) {
        asn1Packet = encodeTqlQuery(asn1Packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Error>) {
        asn1Packet = encodeError(asn1Packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::Universal>) {
        asn1Packet = encodeUniversal(asn1Packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::FloatingNode>) {
        asn1Packet = tdfs::encodeFloatingNode(asn1Packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::Ls>) {
        asn1Packet = tdfs::encodeLs(asn1Packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::LsSolution>) {
        asn1Packet = tdfs::encodeLsSolution(asn1Packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::CopyFromLocal>) {
        asn1Packet = tdfs::encodeCopyFromLocal(asn1Packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::Mkdir>) {
        asn1Packet = tdfs::encodeMkdir(asn1Packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::Cd>) {
        asn1Packet = tdfs::encodeCd(asn1Packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::Rm>) {
        asn1Packet = tdfs::encodeRm(asn1Packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::Error>) {
        asn1Packet = tdfs::encodeTdfsError(asn1Packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::CopyToLocal>) {
        asn1Packet = tdfs::encodeCopyToLocal(asn1Packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::Snippet>) {
        asn1Packet = tdfs::encodeSnippet(asn1Packet, payload);
      } else if constexpr (std::is_same_v<PacketType, ttp2::Packet::tdfs::Replication>) {
        asn1Packet = tdfs::encodeReplication(asn1Packet, payload);
      } else {
        throw std::invalid_argument("Error encoding payload: Unknown type!");
      }
    }, packet.payload);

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
