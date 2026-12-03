#pragma once

// LowMesh device identity and boot-time hardware detection. Only built for LowMesh envs (LOWMESH_POCKET).
#ifdef LOWMESH_POCKET

#include "configuration.h"
#include "mesh/generated/meshtastic/config.pb.h"
#include <stddef.h>
#include <stdint.h>

#if !MESHTASTIC_EXCLUDE_I2C
class ScanI2C;
#endif

namespace lowmesh
{

enum class Device : uint8_t { PocketScout = 1, PocketRanger = 2, PocketSolar = 3 };

#if defined(LOWMESH_DEVICE_POCKET_SCOUT)
constexpr Device device = Device::PocketScout;
#elif defined(LOWMESH_DEVICE_POCKET_RANGER)
constexpr Device device = Device::PocketRanger;
#elif defined(LOWMESH_DEVICE_POCKET_SOLAR)
constexpr Device device = Device::PocketSolar;
#else
#error "LOWMESH_POCKET needs one of LOWMESH_DEVICE_POCKET_SCOUT / _RANGER / _SOLAR"
#endif

// GPS mode a PRO unit gets on factory reset; standard units are always NOT_PRESENT
#ifndef LOWMESH_PRO_DEFAULT_GPS_MODE
#define LOWMESH_PRO_DEFAULT_GPS_MODE meshtastic_Config_PositionConfig_GpsMode_DISABLED
#endif

// Identity reported over BLE (DIS + advertising), the app protocol (info packet) and USB (board descriptor)
constexpr const char *companyName = "LowMesh";

#ifndef LOWMESH_HW_REV
#define LOWMESH_HW_REV "1.0" // PCB revision
#endif

// LowMesh release number, separate from the Meshtastic version it is built on (APP_VERSION)
#ifndef LOWMESH_VERSION
#define LOWMESH_VERSION "0.0.0"
#endif

// App-protocol port for the LowMesh info request/response (Meshtastic private range 256-511; 256 is voice)
#ifndef LOWMESH_INFO_PORT
#define LOWMESH_INFO_PORT 258
#endif

// Bluetooth SIG company id in the advertising manufacturer data; 0xFFFF = reserved for internal/test use
#ifndef LOWMESH_BLE_COMPANY_ID
#define LOWMESH_BLE_COMPANY_ID 0xFFFF
#endif

constexpr uint8_t infoFormatVersion = 1;
constexpr uint8_t infoRequestGet = 0x01;

enum CapabilityFlags : uint8_t { FLAG_PRO = 1 << 0, FLAG_GNSS = 1 << 1, FLAG_SHT40 = 1 << 2 };

/// "Pocket-Ranger" etc.
const char *deviceName();

/// "Pocket-Ranger PRO" / "Pocket-Ranger" (valid after detectHardware())
const char *modelString();

/// FLAG_* bits for this unit
uint8_t capabilityFlags();

/**
 * Info packet payload, format v1:
 *   [0..1] 'L' 'M'   [2] format version (1)   [3] device type (lowmesh::Device)
 *   [4] capability flags (bit0 PRO, bit1 GNSS, bit2 SHT40)   [5] reserved (0)
 *   [6..]  NUL-terminated strings: company, model, hardware rev, Meshtastic version, LowMesh version
 * Returns bytes written, 0 if buf is too small.
 */
size_t encodeInfo(uint8_t *buf, size_t len);

/**
 * BLE advertising manufacturer data (7 bytes): company id (LE), 'L' 'M', format version, device type, flags.
 * Returns bytes written, 0 if buf is too small.
 */
size_t encodeAdvData(uint8_t *buf, size_t len);

/// PRO = LC76G GNSS + SHT40 fitted, decided at boot by whether the SHT40 answers on I2C
bool isPro();

/// GPS mode for this unit's factory defaults
meshtastic_Config_PositionConfig_GpsMode defaultGpsMode();

#if !MESHTASTIC_EXCLUDE_I2C
/// Call once after the boot I2C scan, before NodeDB is created
void detectHardware(const ScanI2C &scanner);
#endif

/// Call after NodeDB has loaded config, before the GPS is created: keeps gps_mode in line with the hardware
void applyHardwareConfig();

} // namespace lowmesh

#endif // LOWMESH_POCKET
