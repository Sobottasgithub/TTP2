#include "../../include/ttp2/helpers/asn1_tdfs_encode.h"
#include "../../include/ttp2/helpers/asn1_helpers.h"
#include <libtasn1.h>

namespace ttp2::asn1::encode {
  namespace tdfs {
    asn1_node encodeFloatingNode(asn1_node packet, ttp2::Packet::tdfs::FloatingNode floatingNode) {
      // Write structure
      int status = asn1_write_value(packet, "payload", "floatingNode", 0);

      if (status != ASN1_SUCCESS) {
        throw std::invalid_argument("ASN1 set payload as FloatingNode failed!");
      }

      // Write contents
      ttp2::Asn1Helpers::asn1EncodePayload(floatingNode.isFloating, packet, "payload.floatingNode.isFloating");
      return packet;
    }

    asn1_node encodeLs(asn1_node packet, ttp2::Packet::tdfs::Ls ls) {
      // Write structure
      int status = asn1_write_value(packet, "payload", "ls", 0);

      if (status != ASN1_SUCCESS) {
        throw std::invalid_argument("ASN1 set payload as ls failed!");
      }

      // Write contents
      ttp2::Asn1Helpers::asn1EncodePayload(ls.directory, packet, "payload.ls.directory");
      return packet;
    }
    
    asn1_node encodeLsSolution(asn1_node packet, ttp2::Packet::tdfs::LsSolution lsSolution) {
      // Write structure
      int status = asn1_write_value(packet, "payload", "lsSolution", 0);

      if (status != ASN1_SUCCESS) {
        throw std::invalid_argument("ASN1 set payload as lsSolution failed!");
      }

      // Write contents
      ttp2::Asn1Helpers::asn1EncodePayload(lsSolution.content, packet, "payload.lsSolution.directoryItems");
      ttp2::Asn1Helpers::asn1EncodePayload(lsSolution.status, packet, "payload.lsSolution.status");
      return packet;
    }

    asn1_node encodeCopyFromLocal(asn1_node packet, ttp2::Packet::tdfs::CopyFromLocal copyFromLocal) {
      // Write structure
      int status = asn1_write_value(packet, "payload", "copyFromLocal", 0);

      if (status != ASN1_SUCCESS) {
        throw std::invalid_argument("ASN1 set payload as tdfs CopyFromLocal failed!");
      }

      // Write contents
      packet = ttp2::Asn1Helpers::asn1EncodePayload(copyFromLocal.fromFilePath, packet, "payload.copyFromLocal.fromFilePath");
      packet = ttp2::Asn1Helpers::asn1EncodePayload(copyFromLocal.toFilePath, packet, "payload.copyFromLocal.toFilePath");

      int start = copyFromLocal.start;
      packet = ttp2::Asn1Helpers::asn1EncodePayload(start, packet, "payload.copyFromLocal.start");

      int end = copyFromLocal.end;
      packet = ttp2::Asn1Helpers::asn1EncodePayload(end, packet, "payload.copyFromLocal.end");

      std::shared_ptr<arrow::Table> table = copyFromLocal.payload;
      std::shared_ptr<arrow::Buffer> buffer = ttp2::Asn1Helpers::tableToBuffer(table);
      if (buffer->size() > 0) {
        packet = ttp2::Asn1Helpers::asn1EncodePayload(buffer->data(), buffer->size(), packet, "payload.copyFromLocal.payload");
      }

      return packet;
    }

    asn1_node encodeMkdir(asn1_node packet, ttp2::Packet::tdfs::Mkdir mkdir) {
      int status = asn1_write_value(packet, "payload", "mkdir", 0);

      if (status != ASN1_SUCCESS) {
        throw std::invalid_argument("ASN1 set payload as mkdir failed!");
      }

      // Write contents
      ttp2::Asn1Helpers::asn1EncodePayload(mkdir.dirPath, packet, "payload.mkdir.dirPath");
      ttp2::Asn1Helpers::asn1EncodePayload(mkdir.currentDirPath, packet, "payload.mkdir.currentDirPath");
      ttp2::Asn1Helpers::asn1EncodePayload(mkdir.status, packet, "payload.mkdir.status");
      ttp2::Asn1Helpers::asn1EncodePayload(mkdir.createOnNode, packet, "payload.mkdir.createOnNode");
      return packet;
    }

    asn1_node encodeCd(asn1_node packet, ttp2::Packet::tdfs::Cd cd) {
      int status = asn1_write_value(packet, "payload", "cd", 0);

      if (status != ASN1_SUCCESS) {
        throw std::invalid_argument("ASN1 set payload as cd failed!");
      }

      // Write contents
      ttp2::Asn1Helpers::asn1EncodePayload(cd.dirPath, packet, "payload.cd.dirPath");
      ttp2::Asn1Helpers::asn1EncodePayload(cd.currentDirPath, packet, "payload.cd.currentDirPath");
      ttp2::Asn1Helpers::asn1EncodePayload(cd.status, packet, "payload.cd.status");
      return packet;
    }

    asn1_node encodeRm(asn1_node packet, ttp2::Packet::tdfs::Rm rm) {
      int status = asn1_write_value(packet, "payload", "rm", 0);

      if (status != ASN1_SUCCESS) {
        throw std::invalid_argument("ASN1 set payload as rm failed!");
      }

      ttp2::Asn1Helpers::asn1EncodePayload(rm.path, packet, "payload.rm.path");
      ttp2::Asn1Helpers::asn1EncodePayload(rm.recursive, packet, "payload.rm.recursive");
      ttp2::Asn1Helpers::asn1EncodePayload(rm.status, packet, "payload.rm.status");
      ttp2::Asn1Helpers::asn1EncodePayload(rm.removeOnNode, packet, "payload.rm.removeOnNode");
      return packet;
    }

    asn1_node encodeTdfsError(asn1_node packet, ttp2::Packet::tdfs::Error error) {
      int status = asn1_write_value(packet, "payload", "tdfsError", 0);

      if (status != ASN1_SUCCESS) {
        throw std::invalid_argument("ASN1 set payload as tdfs error failed!");
      }

      ttp2::Asn1Helpers::asn1EncodePayload(error.message, packet, "payload.tdfsError.message");
      ttp2::Asn1Helpers::asn1EncodePayload(error.code, packet, "payload.tdfsError.code");
      ttp2::Asn1Helpers::asn1EncodePayload(error.status, packet, "payload.tdfsError.status");
      return packet;
    }

    asn1_node encodeCopyToLocal(asn1_node packet, ttp2::Packet::tdfs::CopyToLocal copyToLocal) {
      int status = asn1_write_value(packet, "payload", "copyToLocal", 0);

      if (status != ASN1_SUCCESS) {
        throw std::invalid_argument("ASN1 set payload as copyToLocal failed!");
      }

      packet = ttp2::Asn1Helpers::asn1EncodePayload(copyToLocal.fromFilePath, packet, "payload.copyToLocal.fromFilePath");
      packet = ttp2::Asn1Helpers::asn1EncodePayload(copyToLocal.toFilePath, packet, "payload.copyToLocal.toFilePath");
      std::shared_ptr<arrow::Table> table = copyToLocal.payload;
      std::shared_ptr<arrow::Buffer> buffer = ttp2::Asn1Helpers::tableToBuffer(table);
      if (buffer->size() > 0) {
        packet = ttp2::Asn1Helpers::asn1EncodePayload(buffer->data(), buffer->size(), packet, "payload.copyToLocal.payload");
      }
      return packet;
    }

    asn1_node encodeSnippet(asn1_node packet, ttp2::Packet::tdfs::Snippet snippet) {
      int status = asn1_write_value(packet, "payload", "snippet", 0);

      if (status != ASN1_SUCCESS) {
        throw std::invalid_argument("ASN1 set payload as snippet failed!");
      }

      packet = ttp2::Asn1Helpers::asn1EncodePayload(snippet.filePath, packet, "payload.snippet.filePath");
      packet = ttp2::Asn1Helpers::asn1EncodePayload(snippet.snippetIds, packet, "payload.snippet.snippetIds");
      packet = ttp2::Asn1Helpers::asn1EncodePayload(snippet.status, packet, "payload.snippet.status");
      return packet;
    }

    asn1_node encodeReplication(asn1_node packet, ttp2::Packet::tdfs::Replication replication) {
      int status = asn1_write_value(packet, "payload", "replication", 0);

      if (status != ASN1_SUCCESS) {
        throw std::invalid_argument("ASN1 set payload as replication failed!");
      }

      packet = ttp2::Asn1Helpers::asn1EncodePayload(replication.filePath, packet, "payload.replication.filePath");
      packet = ttp2::Asn1Helpers::asn1EncodePayload(replication.snippetId, packet, "payload.replication.snippetId");
      packet = ttp2::Asn1Helpers::asn1EncodePayload(replication.replicationId, packet, "payload.replication.replicationId");
      std::shared_ptr<arrow::Table> table = replication.payload;
      std::shared_ptr<arrow::Buffer> buffer = ttp2::Asn1Helpers::tableToBuffer(table);
      if (buffer->size() > 0) {
        packet = ttp2::Asn1Helpers::asn1EncodePayload(buffer->data(), buffer->size(), packet, "payload.replication.payload");
      }
      packet = ttp2::Asn1Helpers::asn1EncodePayload(replication.ip, packet, "payload.replication.ip");
      packet = ttp2::Asn1Helpers::asn1EncodePayload(replication.port, packet, "payload.replication.port");
      packet = ttp2::Asn1Helpers::asn1EncodePayload(replication.status, packet, "payload.replication.status");
      return packet;
    }
  }
}
