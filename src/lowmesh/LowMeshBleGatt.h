#pragma once

// Tells bonded phones to rediscover services after a firmware update. Android keeps the GATT table of a bonded
// device and only reloads it on a Service Changed indication; without one the app looks up the Meshtastic
// characteristics in the old firmware's table, fails and disconnects.
#include "configuration.h" // ARCH_NRF52

#if defined(LOWMESH_BLE_SERVICE_CHANGED) && defined(ARCH_NRF52)

#include <stdint.h>

namespace lowmesh
{

/// Call once from NRF52Bluetooth::setup(): forgets which phones were told when the firmware version changed
void bleGattInit();

/// Call when a link is secured: sends Service Changed once per bonded phone per firmware version
void bleGattOnSecured(uint16_t connHandle);

} // namespace lowmesh

#endif
