#pragma once
// =============================================================================
// Blip Terminal - Sniffer Manager
// Promiscuous WiFi + BLE device scanner (ESP32-internal, GPIO 0 long-press)
// =============================================================================

#include <Arduino.h>
#include <WiFi.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>

#define SNIFFER_MAX_WIFI        20
#define SNIFFER_MAX_BLE         25
#define SNIFFER_WIFI_SCAN_MS    4000   // ms between WiFi scan cycles

struct SniffedWifi {
    char    ssid[33];
    char    bssid[18];
    int     rssi;
    uint8_t channel;
    bool    open;
};

struct SniffedBle {
    char name[33];
    char address[18];
    int  rssi;
};

// Forward declare so callback can call private method
class SnifferMgr;

class _BleSnifferCallback : public BLEAdvertisedDeviceCallbacks {
public:
    SnifferMgr* mgr = nullptr;
    void onResult(BLEAdvertisedDevice device) override;
};

class SnifferMgr {
    friend class _BleSnifferCallback;
public:
    SniffedWifi      wifi[SNIFFER_MAX_WIFI];
    volatile int     wifi_count = 0;
    volatile bool    new_wifi   = false;   // pulsed high when a new BSSID is first seen

    SniffedBle       ble[SNIFFER_MAX_BLE];
    volatile int     ble_count  = 0;
    volatile bool    new_ble    = false;   // pulsed high when a new MAC is first seen

    // Call once from setup() — allocates mutex
    void begin() {
        _mutex = xSemaphoreCreateMutex();
    }

    // Enter sniffer mode — kick off scans
    void start() {
        if (_active) return;
        _active = true;

        wifi_count     = 0;
        ble_count      = 0;
        new_wifi       = false;
        new_ble        = false;
        _seen_wifi_n   = 0;
        _seen_ble_n    = 0;
        _last_wifi_scan = 0;
        _wifi_scanning  = false;

        // Lazy-init BLE (only happens on first sniffer activation)
        if (!_ble_inited) {
            BLEDevice::init("Blip-Sniffer");
            _ble_inited = true;
        }
        _ble_scan = BLEDevice::getScan();
        _ble_cb.mgr = this;
        _ble_scan->setAdvertisedDeviceCallbacks(&_ble_cb, false);
        _ble_scan->setActiveScan(true);
        _ble_scan->setInterval(100);
        _ble_scan->setWindow(99);
        // duration=0 = indefinite non-blocking scan; callbacks fire per advertisement
        _ble_scan->start(0, false);
    }

    // Exit sniffer mode
    void stop() {
        if (!_active) return;
        _active = false;
        if (_ble_scan) _ble_scan->stop();
        if (_wifi_scanning) { WiFi.scanDelete(); _wifi_scanning = false; }
    }

    bool active() const { return _active; }

    // Call from main loop() while active
    void tick() {
        if (!_active) return;
        uint32_t now = millis();

        // Kick off async WiFi scan periodically
        if (!_wifi_scanning && (now - _last_wifi_scan >= SNIFFER_WIFI_SCAN_MS)) {
            _last_wifi_scan = now;
            WiFi.scanDelete();
            WiFi.scanNetworks(true);  // async: returns immediately
            _wifi_scanning = true;
        }

        if (_wifi_scanning) {
            int16_t n = WiFi.scanComplete();
            if (n == WIFI_SCAN_FAILED) {
                _wifi_scanning = false;
                _last_wifi_scan = now - SNIFFER_WIFI_SCAN_MS + 2000;  // retry sooner
            } else if (n >= 0) {
                _wifi_scanning = false;
                _merge_wifi(n);
                WiFi.scanDelete();
            }
        }
    }

private:
    bool             _active      = false;
    bool             _ble_inited  = false;
    BLEScan*         _ble_scan    = nullptr;
    _BleSnifferCallback _ble_cb;
    SemaphoreHandle_t _mutex      = nullptr;

    uint32_t _last_wifi_scan = 0;
    bool     _wifi_scanning  = false;

    char _seen_bssid[SNIFFER_MAX_WIFI][18];
    int  _seen_wifi_n = 0;
    char _seen_mac[SNIFFER_MAX_BLE][18];
    int  _seen_ble_n  = 0;

    // Merge WiFi scan results — called from main task
    void _merge_wifi(int16_t n) {
        for (int i = 0; i < n; i++) {
            String bssid_s = WiFi.BSSIDstr(i);
            const char* bssid = bssid_s.c_str();

            // Is this BSSID new?
            bool seen = false;
            for (int k = 0; k < _seen_wifi_n; k++) {
                if (strncmp(_seen_bssid[k], bssid, 17) == 0) { seen = true; break; }
            }

            // Update RSSI if already in display list, else add
            bool in_list = false;
            for (int k = 0; k < (int)wifi_count; k++) {
                if (strncmp(wifi[k].bssid, bssid, 17) == 0) {
                    wifi[k].rssi = WiFi.RSSI(i);
                    in_list = true;
                    break;
                }
            }
            if (!in_list && (int)wifi_count < SNIFFER_MAX_WIFI) {
                int idx = wifi_count;
                strncpy(wifi[idx].ssid,   WiFi.SSID(i).c_str(), 32); wifi[idx].ssid[32] = '\0';
                strncpy(wifi[idx].bssid,  bssid, 17);                wifi[idx].bssid[17] = '\0';
                wifi[idx].rssi    = WiFi.RSSI(i);
                wifi[idx].channel = (uint8_t)WiFi.channel(i);
                wifi[idx].open    = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN);
                wifi_count = idx + 1;
            }
            if (!seen && _seen_wifi_n < SNIFFER_MAX_WIFI) {
                strncpy(_seen_bssid[_seen_wifi_n], bssid, 17);
                _seen_bssid[_seen_wifi_n][17] = '\0';
                _seen_wifi_n++;
                new_wifi = true;  // triggers LED blink in main loop
            }
        }
    }

    // Called from BT stack task — protect ble[] with mutex
    void _on_ble_device(BLEAdvertisedDevice& device) {
        std::string addr_s = device.getAddress().toString();
        const char* addr   = addr_s.c_str();

        if (!_mutex || xSemaphoreTake(_mutex, pdMS_TO_TICKS(5)) != pdTRUE) return;

        bool seen = false;
        for (int k = 0; k < _seen_ble_n; k++) {
            if (strncmp(_seen_mac[k], addr, 17) == 0) { seen = true; break; }
        }

        bool in_list = false;
        for (int k = 0; k < (int)ble_count; k++) {
            if (strncmp(ble[k].address, addr, 17) == 0) {
                ble[k].rssi = device.getRSSI();
                in_list = true;
                break;
            }
        }
        if (!in_list && (int)ble_count < SNIFFER_MAX_BLE) {
            int idx = ble_count;
            if (device.haveName()) {
                strncpy(ble[idx].name, device.getName().c_str(), 32);
            } else {
                snprintf(ble[idx].name, 33, "[%s]", addr);
            }
            ble[idx].name[32] = '\0';
            strncpy(ble[idx].address, addr, 17);
            ble[idx].address[17] = '\0';
            ble[idx].rssi = device.getRSSI();
            ble_count = idx + 1;
        }
        if (!seen && _seen_ble_n < SNIFFER_MAX_BLE) {
            strncpy(_seen_mac[_seen_ble_n], addr, 17);
            _seen_mac[_seen_ble_n][17] = '\0';
            _seen_ble_n++;
            new_ble = true;  // triggers LED blink in main loop
        }

        xSemaphoreGive(_mutex);
    }
};

// Out-of-line callback definition (SnifferMgr must be fully defined above)
void _BleSnifferCallback::onResult(BLEAdvertisedDevice device) {
    if (mgr) mgr->_on_ble_device(device);
}
