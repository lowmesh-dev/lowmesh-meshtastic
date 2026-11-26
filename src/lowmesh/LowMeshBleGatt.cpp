#include "LowMeshBleGatt.h"

#if defined(LOWMESH_BLE_SERVICE_CHANGED) && defined(ARCH_NRF52)

#include "FSCommon.h"
#include "SPILock.h"
#include "SafeFile.h"
#include "configuration.h"
#include <bluefruit.h>
#include <string.h>
#include <utility/bonding.h>

namespace lowmesh
{
namespace
{

constexpr const char *stateFile = "/prefs/lowmesh_gatt.bin";
constexpr uint32_t stateMagic = 0x31474D4C; // "LMG1"
constexpr size_t maxPeers = 8;
constexpr size_t peerIdLen = 7; // address type + identity address

// Firmware version the bonded phones listed here have been told about
struct State {
    uint32_t magic;
    char version[24];
    uint8_t count;
    uint8_t peers[maxPeers][peerIdLen];
};

State state;

void save()
{
    SafeFile f(stateFile, true); // takes spiLock itself
    f.write(reinterpret_cast<const uint8_t *>(&state), sizeof(state));
    if (!f.close())
        LOG_WARN("BLE: can't save %s", stateFile);
}

int findPeer(const uint8_t id[peerIdLen])
{
    for (size_t i = 0; i < state.count; i++)
        if (memcmp(state.peers[i], id, peerIdLen) == 0)
            return i;
    return -1;
}

void addPeer(const uint8_t id[peerIdLen])
{
    if (state.count == maxPeers) { // drop the oldest
        memmove(state.peers[0], state.peers[1], (maxPeers - 1) * peerIdLen);
        state.count--;
    }
    memcpy(state.peers[state.count++], id, peerIdLen);
}

// Handle range of the services this firmware added (everything after the SoftDevice's GAP/GATT services)
bool userHandleRange(uint16_t &start, uint16_t &end)
{
    if (sd_ble_gatts_initial_user_handle_get(&start) != NRF_SUCCESS)
        return false;
    ble_uuid_t uuid;
    end = start;
    while (end < 0xFFFF && sd_ble_gatts_attr_get(end + 1, &uuid, nullptr) == NRF_SUCCESS)
        end++;
    return sd_ble_gatts_attr_get(start, &uuid, nullptr) == NRF_SUCCESS;
}

} // namespace

void bleGattInit()
{
    char version[sizeof(state.version)] = {};
    strncpy(version, optstr(APP_VERSION), sizeof(version) - 1);

    bool loaded = false;
    {
        concurrency::LockGuard g(spiLock);
        auto f = FSCom.open(stateFile, FILE_O_READ);
        if (f) {
            loaded = f.read(reinterpret_cast<uint8_t *>(&state), sizeof(state)) == (int)sizeof(state);
            f.close();
        }
    }
    if (loaded && state.magic == stateMagic && state.count <= maxPeers &&
        memcmp(state.version, version, sizeof(version)) == 0)
        return;

    LOG_INFO("BLE: new firmware %s, bonded phones get Service Changed on next connect", version);
    memset(&state, 0, sizeof(state));
    state.magic = stateMagic;
    memcpy(state.version, version, sizeof(version));
    save();
}

void bleGattOnSecured(uint16_t connHandle)
{
    BLEConnection *conn = Bluefruit.Connection(connHandle);
    bond_keys_t keys;
    if (!conn || !conn->loadBondKey(&keys))
        return; // not bonded: the phone keeps no GATT cache for this device

    uint8_t id[peerIdLen];
    id[0] = keys.peer_id.id_addr_info.addr_type;
    memcpy(id + 1, keys.peer_id.id_addr_info.addr, 6);
    if (findPeer(id) >= 0)
        return;

    uint16_t start, end;
    if (!userHandleRange(start, end)) {
        LOG_WARN("BLE: no GATT handle range for Service Changed");
        return;
    }
    const uint32_t err = sd_ble_gatts_service_changed(connHandle, start, end);
    if (err == NRF_SUCCESS) {
        LOG_INFO("BLE: sent Service Changed (handles 0x%04x-0x%04x)", start, end);
        addPeer(id);
        save();
    } else if (err == NRF_ERROR_INVALID_STATE || err == BLE_ERROR_GATTS_SYS_ATTR_MISSING) {
        LOG_WARN("BLE: phone has Service Changed indications off; if the app can't connect, forget this device in "
                 "the phone's Bluetooth settings");
    } else {
        LOG_WARN("BLE: Service Changed failed: 0x%08lx", (unsigned long)err);
    }
}

} // namespace lowmesh

#endif
