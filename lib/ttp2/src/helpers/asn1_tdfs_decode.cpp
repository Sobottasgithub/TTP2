#include "../../include/helpers/asn1_tdfs_decode.h"
#include "../../include/helpers/asn1_helpers.h"
#include "../../include/packets/tdfs_packet_types.h"
#include <libtasn1.h>

namespace ttp2::asn1::decode {
  namespace Tdfs {
    ttp2::Packet::Tdfs::FloatingNode decodeFloatingNode(asn1_node& packet, const std::string identifier) {
      ttp2::Packet::Tdfs::FloatingNode floatingNode;
      floatingNode.isFloating = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, (identifier + ".payload.floatingNode.isFloating").c_str());
      return floatingNode;
    }

    ttp2::Packet::Tdfs::Ls decodeLs(asn1_node& packet, const std::string identifier) {
      ttp2::Packet::Tdfs::Ls ls;
      ls.requestId = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.ls.requestId").c_str());
      ls.directory = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, (identifier + ".payload.ls.directory").c_str());
      return ls;
    }
    
    ttp2::Packet::Tdfs::LsSolution decodeLsSolution(asn1_node& packet, const std::string identifier) {
      ttp2::Packet::Tdfs::LsSolution lsSolution;
      lsSolution.requestId = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.lsSolution.requestId").c_str());
      lsSolution.content = ttp2::Asn1Helpers::asn1DecodePayloadVector(packet, (identifier + ".payload.lsSolution.directoryItems").c_str());
      lsSolution.status = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, (identifier + ".payload.lsSolution.status").c_str());
      return lsSolution;
    }

    ttp2::Packet::Tdfs::CopyFromLocal decodeCopyFromLocal(asn1_node& packet, const std::string identifier) {
      ttp2::Packet::Tdfs::CopyFromLocal copyFromLocal;

      copyFromLocal.requestId = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.copyFromLocal.requestId").c_str());
      copyFromLocal.fromFilePath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, (identifier + ".payload.copyFromLocal.fromFilePath").c_str());
      copyFromLocal.toFilePath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, (identifier + ".payload.copyFromLocal.toFilePath").c_str());
      copyFromLocal.start = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.copyFromLocal.start").c_str());
      copyFromLocal.end = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.copyFromLocal.end").c_str());

      std::vector<uint8_t> buffer = ttp2::Asn1Helpers::asn1DecodePayloadBuffer(packet, (identifier + ".payload.copyFromLocal.payload").c_str());
      copyFromLocal.payload = ttp2::Asn1Helpers::bufferToTable(buffer.data(), buffer.size());

      return copyFromLocal;
    }

    ttp2::Packet::Tdfs::Mkdir decodeMkdir(asn1_node& packet, const std::string identifier) {
      ttp2::Packet::Tdfs::Mkdir mkdir;
      mkdir.requestId = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.mkdir.requestId").c_str());
      mkdir.dirPath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, (identifier + ".payload.mkdir.dirPath").c_str());
      mkdir.currentDirPath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, (identifier + ".payload.mkdir.currentDirPath").c_str());
      mkdir.status = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, (identifier + ".payload.mkdir.status").c_str());
      mkdir.createOnNode = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, (identifier + ".payload.mkdir.createOnNode").c_str());
      return mkdir;
    }

    ttp2::Packet::Tdfs::Cd decodeCd(asn1_node& packet, const std::string identifier) {
      ttp2::Packet::Tdfs::Cd cd;
      cd.requestId = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.cd.requestId").c_str());
      cd.dirPath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, (identifier + ".payload.cd.dirPath").c_str());
      cd.currentDirPath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, (identifier + ".payload.cd.currentDirPath").c_str());
      cd.status = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, (identifier + ".payload.cd.status").c_str());
      return cd;
    }

    ttp2::Packet::Tdfs::Rm decodeRm(asn1_node& packet, const std::string identifier) {
      ttp2::Packet::Tdfs::Rm rm;
      rm.requestId = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.rm.requestId").c_str());
      rm.path = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, (identifier + ".payload.rm.path").c_str());
      rm.recursive = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, (identifier + ".payload.rm.recursive").c_str());
      rm.status = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, (identifier + ".payload.rm.status").c_str());
      return rm;
    }

    ttp2::Packet::Tdfs::Error decodeTdfsError(asn1_node& packet, const std::string identifier) {
      ttp2::Packet::Tdfs::Error error;
      error.requestId = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.tdfsError.requestId").c_str());
      error.code = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.tdfsError.code").c_str());
      error.message = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, (identifier + ".payload.tdfsError.message").c_str());
      error.status = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, (identifier + ".payload.tdfsError.status").c_str());
      return error;
    }

    ttp2::Packet::Tdfs::CopyToLocal decodeCopyToLocal(asn1_node& packet, const std::string identifier) {
      ttp2::Packet::Tdfs::CopyToLocal copyToLocal;
      copyToLocal.requestId = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, (identifier + ".payload.copyToLocal.requestId").c_str());
      copyToLocal.fromFilePath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, (identifier + ".payload.copyToLocal.fromFilePath").c_str());
      copyToLocal.toFilePath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, (identifier + ".payload.copyToLocal.toFilePath").c_str());
      std::vector<uint8_t> buffer = ttp2::Asn1Helpers::asn1DecodePayloadBuffer(packet, (identifier + ".payload.copyToLocal.payload").c_str());
      copyToLocal.payload = ttp2::Asn1Helpers::bufferToTable(buffer.data(), buffer.size());
      return copyToLocal;
    }
  }
}
