#include "LowMeshModule.h"

#ifdef LOWMESH_POCKET

#include "LowMeshDevice.h"
#include "MeshService.h"

LowMeshModule *lowMeshModule;

LowMeshModule::LowMeshModule() : SinglePortModule("lowmesh", static_cast<meshtastic_PortNum>(LOWMESH_INFO_PORT)) {}

ProcessMessage LowMeshModule::handleReceived(const meshtastic_MeshPacket &mp)
{
    // Requests are answered from allocReply(); nothing else listens on this port
    return ProcessMessage::STOP;
}

meshtastic_MeshPacket *LowMeshModule::allocReply()
{
    const meshtastic_MeshPacket *req = currentRequest;
    if (!req)
        return nullptr;
    const auto &payload = req->decoded.payload;
    if (payload.size > 0 && payload.bytes[0] != lowmesh::infoRequestGet) {
        LOG_DEBUG("LowMesh: unknown request 0x%02x", payload.bytes[0]);
        return nullptr;
    }

    meshtastic_MeshPacket *p = allocDataPacket();
    if (!p)
        return nullptr;
    p->decoded.payload.size = lowmesh::encodeInfo(p->decoded.payload.bytes, sizeof(p->decoded.payload.bytes));
    LOG_INFO("LowMesh: info reply to 0x%08x (%u bytes)", req->from, (unsigned)p->decoded.payload.size);
    return p;
}

#endif // LOWMESH_POCKET
