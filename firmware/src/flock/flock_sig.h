#pragma once
// =============================================================================
// FLOK Detector - Flock Safety / Raven signature database
//
// Passive counter-surveillance: known wireless fingerprints of Flock Safety
// ALPR cameras and related gear. Detection is receive-only.
//
// Signatures cross-verified against the flock-you project (colonelpanichacks,
// promiscious-dev + main), its forks, NSM-Barii/flock-back, and ESP32Marauder.
//
// WiFi confirmation is deliberately conservative: several of the OUIs below are
// shared with common vendors (Espressif, Samsung, Liteon), and ordinary devices
// emit wildcard probe requests too. So an OUI + wildcard match alone is only a
// WEAK hit; a CONFIRMED WiFi hit additionally requires the Flock/LiteON vendor
// information-element fingerprint (OUI 50:6f:9a, prefix 50 6f 9a 16 03 01 03).
// =============================================================================

#include <Arduino.h>
#include <string.h>
#include <ctype.h>

// ---- BLE manufacturer company ID used by the Flock BLE companion ----
#define FLOCK_BLE_COMPANY_ID   0x09C8   // XUNTONG (little-endian on air: C8 09)

// ---- Detection reason codes (higher value = stronger confidence) ----
enum FlockReason : uint8_t {
    FLOCK_NONE        = 0,
    FLOCK_WIFI_OUI    = 1,   // weak: Flock OUI + wildcard probe, no vendor IE
    FLOCK_BLE_OUI     = 2,   // weak: Flock OUI on a public BLE address
    FLOCK_BLE_RAVEN   = 3,   // confirmed: Raven custom service UUID
    FLOCK_BLE_NAME    = 4,   // confirmed: Flock BLE device name
    FLOCK_WIFI_SIG    = 5,   // confirmed: wildcard probe + OUI + LiteON vendor IE
    FLOCK_BLE_MFG     = 6,   // confirmed: BLE manufacturer ID 0x09C8
};

inline const char* flock_reason_str(uint8_t r) {
    switch (r) {
        case FLOCK_WIFI_SIG:  return "WIFI SIG";
        case FLOCK_BLE_MFG:   return "BLE MFG";
        case FLOCK_BLE_NAME:  return "BLE NAME";
        case FLOCK_BLE_RAVEN: return "RAVEN";
        case FLOCK_WIFI_OUI:  return "WIFI OUI";
        case FLOCK_BLE_OUI:   return "BLE OUI";
        default:              return "-";
    }
}

// A confirmed reason is strong enough to raise the alert on its own.
inline bool flock_reason_confirmed(uint8_t r) {
    return r >= FLOCK_BLE_RAVEN;   // RAVEN, NAME, WIFI_SIG, BLE_MFG
}

// -----------------------------------------------------------------------------
// Known Flock Safety WiFi OUI prefixes (3-byte, big-endian as printed).
// b4:1e:52 is the only OUI registered to Flock Safety in the IEEE registry;
// the rest are contract-vendor (mostly Liteon) OUIs observed in deployments.
// -----------------------------------------------------------------------------
static const uint8_t FLOCK_OUIS[][3] = {
    {0xb4, 0x1e, 0x52},                                          // Flock Safety (IEEE)
    {0x70, 0xc9, 0x4e}, {0x3c, 0x91, 0x80}, {0xd8, 0xf3, 0xbc}, {0x80, 0x30, 0x49},
    {0xb8, 0x35, 0x32}, {0x14, 0x5a, 0xfc}, {0x74, 0x4c, 0xa1}, {0x08, 0x3a, 0x88},
    {0x9c, 0x2f, 0x9d}, {0xc0, 0x35, 0x32}, {0x94, 0x08, 0x53}, {0xe4, 0xaa, 0xea},
    {0xf4, 0x6a, 0xdd}, {0xf8, 0xa2, 0xd6}, {0x24, 0xb2, 0xb9}, {0x00, 0xf4, 0x8d},
    {0xd0, 0x39, 0x57}, {0xe8, 0xd0, 0xfc}, {0xe0, 0x4f, 0x43}, {0xb8, 0x1e, 0xa4},
    {0x70, 0x08, 0x94}, {0x58, 0x8e, 0x81}, {0xec, 0x1b, 0xbd}, {0x3c, 0x71, 0xbf},
    {0x58, 0x00, 0xe3}, {0x90, 0x35, 0xea}, {0x5c, 0x93, 0xa2}, {0x64, 0x6e, 0x69},
    {0x48, 0x27, 0xea}, {0xa4, 0xcf, 0x12}, {0x82, 0x6b, 0xf2},
};
static const int FLOCK_OUI_COUNT = sizeof(FLOCK_OUIS) / sizeof(FLOCK_OUIS[0]);

// OUIs shared with very common vendors — far too broad to ever confirm on their
// own (Espressif = every ESP32, incl. this board; Samsung = phones). For these
// we require the vendor-IE fingerprint before recording anything at all.
static const uint8_t FLOCK_GENERIC_OUIS[][3] = {
    {0xa4, 0xcf, 0x12},   // Espressif
    {0x3c, 0x71, 0xbf},   // Espressif
    {0x48, 0x27, 0xea},   // Samsung
    {0xec, 0x1b, 0xbd},   // Silicon Labs — BLE/Zigbee SoC in countless unrelated products
    {0x08, 0x3a, 0x88},   // Universal Global Scientific Industrial — broad ODM
};
static const int FLOCK_GENERIC_OUI_COUNT =
    sizeof(FLOCK_GENERIC_OUIS) / sizeof(FLOCK_GENERIC_OUIS[0]);

// Match a raw 3-byte OUI (from a MAC transmitter address).
inline bool flock_is_oui(const uint8_t* oui3) {
    for (int i = 0; i < FLOCK_OUI_COUNT; i++)
        if (FLOCK_OUIS[i][0] == oui3[0] && FLOCK_OUIS[i][1] == oui3[1] &&
            FLOCK_OUIS[i][2] == oui3[2]) return true;
    return false;
}

inline bool flock_oui_is_generic(const uint8_t* oui3) {
    for (int i = 0; i < FLOCK_GENERIC_OUI_COUNT; i++)
        if (FLOCK_GENERIC_OUIS[i][0] == oui3[0] && FLOCK_GENERIC_OUIS[i][1] == oui3[1] &&
            FLOCK_GENERIC_OUIS[i][2] == oui3[2]) return true;
    return false;
}

// A transmitter address we should ignore for OUI purposes: group/multicast
// (bit0) or locally-administered/randomised (bit1). Real Flock cameras use
// their vendor's universally-administered unicast MACs.
inline bool flock_addr_ignorable(const uint8_t* mac) {
    return (mac[0] & 0x01) || (mac[0] & 0x02);
}

// -----------------------------------------------------------------------------
// WiFi vendor-IE fingerprint: the Flock/LiteON Wi-Fi Direct (P2P) element.
// Walk the probe-request tagged parameters for a vendor-specific IE (tag 221)
// whose payload begins with OUI 50:6f:9a followed by 16 03 01 03.
// `body` points at the first tagged parameter (802.11 frame byte offset 24).
// -----------------------------------------------------------------------------
static const uint8_t FLOCK_LITEON_IE[7] = {0x50, 0x6f, 0x9a, 0x16, 0x03, 0x01, 0x03};

inline bool flock_probe_has_vendor_ie(const uint8_t* body, int body_len) {
    int i = 0;
    while (i + 2 <= body_len) {
        uint8_t tag = body[i];
        uint8_t len = body[i + 1];
        if (i + 2 + (int)len > body_len) break;
        if (tag == 221 && len >= 7 &&
            memcmp(body + i + 2, FLOCK_LITEON_IE, 7) == 0) {
            return true;
        }
        i += 2 + len;
    }
    return false;
}

// -----------------------------------------------------------------------------
// BLE name matching (case-insensitive substring). These strings are specific
// to Flock/Penguin gear; "flock" is the loosest and mildly false-positive prone.
// -----------------------------------------------------------------------------
inline bool _flock_ci_contains(const char* hay, const char* needle) {
    if (!hay || !needle) return false;
    size_t nl = strlen(needle);
    if (nl == 0) return false;
    for (const char* h = hay; *h; h++) {
        size_t k = 0;
        while (h[k] && k < nl && tolower((unsigned char)h[k]) == tolower((unsigned char)needle[k])) k++;
        if (k == nl) return true;
    }
    return false;
}

inline bool flock_ble_name_match(const char* name) {
    if (!name || !name[0]) return false;
    static const char* pats[] = { "fs ext battery", "penguin", "pigvision", "flock" };
    for (auto p : pats) if (_flock_ci_contains(name, p)) return true;
    return false;
}

// Raven gunshot-detector custom GATT service UUIDs (0x3100..0x3500 base).
// Generic SIG UUIDs (180a/1809/1819) are intentionally excluded (too common).
inline bool flock_ble_is_raven_uuid(const char* uuid) {
    if (!uuid) return false;
    static const char* raven[] = {
        "00003100-0000-1000-8000-00805f9b34fb",
        "00003200-0000-1000-8000-00805f9b34fb",
        "00003300-0000-1000-8000-00805f9b34fb",
        "00003400-0000-1000-8000-00805f9b34fb",
        "00003500-0000-1000-8000-00805f9b34fb",
    };
    for (auto u : raven) if (strcasecmp(uuid, u) == 0) return true;
    return false;
}
