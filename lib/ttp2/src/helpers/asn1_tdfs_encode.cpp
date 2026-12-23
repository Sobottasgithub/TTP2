#include "../../include/helpers/asn1_tdfs_encode.h"
#include "../../include/helpers/asn1_helpers.h"
#include <libtasn1.h>

namespace ttp2::asn1::encode {
  namespace Tdfs {
    asn1_node encodeFloatingNode(asn1_node packet, ttp2::Packet::Tdfs::FloatingNode floatingNode, const std::string identifier) {
      const std::string payloadIdentifier = identifier + ".payload";
      int status = asn1_write_value(packet, payloadIdentifier.c_str(), "floatingNode", 0);
      if (status != ASN1_SUCCESS) {
        throw std::invalid_argument("ASN1 set payload as FloatingNode failed!");
      }

      // Write contents
      ttp2::Asn1Helpers::asn1EncodePayload(floatingNode.isFloating, packet, (payloadIdentifier + ".floatingNode.isFloating").c_str());
      return packet;
    }

    asn1_node encodeLs(asn1_node packet, ttp2::Packet::Tdfs::Ls ls, const std::string identifier) {
      const std::string payloadIdentifier = identifier + ".payload";
      int status = asn1_write_value(packet, payloadIdentifier.c_str(), "ls", 0);
      if (status != ASN1_SUCCESS) {
        throw std::invalid_argument("ASN1 set payload as ls failed!");
      }

      // Write contents
      ttp2::Asn1Helpers::asn1EncodePayload(ls.requestId, packet, (payloadIdentifier + ".ls.requestId").c_str());
      ttp2::Asn1Helpers::asn1EncodePayload(ls.directory, packet, (payloadIdentifier + ".ls.directory").c_str());
      return packet;
    }
    
    asn1_node encodeLsSolution(asn1_node packet, ttp2::Packet::Tdfs::LsSolution lsSolution, const std::string identifier) {
      const std::string payloadIdentifier = identifier + ".payload";
      int status = asn1_write_value(packet, payloadIdentifier.c_str(), "lsSolution", 0);
      if (status != ASN1_SUCCESS) {
        throw std::invalid_argument("ASN1 set payload as lsSolution failed!");
      }

      // Write contents
      ttp2::Asn1Helpers::asn1EncodePayload(lsSolution.requestId, packet, (payloadIdentifier + ".lsSolution.requestId").c_str());
      ttp2::Asn1Helpers::asn1EncodePayload(lsSolution.content, packet, (payloadIdentifier + ".lsSolution.directoryItems").c_str());
      ttp2::Asn1Helpers::asn1EncodePayload(lsSolution.status, packet, (payloadIdentifier + ".lsSolution.status").c_str());
      return packet;
    }

    asn1_node encodeCopyFromLocal(asn1_node packet, ttp2::Packet::Tdfs::CopyFromLocal copyFromLocal, const std::string identifier) {
      const std::string payloadIdentifier = identifier + ".payload";
      int status = asn1_write_value(packet, payloadIdentifier.c_str(), "copyFromLocal", 0);
      if (status != ASN1_SUCCESS) {
        throw std::invalid_argument("ASN1 set payload as tdfs CopyFromLocal failed!");
      }

      // Write contents
      ttp2::Asn1Helpers::asn1EncodePayload(copyFromLocal.requestId, packet, (payloadIdentifier + ".copyFromLocal.requestId").c_str());
      packet = ttp2::Asn1Helpers::asn1EncodePayload(copyFromLocal.fromFilePath, packet, (payloadIdentifier + ".copyFromLocal.fromFilePath").c_str());
      packet = ttp2::Asn1Helpers::asn1EncodePayload(copyFromLocal.toFilePath, packet, (payloadIdentifier + ".copyFromLocal.toFilePath").c_str());

      int start = copyFromLocal.start;
      packet = ttp2::Asn1Helpers::asn1EncodePayload(start, packet, (payloadIdentifier + ".copyFromLocal.start").c_str());

      int end = copyFromLocal.end;
      packet = ttp2::Asn1Helpers::asn1EncodePayload(end, packet, (payloadIdentifier + ".copyFromLocal.end").c_str());

      std::shared_ptr<arrow::Table> table = copyFromLocal.payload;
      std::shared_ptr<arrow::Buffer> buffer = ttp2::Asn1Helpers::tableToBuffer(table);
      if (buffer->size() > 0) {
        packet = ttp2::Asn1Helpers::asn1EncodePayload(buffer->data(), buffer->size(), packet, (payloadIdentifier + ".copyFromLocal.payload").c_str());
      }

      return packet;
    }

    asn1_node encodeMkdir(asn1_node packet, ttp2::Packet::Tdfs::Mkdir mkdir, const std::string identifier) {
      const std::string payloadIdentifier = identifier + ".payload";
      int status = asn1_write_value(packet, payloadIdentifier.c_str(), "mkdir", 0);
      if (status != ASN1_SUCCESS) {
        throw std::invalid_argument("ASN1 set payload as mkdir failed!");
      }

      // Write contents
      ttp2::Asn1Helpers::asn1EncodePayload(mkdir.requestId, packet, (payloadIdentifier + ".mkdir.requestId").c_str());
      ttp2::Asn1Helpers::asn1EncodePayload(mkdir.dirPath, packet, (payloadIdentifier + ".mkdir.dirPath").c_str());
      ttp2::Asn1Helpers::asn1EncodePayload(mkdir.currentDirPath, packet, (payloadIdentifier + ".mkdir.currentDirPath").c_str());
      ttp2::Asn1Helpers::asn1EncodePayload(mkdir.status, packet, (payloadIdentifier + ".mkdir.status").c_str());
      ttp2::Asn1Helpers::asn1EncodePayload(mkdir.createOnNode, packet, (payloadIdentifier + ".mkdir.createOnNode").c_str());
      return packet;
    }

    asn1_node encodeCd(asn1_node packet, ttp2::Packet::Tdfs::Cd cd, const std::string identifier) {
      const std::string payloadIdentifier = identifier + ".payload";
      int status = asn1_write_value(packet, payloadIdentifier.c_str(), "cd", 0);
      if (status != ASN1_SUCCESS) {
        throw std::invalid_argument("ASN1 set payload as cd failed!");
      }

      // Write contents
      ttp2::Asn1Helpers::asn1EncodePayload(cd.requestId, packet, (payloadIdentifier + ".cd.requestId").c_str());
      ttp2::Asn1Helpers::asn1EncodePayload(cd.dirPath, packet, (payloadIdentifier + ".cd.dirPath").c_str());
      ttp2::Asn1Helpers::asn1EncodePayload(cd.currentDirPath, packet, (payloadIdentifier + ".cd.currentDirPath").c_str());
      ttp2::Asn1Helpers::asn1EncodePayload(cd.status, packet, (payloadIdentifier + ".cd.status").c_str());
      return packet;
    }

    asn1_node encodeRm(asn1_node packet, ttp2::Packet::Tdfs::Rm rm, const std::string identifier) {
      const std::string payloadIdentifier = identifier + ".payload";
      int status = asn1_write_value(packet, payloadIdentifier.c_str(), "rm", 0);
      if (status != ASN1_SUCCESS) {
        throw std::invalid_argument("ASN1 set payload as rm failed!");
      }

      ttp2::Asn1Helpers::asn1EncodePayload(rm.requestId, packet, (payloadIdentifier + ".rm.requestId").c_str());
      ttp2::Asn1Helpers::asn1EncodePayload(rm.path, packet, (payloadIdentifier + ".rm.path").c_str());
      ttp2::Asn1Helpers::asn1EncodePayload(rm.recursive, packet, (payloadIdentifier + ".rm.recursive").c_str());
      ttp2::Asn1Helpers::asn1EncodePayload(rm.status, packet, (payloadIdentifier + ".rm.status").c_str());
      return packet;
    }

    asn1_node encodeTdfsError(asn1_node packet, ttp2::Packet::Tdfs::Error error, const std::string identifier) {
      const std::string payloadIdentifier = identifier + ".payload";
      int status = asn1_write_value(packet, payloadIdentifier.c_str(), "tdfsError", 0);
      if (status != ASN1_SUCCESS) {
        throw std::invalid_argument("ASN1 set payload as tdfs error failed!");
      }

      ttp2::Asn1Helpers::asn1EncodePayload(error.requestId, packet, (payloadIdentifier + ".tdfsError.requestId").c_str());
      ttp2::Asn1Helpers::asn1EncodePayload(error.message, packet, (payloadIdentifier + ".tdfsError.message").c_str());
      ttp2::Asn1Helpers::asn1EncodePayload(error.code, packet, (payloadIdentifier + ".tdfsError.code").c_str());
      ttp2::Asn1Helpers::asn1EncodePayload(error.status, packet, (payloadIdentifier + ".tdfsError.status").c_str());
      return packet;
    }

    asn1_node encodeCopyToLocal(asn1_node packet, ttp2::Packet::Tdfs::CopyToLocal copyToLocal, const std::string identifier) {
      const std::string payloadIdentifier = identifier + ".payload";
      int status = asn1_write_value(packet, payloadIdentifier.c_str(), "copyToLocal", 0);
      if (status != ASN1_SUCCESS) {
        throw std::invalid_argument("ASN1 set payload as copyToLocal failed!");
      }

      ttp2::Asn1Helpers::asn1EncodePayload(copyToLocal.requestId, packet, (payloadIdentifier + ".copyToLocal.requestId").c_str());
      packet = ttp2::Asn1Helpers::asn1EncodePayload(copyToLocal.fromFilePath, packet, (payloadIdentifier + ".copyToLocal.fromFilePath").c_str());
      packet = ttp2::Asn1Helpers::asn1EncodePayload(copyToLocal.toFilePath, packet, (payloadIdentifier + ".copyToLocal.toFilePath").c_str());
      std::shared_ptr<arrow::Table> table = copyToLocal.payload;
      std::shared_ptr<arrow::Buffer> buffer = ttp2::Asn1Helpers::tableToBuffer(table);
      if (buffer->size() > 0) {
        packet = ttp2::Asn1Helpers::asn1EncodePayload(buffer->data(), buffer->size(), packet, (payloadIdentifier + ".copyToLocal.payload").c_str());
      }
      return packet;
    }
  }
}
