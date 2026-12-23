#ifndef ASN1_TDFS_ENCODE_H
#define ASN1_TDFS_ENCODE_H

#include "../packets/tdfs_packet_types.h"

extern "C" {
#include <libtasn1.h>
extern const asn1_static_node packets_asn1_tab[];
}

namespace ttp2::asn1::encode {
  namespace Tdfs {
    asn1_node encodeFloatingNode(asn1_node packet, ttp2::Packet::Tdfs::FloatingNode floatingNode, const std::string identifier);
    asn1_node encodeLs(asn1_node packet, ttp2::Packet::Tdfs::Ls ls, const std::string identifier);
    asn1_node encodeLsSolution(asn1_node packet, ttp2::Packet::Tdfs::LsSolution lsSolution, const std::string identifier);
    asn1_node encodeCopyFromLocal(asn1_node packet, ttp2::Packet::Tdfs::CopyFromLocal copyFromLocal, const std::string identifier);
    asn1_node encodeMkdir(asn1_node packet, ttp2::Packet::Tdfs::Mkdir mkdir, const std::string identifier);
    asn1_node encodeCd(asn1_node packet, ttp2::Packet::Tdfs::Cd cd, const std::string identifier);
    asn1_node encodeRm(asn1_node packet, ttp2::Packet::Tdfs::Rm rm, const std::string identifier);
    asn1_node encodeTdfsError(asn1_node packet, ttp2::Packet::Tdfs::Error error, const std::string identifier);
    asn1_node encodeCopyToLocal(asn1_node packet, ttp2::Packet::Tdfs::CopyToLocal copyToLocal, const std::string identifier);
  }
}

#endif
