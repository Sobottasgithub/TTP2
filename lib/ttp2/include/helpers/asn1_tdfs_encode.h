#ifndef ASN1_TDFS_ENCODE_H
#define ASN1_TDFS_ENCODE_H

#include "../packets/tdfs_packet_types.h"

extern "C" {
#include <libtasn1.h>
extern const asn1_static_node packets_asn1_tab[];
}

namespace ttp2::asn1::encode {
  namespace Tdfs {
    void encodeFloatingNode(asn1_node& packet, ttp2::Packet::Tdfs::FloatingNode floatingNode, const std::string identifier);
    void encodeLs(asn1_node& packet, ttp2::Packet::Tdfs::Ls ls, const std::string identifier);
    void encodeLsSolution(asn1_node& packet, ttp2::Packet::Tdfs::LsSolution lsSolution, const std::string identifier);
    void encodeCopyFromLocal(asn1_node& packet, ttp2::Packet::Tdfs::CopyFromLocal copyFromLocal, const std::string identifier);
    void encodeMkdir(asn1_node& packet, ttp2::Packet::Tdfs::Mkdir mkdir, const std::string identifier);
    void encodeCd(asn1_node& packet, ttp2::Packet::Tdfs::Cd cd, const std::string identifier);
    void encodeRm(asn1_node& packet, ttp2::Packet::Tdfs::Rm rm, const std::string identifier);
    void encodeTdfsError(asn1_node& packet, ttp2::Packet::Tdfs::Error error, const std::string identifier);
    void encodeCopyToLocal(asn1_node& packet, ttp2::Packet::Tdfs::CopyToLocal copyToLocal, const std::string identifier);
  }
}

#endif
