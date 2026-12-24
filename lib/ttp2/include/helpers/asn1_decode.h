#ifndef ASN1_DECODE_H
#define ASN1_DECODE_H

#include <vector>

#include "../packets/packet_types.h"
#include "../packets/common_packet_types.h"

extern "C" {
#include <libtasn1.h>
extern const asn1_static_node packets_asn1_tab[];
}

namespace ttp2::asn1::decode {
  class Decode {
    public:
      static ttp2::Packet::Packet decode(std::vector<char> derBuffer);

    private:
      static ttp2::Packet::payloadVariants decodePayloadVariants(asn1_node& packet, const std::string& identifier);
      static ttp2::Packet::Common::Standard decodeStandard(asn1_node& packet, const std::string identifier);
      static ttp2::Packet::Common::File decodeFile(asn1_node& packet, const std::string identifier);
      static ttp2::Packet::Common::ViewportRequest decodeViewportRequest(asn1_node& packet, const std::string identifier);
      static ttp2::Packet::Common::Viewport decodeViewport(asn1_node& packet, const std::string identifier);
      static ttp2::Packet::Common::TqlQuery decodeTqlQuery(asn1_node& packet, const std::string identifier);
      static ttp2::Packet::Common::Error decodeError(asn1_node& packet, const std::string identifier);
      static ttp2::Packet::Common::Universal decodeUniversal(asn1_node& packet, const std::string identifier);
  };
}

#endif
