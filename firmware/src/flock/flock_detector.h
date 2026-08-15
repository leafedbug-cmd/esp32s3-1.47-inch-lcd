#pragma once
// =============================================================================
// FLOK Detector - detection engine
//
// Two passive detectors running concurrently (WiFi + BLE coexistence on S3):
//
//   WiFi:  promiscuous mode, channel-hopping 1..13, parsing 802.11 management
//          frames. Probe requests (subtype 4) whose transmitter OUI is a known
//          Flock OUI are recorded; a *wildcard* SSID (empty IE) escalates the
//          hit to CONFIRMED (the documented Flock camera signature).
//
//   BLE:   active scan; advertisements carrying manufacturer company ID 0x09C8
//          are CONFIRMED; a Flock OUI on the advertised address is a weak hit.
//
// The promiscuous RX callback runs in the WiFi task and the BLE callback in the
// BT task, so writes to the hit table are serialised with a mutex. New entries
// are fully populated before hit_count is published, so the render loop can read
// the table lock-free.
// =============================================================================

#include <Arduino.h>
#include <WiFi.h>
#include "esp_wifi.h"
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include "freertos/queue.h"

#include "flock_sig.h"

#define FLOCK_MAX_HITS        24
#define FLOCK_HOP_MS          250     // channel dwell time (ms)
#define FLOCK_ALERT_HOLD_MS   20000   // keep alerting this long after last hit
#define FLOCK_BLE_WINDOW_MS   6000    // BLE scan restart cadence
#define FLOCK_EVENT_QUEUE_LEN 96      // radio callbacks never wait on serial I/O

struct FlockHit {
    char     mac[18];
    uint8_t  oui[3];
    int      rssi;
    uint8_t  band;        // 0 = WiFi, 1 = BLE
    uint8_t  reason;      // strongest FlockReason seen for this device
    uint32_t first_seen;
    uint32_t last_seen;
    uint32_t count;
};

// Immutable snapshot queued by the radio callbacks and drained by loop().
// Keeping USB serial writes out of the WiFi/BLE callback tasks avoids missed
// frames while still forwarding every accepted detection/repeat when the
// consumer keeps up.
struct FlockDetectionEvent {
    uint32_t sequence;
    uint32_t event_ms;
    FlockHit hit;
};

class FlockDetector;
static FlockDetector* g_flock = nullptr;   // for the C-style promiscuous callback

class _FlockBleCallback : public BLEAdvertisedDeviceCallbacks {
public:
    void onResult(BLEAdvertisedDevice device) override;
};

class FlockDetector {
public:
    FlockHit         hits[FLOCK_MAX_HITS];
    volatile int     hit_count       = 0;
    volatile uint32_t total_frames   = 0;   // Flock-OUI frames seen (incl. repeats)
    volatile uint32_t wifi_hits      = 0;
    volatile uint32_t ble_hits       = 0;
    volatile bool    fresh_hit       = false;  // pulsed for the LED/alert chirp
    volatile uint32_t dropped_events = 0;

    void begin() {
        g_flock = this;
        _mutex  = xSemaphoreCreateMutex();
        _event_queue = xQueueCreate(FLOCK_EVENT_QUEUE_LEN, sizeof(FlockDetectionEvent));
    }

    bool pop_event(FlockDetectionEvent& event) {
        return _event_queue && xQueueReceive(_event_queue, &event, 0) == pdTRUE;
    }

    void start() {
        // ---- WiFi promiscuous ----
        WiFi.mode(WIFI_STA);
        WiFi.STA.begin();          // wait for STA to actually start (tryConnect=false — no association)
        WiFi.disconnect(false, true);
        esp_wifi_set_promiscuous(false);
        wifi_promiscuous_filter_t filter = {};
        filter.filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT;
        esp_wifi_set_promiscuous_filter(&filter);
        esp_wifi_set_promiscuous_rx_cb(&FlockDetector::_promisc_cb);
        esp_wifi_set_promiscuous(true);
        _channel = 1;
        esp_wifi_set_channel(_channel, WIFI_SECOND_CHAN_NONE);
        _last_hop = millis();

        // ---- BLE ----
        if (!_ble_inited) {
            BLEDevice::init("");
            _ble_inited = true;
        }
        _ble_scan = BLEDevice::getScan();
        _ble_scan->setAdvertisedDeviceCallbacks(&_ble_cb, true);
        _ble_scan->setActiveScan(true);
        _ble_scan->setInterval(120);
        _ble_scan->setWindow(100);
        _ble_scan->start(5, nullptr, false);   // non-blocking (nullptr = no wait)
        _last_ble  = millis();
        _ble_busy  = true;
        _active    = true;
    }

    void tick() {
        if (!_active) return;
        uint32_t now = millis();

        // WiFi channel hop
        if (now - _last_hop >= FLOCK_HOP_MS) {
            _last_hop = now;
            _channel  = (_channel % 13) + 1;
            esp_wifi_set_channel(_channel, WIFI_SECOND_CHAN_NONE);
        }

        // BLE scan restart cadence
        if (_ble_busy && (now - _last_ble >= 5500)) {
            _ble_busy = false;
            _last_ble = now;
        }
        if (!_ble_busy && _ble_scan && (now - _last_ble >= FLOCK_BLE_WINDOW_MS - 5500)) {
            _ble_scan->clearResults();
            _ble_scan->start(5, nullptr, false);   // non-blocking (nullptr = no wait)
            _ble_busy = true;
            _last_ble = now;
        }
    }

    uint8_t channel() const { return _channel; }

    // Alert if any CONFIRMED hit was seen recently.
    bool alert_active() const {
        uint32_t now = millis();
        for (int i = 0; i < hit_count; i++) {
            if (flock_reason_confirmed(hits[i].reason) &&
                (now - hits[i].last_seen) < FLOCK_ALERT_HOLD_MS) {
                return true;
            }
        }
        return false;
    }

    // Count of devices seen within the alert window (confirmed + weak).
    int active_count() const {
        uint32_t now = millis();
        int n = 0;
        for (int i = 0; i < hit_count; i++)
            if ((now - hits[i].last_seen) < FLOCK_ALERT_HOLD_MS) n++;
        return n;
    }

    // Strongest RSSI among recently-seen hits (-127 if none).
    int nearest_rssi() const {
        uint32_t now = millis();
        int best = -127;
        for (int i = 0; i < hit_count; i++)
            if ((now - hits[i].last_seen) < FLOCK_ALERT_HOLD_MS && hits[i].rssi > best)
                best = hits[i].rssi;
        return best;
    }

private:
    bool                _active     = false;
    bool                _ble_inited = false;
    BLEScan*            _ble_scan   = nullptr;
    _FlockBleCallback   _ble_cb;
    SemaphoreHandle_t   _mutex      = nullptr;
    QueueHandle_t       _event_queue = nullptr;
    uint32_t            _event_sequence = 0;
    volatile uint8_t    _channel    = 1;
    uint32_t            _last_hop   = 0;
    uint32_t            _last_ble   = 0;
    bool                _ble_busy   = false;

    friend class _FlockBleCallback;

    // ---- static trampoline for the promiscuous RX callback ----
    static void _promisc_cb(void* buf, wifi_promiscuous_pkt_type_t type) {
        if (type != WIFI_PKT_MGMT || !g_flock) return;
        const wifi_promiscuous_pkt_t* pkt = (const wifi_promiscuous_pkt_t*)buf;
        const uint8_t* p   = pkt->payload;
        int            len = pkt->rx_ctrl.sig_len;
        if (len < 26) return;

        uint8_t ftype   = (p[0] >> 2) & 0x03;
        uint8_t subtype = (p[0] >> 4) & 0x0F;
        if (ftype != 0 /*management*/ || subtype != 4 /*probe request*/) return;

        const uint8_t* ta = p + 10;                 // addr2 = transmitter
        if (flock_addr_ignorable(ta) || !flock_is_oui(ta)) return;

        // First tagged parameter (offset 24) is the SSID IE; wildcard = empty.
        bool wildcard = (p[24] == 0x00 && p[25] == 0x00);
        if (!wildcard) return;                      // directed probe — not Flock-style
        bool vendor_ie = flock_probe_has_vendor_ie(p + 24, len - 24);

        uint8_t reason;
        if (vendor_ie)                     reason = FLOCK_WIFI_SIG;   // confirmed
        else if (flock_oui_is_generic(ta)) return;  // shared OUI + no IE => noise
        else                               reason = FLOCK_WIFI_OUI;   // weak

        char mac[18];
        snprintf(mac, sizeof(mac), "%02x:%02x:%02x:%02x:%02x:%02x",
                 ta[0], ta[1], ta[2], ta[3], ta[4], ta[5]);
        g_flock->_record(mac, ta, pkt->rx_ctrl.rssi, /*band=*/0, reason);
    }

    // ---- BLE result handler ----
    void _on_ble(BLEAdvertisedDevice& d) {
        uint8_t reason = FLOCK_NONE;

        // Manufacturer company ID 0x09C8 (XUNTONG) — strongest BLE signal.
        if (d.haveManufacturerData()) {
            String md = d.getManufacturerData();
            if (md.length() >= 2) {
                uint16_t cid = (uint8_t)md[0] | ((uint16_t)(uint8_t)md[1] << 8);
                if (cid == FLOCK_BLE_COMPANY_ID) reason = FLOCK_BLE_MFG;
            }
        }

        // Device name (FS Ext Battery / Penguin / Pigvision / Flock).
        if (reason < FLOCK_BLE_NAME && d.haveName() &&
            flock_ble_name_match(d.getName().c_str())) {
            reason = FLOCK_BLE_NAME;
        }

        // Raven gunshot-detector custom service UUIDs.
        if (reason < FLOCK_BLE_RAVEN && d.haveServiceUUID()) {
            for (int i = 0; i < (int)d.getServiceUUIDCount(); i++) {
                if (flock_ble_is_raven_uuid(d.getServiceUUID(i).toString().c_str())) {
                    reason = FLOCK_BLE_RAVEN;
                    break;
                }
            }
        }

        // Address bytes are needed below regardless of which reason fired.
        String addr = d.getAddress().toString();
        uint8_t o[3] = {0, 0, 0};
        if (addr.length() >= 8) {
            for (int i = 0; i < 3; i++) {
                char h[3] = { addr[i * 3], addr[i * 3 + 1], '\0' };
                o[i] = (uint8_t)strtol(h, nullptr, 16);
            }
        }

        // Public-address OUI as a last-resort weak hit. Random/RPA addresses
        // carry no real vendor info (skip via address-type, not just the
        // LAA/multicast bit heuristic), and shared-vendor OUIs need the same
        // "too generic without more proof" guard the WiFi path already uses.
        if (reason == FLOCK_NONE && d.getAddressType() == BLE_ADDR_TYPE_PUBLIC &&
            !flock_addr_ignorable(o) && flock_is_oui(o) && !flock_oui_is_generic(o)) {
            reason = FLOCK_BLE_OUI;
        }

        if (reason == FLOCK_NONE) return;   // not a Flock signature
        _record(addr.c_str(), o, d.getRSSI(), /*band=*/1, reason);
    }

    // ---- shared hit-table update (serialised across WiFi + BT tasks) ----
    void _record(const char* mac, const uint8_t* oui, int rssi,
                 uint8_t band, uint8_t reason) {
        // Called from the WiFi/BT RX callbacks — never stall them; drop on contention.
        if (!_mutex || xSemaphoreTake(_mutex, pdMS_TO_TICKS(1)) != pdTRUE) return;

        total_frames++;

        // Update existing entry?
        for (int i = 0; i < hit_count; i++) {
            if (strncmp(hits[i].mac, mac, 17) == 0) {
                FlockHit& h = hits[i];
                h.rssi      = rssi;
                h.last_seen = millis();
                h.count++;
                if (reason > h.reason) h.reason = reason;  // keep strongest
                if (flock_reason_confirmed(reason)) fresh_hit = true;
                _queue_event(h);
                xSemaphoreGive(_mutex);
                return;
            }
        }

        // New entry — fully populate, then publish by bumping hit_count.
        int idx;
        if (hit_count < FLOCK_MAX_HITS) {
            idx = hit_count++;                       // publish
        } else {
            // Table full — evict the least-recently-seen device instead of
            // silently dropping every new detection for the rest of the boot.
            idx = 0;
            for (int i = 1; i < hit_count; i++)
                if (hits[i].last_seen < hits[idx].last_seen) idx = i;
        }
        FlockHit& h = hits[idx];
        strncpy(h.mac, mac, 17); h.mac[17] = '\0';
        h.oui[0] = oui[0]; h.oui[1] = oui[1]; h.oui[2] = oui[2];
        h.rssi       = rssi;
        h.band       = band;
        h.reason     = reason;
        h.first_seen = millis();
        h.last_seen  = h.first_seen;
        h.count      = 1;
        if (band == 0) wifi_hits++; else ble_hits++;
        fresh_hit = true;
        _queue_event(h);

        xSemaphoreGive(_mutex);
    }

    void _queue_event(const FlockHit& hit) {
        if (!_event_queue) {
            dropped_events++;
            return;
        }
        FlockDetectionEvent event = {
            .sequence = ++_event_sequence,
            .event_ms = millis(),
            .hit = hit,
        };
        if (xQueueSend(_event_queue, &event, 0) != pdTRUE) dropped_events++;
    }
};

inline void _FlockBleCallback::onResult(BLEAdvertisedDevice device) {
    if (g_flock) g_flock->_on_ble(device);
}
