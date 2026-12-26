#pragma once

// Default names "LowMesh AB3C" / "AB3C" from the MAC address, not the node number: since 2.8 that one comes from the
// public key, so upstream's default names change on a factory reset. No Arduino dependencies.

#include <initializer_list>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

namespace lowmesh
{

/// Last 2 MAC bytes, uppercase hex. out must hold 5 bytes.
inline void macSuffix(char *out, const uint8_t *mac)
{
    snprintf(out, 5, "%02X%02X", mac[4], mac[5]);
}

/// Puts the MAC suffix back into default names an older reset made from the node number (current, or previous if the
/// long name has the same digits). Names the user chose are left alone. Returns true if anything changed.
inline bool repairDefaultNames(char *longName, size_t longSize, char *shortName, size_t shortSize, const uint8_t *mac,
                               uint32_t nodeNum)
{
    if (strlen(shortName) != 4 || strspn(shortName, "0123456789abcdefABCDEF") != 4 || shortSize < 5)
        return false;

    char suffix[5], fromNodeNum[5];
    macSuffix(suffix, mac);
    snprintf(fromNodeNum, sizeof(fromNodeNum), "%04X", (unsigned)(nodeNum & 0xffff));
    if (strcasecmp(shortName, suffix) == 0)
        return false; // already the default

    // "LowMesh AB3C", or "Meshtastic ab3c" on units first set up by older or stock firmware (prefix is kept)
    char *digits = nullptr;
    for (const char *prefix : {"LowMesh ", "Meshtastic "}) {
        const size_t n = strlen(prefix);
        if (strncmp(longName, prefix, n) == 0 && strcasecmp(longName + n, shortName) == 0 && n + 5 <= longSize)
            digits = longName + n;
    }

    if (!digits && strcasecmp(shortName, fromNodeNum) != 0)
        return false;
    if (digits)
        memcpy(digits, suffix, sizeof(suffix));
    memcpy(shortName, suffix, sizeof(suffix));
    return true;
}

} // namespace lowmesh
