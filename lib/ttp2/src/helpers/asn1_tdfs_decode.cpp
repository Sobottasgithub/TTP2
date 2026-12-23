#include "../../include/helpers/asn1_tdfs_decode.h"
#include "../../include/helpers/asn1_helpers.h"
#include "../../include/packets/tdfs_packet_types.h"
#include <libtasn1.h>

namespace ttp2::asn1::decode {
  namespace tdfs {
    ttp2::Packet::tdfs::FloatingNode decodeFloatingNode(asn1_node packet) {
      ttp2::Packet::tdfs::FloatingNode floatingNode;
      floatingNode.isFloating = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, "payload.floatingNode.isFloating");
      return floatingNode;
    }

    ttp2::Packet::tdfs::Ls decodeLs(asn1_node packet) {
      ttp2::Packet::tdfs::Ls ls;
      ls.requestId = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, "payload.ls.requestId");
      ls.directory = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.ls.directory");
      return ls;
    }
    
    ttp2::Packet::tdfs::LsSolution decodeLsSolution(asn1_node packet) {
      ttp2::Packet::tdfs::LsSolution lsSolution;
      lsSolution.requestId = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, "payload.lsSolution.requestId");
      lsSolution.content = ttp2::Asn1Helpers::asn1DecodePayloadVector(packet, "payload.lsSolution.directoryItems");
      lsSolution.status = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, "payload.lsSolution.status");
      return lsSolution;
    }

    ttp2::Packet::tdfs::CopyFromLocal decodeCopyFromLocal(asn1_node packet) {
      ttp2::Packet::tdfs::CopyFromLocal copyFromLocal;

      copyFromLocal.requestId = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, "payload.copyFromLocal.requestId");
      copyFromLocal.fromFilePath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.copyFromLocal.fromFilePath");
      copyFromLocal.toFilePath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.copyFromLocal.toFilePath");
      copyFromLocal.start = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, "payload.copyFromLocal.start");
      copyFromLocal.end = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, "payload.copyFromLocal.end");

      std::vector<uint8_t> buffer = ttp2::Asn1Helpers::asn1DecodePayloadBuffer(packet, "payload.copyFromLocal.payload");
      copyFromLocal.payload = ttp2::Asn1Helpers::bufferToTable(buffer.data(), buffer.size());

      return copyFromLocal;
    }

    ttp2::Packet::tdfs::Mkdir decodeMkdir(asn1_node packet) {
      ttp2::Packet::tdfs::Mkdir mkdir;
      mkdir.requestId = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, "payload.mkdir.requestId");
      mkdir.dirPath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.mkdir.dirPath");
      mkdir.currentDirPath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.mkdir.currentDirPath");
      mkdir.status = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, "payload.mkdir.status");
      mkdir.createOnNode = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, "payload.mkdir.createOnNode");
      return mkdir;
    }

    ttp2::Packet::tdfs::Cd decodeCd(asn1_node packet) {
      ttp2::Packet::tdfs::Cd cd;
      cd.requestId = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, "payload.cd.requestId");
      cd.dirPath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.cd.dirPath");
      cd.currentDirPath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.cd.currentDirPath");
      cd.status = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, "payload.cd.status");
      return cd;
    }

    ttp2::Packet::tdfs::Rm decodeRm(asn1_node packet) {
      ttp2::Packet::tdfs::Rm rm;
      rm.requestId = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, "payload.rm.requestId");
      rm.path = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.rm.path");
      rm.recursive = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, "payload.rm.recursive");
      rm.status = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, "payload.rm.status");
      return rm;
    }

    ttp2::Packet::tdfs::Error decodeTdfsError(asn1_node packet) {
      ttp2::Packet::tdfs::Error error;
      error.requestId = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, "payload.tdfsError.requestId");
      error.code = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, "payload.tdfsError.code");
      error.message = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.tdfsError.message");
      error.status = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, "payload.tdfsError.status");
      return error;
    }

    ttp2::Packet::tdfs::CopyToLocal decodeCopyToLocal(asn1_node packet) {
      ttp2::Packet::tdfs::CopyToLocal copyToLocal;
      copyToLocal.requestId = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, "payload.copyToLocal.requestId");
      copyToLocal.fromFilePath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.copyToLocal.fromFilePath");
      copyToLocal.toFilePath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.copyToLocal.toFilePath");
      std::vector<uint8_t> buffer = ttp2::Asn1Helpers::asn1DecodePayloadBuffer(packet, "payload.copyToLocal.payload");
      copyToLocal.payload = ttp2::Asn1Helpers::bufferToTable(buffer.data(), buffer.size());
      return copyToLocal;
    }
  }
}
