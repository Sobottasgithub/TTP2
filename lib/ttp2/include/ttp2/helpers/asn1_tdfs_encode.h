#ifndef ASN1_TDFS_ENCODE_H
#define ASN1_TDFS_ENCODE_H

#include "../tdfs_packet_types.h"

extern "C" {
#include <libtasn1.h>
extern const asn1_static_node packets_asn1_tab[];
}

namespace ttp2::asn1::encode {
  namespace tdfs {
    asn1_node encodeFloatingNode(asn1_node packet, ttp2::Packet::tdfs::FloatingNode floatingNode);
    asn1_node encodeLs(asn1_node packet, ttp2::Packet::tdfs::Ls ls);
    asn1_node encodeLsSolution(asn1_node packet, ttp2::Packet::tdfs::LsSolution lsSolution);
    asn1_node encodeCopyFromLocal(asn1_node packet, ttp2::Packet::tdfs::CopyFromLocal copyFromLocal);
    asn1_node encodeMkdir(asn1_node packet, ttp2::Packet::tdfs::Mkdir mkdir);
    asn1_node encodeCd(asn1_node packet, ttp2::Packet::tdfs::Cd cd);
    asn1_node encodeRm(asn1_node packet, ttp2::Packet::tdfs::Rm rm);
    asn1_node encodeTdfsError(asn1_node packet, ttp2::Packet::tdfs::Error error);
    asn1_node encodeCopyToLocal(asn1_node packet, ttp2::Packet::tdfs::CopyToLocal copyToLocal);
    asn1_node encodeSnippet(asn1_node packet, ttp2::Packet::tdfs::Snippet snippet);
    asn1_node encodeReplication(asn1_node packet, ttp2::Packet::tdfs::Replication replication);
  }
}

#endif
