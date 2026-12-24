#ifndef ASN1_ENCODE_H
#define ASN1_ENCODE_H

#include <vector>

#include "../packets/packet_types.h"
#include "../packets/common_packet_types.h"

extern "C" {
#include <libtasn1.h>
extern const asn1_static_node packets_asn1_tab[];
}

namespace ttp2::asn1::encode {
  class Encode {
    public:
      static std::vector<unsigned char> encode(ttp2::Packet::packetVariants packet);

    private:
      static void encodePayloadVariants(asn1_node& asn1Packet, const std::string& identifier, ttp2::Packet::payloadVariants& payloadVariants);
      static asn1_node encodeStandard(asn1_node packet, ttp2::Packet::Common::Standard standard, const std::string identifier);
      static asn1_node encodeFile(asn1_node packet, ttp2::Packet::Common::File file, const std::string identifier);
      static asn1_node encodeViewportRequest(asn1_node packet, ttp2::Packet::Common::ViewportRequest viewportRequest, const std::string identifier);
      static asn1_node encodeViewport(asn1_node packet, ttp2::Packet::Common::Viewport viewport, const std::string identifier);
      static asn1_node encodeTqlQuery(asn1_node packet, ttp2::Packet::Common::TqlQuery tqlQuery, const std::string identifier);
      static asn1_node encodeError(asn1_node packet, ttp2::Packet::Common::Error error, const std::string identifier);
      static asn1_node encodeUniversal(asn1_node packet, ttp2::Packet::Common::Universal universal, const std::string identifier);
  };
}

#endif
