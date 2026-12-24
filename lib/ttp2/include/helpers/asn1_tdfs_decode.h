#ifndef ASN1_TDFS_DECODE_H
#define ASN1_TDFS_DECODE_H

#include "../packets/tdfs_packet_types.h"

extern "C" {
#include <libtasn1.h>
extern const asn1_static_node packets_asn1_tab[];
}

namespace ttp2::asn1::decode {
  namespace Tdfs {
    ttp2::Packet::Tdfs::FloatingNode decodeFloatingNode(asn1_node& packet, const std::string identifier);
    ttp2::Packet::Tdfs::Ls decodeLs(asn1_node& packet, const std::string identifier);
    ttp2::Packet::Tdfs::LsSolution decodeLsSolution(asn1_node& packet, const std::string identifier);
    ttp2::Packet::Tdfs::CopyFromLocal decodeCopyFromLocal(asn1_node& packet, const std::string identifier);
    ttp2::Packet::Tdfs::Mkdir decodeMkdir(asn1_node& packet, const std::string identifier);
    ttp2::Packet::Tdfs::Cd decodeCd(asn1_node& packet, const std::string identifier);
    ttp2::Packet::Tdfs::Rm decodeRm(asn1_node& packet, const std::string identifier);
    ttp2::Packet::Tdfs::Error decodeTdfsError(asn1_node& packet, const std::string identifier);
    ttp2::Packet::Tdfs::CopyToLocal decodeCopyToLocal(asn1_node& packet, const std::string identifier);
  }
}

#endif
