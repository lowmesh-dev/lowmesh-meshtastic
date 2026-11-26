#pragma once

#ifdef LOWMESH_POCKET

#include "SinglePortModule.h"

/**
 * LowMesh info on port LOWMESH_INFO_PORT (258). The app sends a packet to its own node on this port with
 * want_response set and payload {0x01} (or empty); the reply carries lowmesh::encodeInfo(): company, model,
 * PRO/GNSS/SHT40 flags, hardware and firmware revision. Works the same over BLE, USB serial and TCP.
 */
class LowMeshModule : public SinglePortModule
{
  public:
    LowMeshModule();

  protected:
    ProcessMessage handleReceived(const meshtastic_MeshPacket &mp) override;
    meshtastic_MeshPacket *allocReply() override;
};

extern LowMeshModule *lowMeshModule;

#endif // LOWMESH_POCKET
