#include "../../include/ttp2/helpers/asn1_tdfs_decode.h"
#include "../../include/ttp2/helpers/asn1_helpers.h"
#include "../../include/ttp2/tdfs_packet_types.h"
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
      ls.directory = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.ls.directory");
      return ls;
    }
    
    ttp2::Packet::tdfs::LsSolution decodeLsSolution(asn1_node packet) {
      ttp2::Packet::tdfs::LsSolution lsSolution;
      lsSolution.content = ttp2::Asn1Helpers::asn1DecodePayloadStringVector(packet, "payload.lsSolution.directoryItems");
      lsSolution.status = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, "payload.lsSolution.status");
      return lsSolution;
    }

    ttp2::Packet::tdfs::CopyFromLocal decodeCopyFromLocal(asn1_node packet) {
      ttp2::Packet::tdfs::CopyFromLocal copyFromLocal;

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
      mkdir.dirPath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.mkdir.dirPath");
      mkdir.currentDirPath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.mkdir.currentDirPath");
      mkdir.status = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, "payload.mkdir.status");
      mkdir.createOnNode = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, "payload.mkdir.createOnNode");
      return mkdir;
    }

    ttp2::Packet::tdfs::Cd decodeCd(asn1_node packet) {
      ttp2::Packet::tdfs::Cd cd;
      cd.dirPath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.cd.dirPath");
      cd.currentDirPath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.cd.currentDirPath");
      cd.status = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, "payload.cd.status");
      return cd;
    }

    ttp2::Packet::tdfs::Rm decodeRm(asn1_node packet) {
      ttp2::Packet::tdfs::Rm rm;
      rm.path = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.rm.path");
      rm.recursive = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, "payload.rm.recursive");
      rm.status = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, "payload.rm.status");
      rm.removeOnNode = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, "payload.rm.removeOnNode");
      return rm;
    }

    ttp2::Packet::tdfs::Error decodeTdfsError(asn1_node packet) {
      ttp2::Packet::tdfs::Error error;
      error.code = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, "payload.tdfsError.code");
      error.message = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.tdfsError.message");
      error.status = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, "payload.tdfsError.status");
      return error;
    }

    ttp2::Packet::tdfs::CopyToLocal decodeCopyToLocal(asn1_node packet) {
      ttp2::Packet::tdfs::CopyToLocal copyToLocal;
      copyToLocal.fromFilePath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.copyToLocal.fromFilePath");
      copyToLocal.toFilePath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.copyToLocal.toFilePath");
      std::vector<uint8_t> buffer = ttp2::Asn1Helpers::asn1DecodePayloadBuffer(packet, "payload.copyToLocal.payload");
      copyToLocal.payload = ttp2::Asn1Helpers::bufferToTable(buffer.data(), buffer.size());
      return copyToLocal;
    }

    ttp2::Packet::tdfs::Snippet decodeSnippet(asn1_node packet) {
      ttp2::Packet::tdfs::Snippet snippet;
      snippet.filePath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.snippet.filePath");
      snippet.snippetIds = ttp2::Asn1Helpers::asn1DecodePayloadIntVector(packet, "payload.snippet.snippetIds");
      snippet.status = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, "payload.snippet.status");
      return snippet;
    }

    ttp2::Packet::tdfs::Replication decodeReplication(asn1_node packet) {
      ttp2::Packet::tdfs::Replication replication;
      replication.filePath = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.replication.filePath");
      replication.snippetId = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, "payload.replication.snippetId");
      replication.replicationId = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, "payload.replication.replicationId");
      std::vector<uint8_t> buffer = ttp2::Asn1Helpers::asn1DecodePayloadBuffer(packet, "payload.replication.payload");
      replication.payload = ttp2::Asn1Helpers::bufferToTable(buffer.data(), buffer.size());
      replication.ip = ttp2::Asn1Helpers::asn1DecodePayloadString(packet, "payload.replication.ip");
      replication.port = ttp2::Asn1Helpers::asn1DecodePayloadInt(packet, "payload.replication.port");
      replication.status = ttp2::Asn1Helpers::asn1DecodePayloadBool(packet, "payload.replication.status");
      return replication;
    }
  }
}
