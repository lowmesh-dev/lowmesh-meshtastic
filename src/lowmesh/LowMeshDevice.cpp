#include "LowMeshDevice.h"

#ifdef LOWMESH_POCKET

#include "mesh/NodeDB.h"
#include <Arduino.h>
#include <stdio.h>
#include <string.h>

#if !MESHTASTIC_EXCLUDE_I2C
#include "detect/ScanI2C.h"
#endif

namespace lowmesh
{

static bool pro = false;

const char *deviceName()
{
    switch (device) {
    case Device::PocketScout:
        return "Pocket-Scout";
    case Device::PocketRanger:
        return "Pocket-Ranger";
    case Device::PocketSolar:
        return "Pocket-Solar";
    }
    return "LowMesh";
}

bool isPro()
{
    return pro;
}

const char *modelString()
{
    static char model[32];
    snprintf(model, sizeof(model), "%s%s", deviceName(), pro ? " PRO" : "");
    return model;
}

uint8_t capabilityFlags()
{
    return pro ? (FLAG_PRO | FLAG_GNSS | FLAG_SHT40) : 0;
}

size_t encodeInfo(uint8_t *buf, size_t len)
{
    const char *strings[] = {companyName, deviceName(), LOWMESH_HW_REV, optstr(APP_VERSION), LOWMESH_VERSION};
    size_t need = 6;
    for (const char *s : strings)
        need += strlen(s) + 1;
    if (len < need)
        return 0;
    size_t n = 0;
    buf[n++] = 'L';
    buf[n++] = 'M';
    buf[n++] = infoFormatVersion;
    buf[n++] = static_cast<uint8_t>(device);
    buf[n++] = capabilityFlags();
    buf[n++] = 0;
    for (const char *s : strings) {
        size_t l = strlen(s) + 1;
        memcpy(buf + n, s, l);
        n += l;
    }
    return n;
}

size_t encodeAdvData(uint8_t *buf, size_t len)
{
    if (len < 7)
        return 0;
    buf[0] = LOWMESH_BLE_COMPANY_ID & 0xff;
    buf[1] = (LOWMESH_BLE_COMPANY_ID >> 8) & 0xff;
    buf[2] = 'L';
    buf[3] = 'M';
    buf[4] = infoFormatVersion;
    buf[5] = static_cast<uint8_t>(device);
    buf[6] = capabilityFlags();
    return 7;
}

meshtastic_Config_PositionConfig_GpsMode defaultGpsMode()
{
    return pro ? LOWMESH_PRO_DEFAULT_GPS_MODE : meshtastic_Config_PositionConfig_GpsMode_NOT_PRESENT;
}

#if !MESHTASTIC_EXCLUDE_I2C
void detectHardware(const ScanI2C &scanner)
{
    // The SHT40 sits at 0x44; the scanner reports any SHT at 0x44/0x45 (or SHTC3) as SHTXX
    const ScanI2C::FoundDevice sht = scanner.find(ScanI2C::DeviceType::SHTXX);
    pro = sht.type == ScanI2C::DeviceType::SHTXX && sht.address.address == SHTXX_ADDR;
    LOG_INFO("LowMesh %s %s (SHT40 %s), LowMesh %s on Meshtastic %s", deviceName(), pro ? "PRO" : "standard",
             pro ? "found" : "not found", LOWMESH_VERSION, optstr(APP_VERSION));
}
#endif

void applyHardwareConfig()
{
    if (!pro) {
        // No GNSS fitted: never start the GPS and keep its supply switch off
        if (config.position.gps_mode != meshtastic_Config_PositionConfig_GpsMode_NOT_PRESENT) {
            LOG_INFO("LowMesh standard unit: GPS mode -> NOT_PRESENT");
            config.position.gps_mode = meshtastic_Config_PositionConfig_GpsMode_NOT_PRESENT;
        }
#ifdef PIN_GPS_EN
        pinMode(PIN_GPS_EN, OUTPUT);
        digitalWrite(PIN_GPS_EN, !GPS_EN_ACTIVE);
#endif
    } else if (config.position.gps_mode == meshtastic_Config_PositionConfig_GpsMode_NOT_PRESENT) {
        // e.g. the SHT40 was missed on an earlier boot: give the GNSS back
        LOG_INFO("LowMesh PRO unit: GPS mode NOT_PRESENT -> default");
        config.position.gps_mode = LOWMESH_PRO_DEFAULT_GPS_MODE;
    }
}

} // namespace lowmesh

#endif // LOWMESH_POCKET
