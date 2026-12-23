#ifndef PACKET_TYPE_H
#define PACKET_TYPE_H

#include "tdfs_packet_types.h"
#include "common_packet_types.h"

namespace ttp2::Packet {

  typedef std::variant<Common::Standard, Common::File, Common::ViewportRequest, Common::Viewport,
                       Common::TqlQuery, Common::Error, Common::Universal, Tdfs::FloatingNode,
                       Tdfs::Ls, Tdfs::LsSolution, Tdfs::CopyFromLocal, Tdfs::Mkdir, Tdfs::Cd,
                       Tdfs::Rm, Tdfs::Error, Tdfs::CopyToLocal> payloadVariants;

  struct TdfsPacket {
    int id = -1;
    int requestId = 0;
    bool status = true;
    payloadVariants payload;
  };

  struct CommonPacket {
    int id = -1;
    payloadVariants payload;
  };

  typedef std::variant<CommonPacket, TdfsPacket> packetVariants;

  struct Packet {
    packetVariants packet;
  };
}

#endif
