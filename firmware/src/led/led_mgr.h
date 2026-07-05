#pragma once
// =============================================================================
// Blip Terminal - WS2812 LED Manager
// GPIO 38, 1 LED, 12 normal modes + scanner mode (13)
// Supports blink_wifi()/blink_ble() detection flashes
// =============================================================================

#include <Adafruit_NeoPixel.h>
#include "../config.h"
#include "../data/data_store.h"

#define LED_MODE_INTERVAL   25000   // ms before auto-cycling to next mode
#define LED_UPDATE_MS       18      // ms between LED updates
#define LED_BRIGHTNESS      70      // 0-255

#define LED_BLINK_MS        90      // ms per blink on/off half-cycle

class LedMgr {
public:
    void begin() {
        _strip.begin();
        _strip.setBrightness(LED_BRIGHTNESS);
        _strip.clear();
        _strip.show();
    }

    void tick() {
        uint32_t now = millis();

        // ---- Blink queue takes priority over normal mode ----
        if (_blink_count > 0) {
            if (now - _blink_ms >= LED_BLINK_MS) {
                _blink_ms = now;
                bool on = (_blink_count % 2 == 0);
                _strip.setPixelColor(0, on ? _blink_color : 0);
                _strip.show();
                _blink_count--;
            }
            return;
        }

        // ---- Normal mode auto-cycle (disabled in sniffer mode) ----
        if (!_lock_mode && now - _mode_timer >= LED_MODE_INTERVAL) {
            _mode       = (_mode + 1) % NUM_MODES;
            _mode_timer = now;
            _phase      = 0;
        }

        if (now - _last_update >= LED_UPDATE_MS) {
            _last_update = now;
            _phase++;
            _apply();
        }
    }

    // Force a specific mode (stops auto-cycling)
    void set_mode(uint8_t m) {
        _mode       = m % NUM_TOTAL_MODES;
        _mode_timer = millis();
        _phase      = 0;
        _lock_mode  = true;   // stop auto-cycling when mode is set explicitly
    }

    // Resume auto-cycling from current mode
    void resume_cycle() {
        _lock_mode  = false;
        _mode_timer = millis();
    }

    // Provide live sniffer context for scanner mode rendering.
    // screen_idx: 0=WiFi, 1=BLE, 2=Signal
    void set_sniffer_state(uint8_t screen_idx, int wifi_count, int ble_count, bool sd_ok) {
        _sniffer_screen = screen_idx;
        _sniffer_wifi   = wifi_count < 0 ? 0 : wifi_count;
        _sniffer_ble    = ble_count < 0 ? 0 : ble_count;
        _sniffer_sd_ok  = sd_ok;
    }

    // Blink green — WiFi device newly detected
    void blink_wifi(int pulses = 2) {
        _blink_color = _green(160);
        _blink_count = pulses * 2;
        _blink_ms    = millis();
    }

    // Blink blue — BLE device newly detected
    void blink_ble(int pulses = 2) {
        _blink_color = _blue(160);
        _blink_count = pulses * 2;
        _blink_ms    = millis();
    }

    uint8_t current_mode() const { return _mode; }

    static constexpr int NUM_MODES       = 12;  // normal modes (0-11)
    static constexpr int NUM_TOTAL_MODES = 13;  // includes scanner mode (12)

private:
    Adafruit_NeoPixel _strip { RGB_LED_COUNT, RGB_LED_PIN, NEO_RGB + NEO_KHZ800 };
    uint8_t  _mode        = 0;
    uint32_t _mode_timer  = 0;
    uint32_t _last_update = 0;
    uint32_t _phase       = 0;
    bool     _lock_mode   = false;

    // Live sniffer context for functional scanner LED behavior
    uint8_t  _sniffer_screen = 0;
    int      _sniffer_wifi   = 0;
    int      _sniffer_ble    = 0;
    bool     _sniffer_sd_ok  = true;

    // Blink state
    uint32_t _blink_color = 0;
    int      _blink_count = 0;
    uint32_t _blink_ms    = 0;

    // ------------------------------------------------------------------
    void _apply() {
        uint32_t c = 0;
        switch (_mode) {
            case 0:  c = _rainbow();              break;
            case 1:  c = _breathe(0, 255, 0);     break;  // green
            case 2:  c = _breathe(0, 0, 255);     break;  // blue
            case 3:  c = _breathe(255, 0, 0);     break;  // red
            case 4:  c = _breathe(255, 220, 0);   break;  // yellow
            case 5:  c = _disco();                 break;
            case 6:  c = _fire();                  break;
            case 7:  c = _ice();                   break;
            case 8:  c = _status_indicator();      break;  // live wifi/api colours
            case 9:  c = _cyberpunk();             break;
            case 10: c = _ocean();                 break;
            case 11: c = _police();                break;
            case 12: c = _scanner();               break;  // sniffer active
        }
        _strip.setPixelColor(0, c);
        _strip.show();
    }

    // ------------------------------------------------------------------

    uint32_t _rainbow() {
        static const uint32_t pal[] = {
            _red(120), _green(120), _blue(120), _yellow(120)
        };
        return pal[(_phase / 12) % 4];
    }

    uint32_t _breathe(uint8_t r, uint8_t g, uint8_t b) {
        float t   = sinf((float)_phase * (2.0f * 3.14159f / 166.0f));
        uint8_t d = (uint8_t)(40.0f + 80.0f * (0.5f + 0.5f * t));
        return _strip.Color((uint32_t)r * d / 255, (uint32_t)g * d / 255, (uint32_t)b * d / 255);
    }

    uint32_t _disco() {
        static const uint8_t pal[][3] = {
            {255,   0,   0}, {0, 255,   0}, {0,   0, 255}, {255, 220, 0},
            {255,   0,   0}, {0, 255,   0}, {0,   0, 255}, {255, 220, 0},
        };
        uint8_t idx = (_phase / 5) % 8;
        return _strip.Color(pal[idx][0] >> 1, pal[idx][1] >> 1, pal[idx][2] >> 1);
    }

    uint32_t _fire() {
        uint8_t flicker = 90 + (uint8_t)((_phase * 37 + _phase * _phase * 3) & 0x5F);
        bool yellow_peak = ((_phase >> 2) & 0x03) == 0;
        return yellow_peak ? _strip.Color(flicker, (uint8_t)(flicker * 7 / 8), 0)
                           : _strip.Color(flicker, 0, 0);
    }

    uint32_t _ice() {
        return _breathe(0, 0, 200);
    }

    uint32_t _status_indicator() {
        float t     = sinf((float)_phase * 0.038f);
        uint8_t dim = (uint8_t)(45.0f + 50.0f * (0.5f + 0.5f * t));
        bool wifi   = g_data.wifi_ok;
        bool api    = g_data.api_ok;
        if (wifi && api)  return _strip.Color(0, dim, 0);
        if (wifi && !api) return _strip.Color(dim, dim >> 1, 0);
        return _strip.Color(dim, 0, 0);
    }

    uint32_t _cyberpunk() {
        uint8_t p = (uint8_t)(_phase & 0x3F);
        uint8_t v = (p < 32) ? (uint8_t)(80 + p * 3) : (uint8_t)(80 + (63 - p) * 3);
        return ((_phase >> 6) & 0x01) ? _strip.Color(v, 0, 0) : _strip.Color(0, 0, v);
    }

    uint32_t _ocean() {
        float t = sinf((float)_phase * 0.025f);
        uint8_t v = (uint8_t)(70.0f + 60.0f * (0.5f + 0.5f * t));
        return ((_phase >> 5) & 0x01) ? _strip.Color(0, v, 0) : _strip.Color(0, 0, v);
    }

    uint32_t _police() {
        uint8_t slot = (_phase >> 3) & 0x1F;
        if (slot < 8) {
            uint8_t v = (slot < 4) ? slot * 30 : (7 - slot) * 30;
            return _strip.Color(0, 0, v);
        }
        if (slot >= 8 && slot < 10) return _strip.Color(0, 0, 0);
        if (slot >= 10 && slot < 18) {
            uint8_t s = slot - 10;
            uint8_t v = (s < 4) ? s * 30 : (7 - s) * 30;
            return _strip.Color(v, 0, 0);
        }
        return _strip.Color(0, 0, 0);
    }

    // Mode 12: functional sniffer indicator
    // - Color = current screen (WiFi/BLE/Signal)
    // - Pulse rate/brightness = detection density
    // - SD logging failure = red alert pulse
    uint32_t _scanner() {
        if (!_sniffer_sd_ok) {
            uint8_t pulse = ((_phase >> 3) & 0x01) ? 170 : 35;
            return _red(pulse);
        }

        uint32_t base = _green(120);
        switch (_sniffer_screen) {
            case 0: base = _green(120);  break;  // WiFi screen
            case 1: base = _blue(120);   break;  // BLE screen
            case 2: base = _yellow(120); break;  // Signal screen
            default: break;
        }

        int total = _sniffer_wifi + _sniffer_ble;
        if (total > 40) total = 40;

        // More detections => brighter and quicker pulse.
        uint8_t floor = (uint8_t)(28 + total * 2);
        uint8_t span  = (uint8_t)(35 + total * 3);
        float t = sinf((float)_phase * (0.045f + total * 0.0012f));
        uint8_t dyn = (uint8_t)(floor + span * (0.5f + 0.5f * t));

        uint8_t r = (base >> 16) & 0xFF;
        uint8_t g = (base >> 8) & 0xFF;
        uint8_t b = base & 0xFF;

        r = (uint8_t)((uint16_t)r * dyn / 255);
        g = (uint8_t)((uint16_t)g * dyn / 255);
        b = (uint8_t)((uint16_t)b * dyn / 255);

        return _strip.Color(r, g, b);
    }

    uint32_t _red(uint8_t v)    { return _strip.Color(v, 0, 0); }
    uint32_t _green(uint8_t v)  { return _strip.Color(0, v, 0); }
    uint32_t _blue(uint8_t v)   { return _strip.Color(0, 0, v); }
    uint32_t _yellow(uint8_t v) { return _strip.Color(v, (uint8_t)(v * 7 / 8), 0); }

    uint32_t _wheel(uint8_t pos) {
        pos = 255 - pos;
        if (pos < 85)  return _strip.Color((255 - pos * 3) >> 1, 0, (pos * 3) >> 1);
        if (pos < 170) { pos -= 85; return _strip.Color(0, (pos * 3) >> 1, (255 - pos * 3) >> 1); }
        pos -= 170;
        return _strip.Color((pos * 3) >> 1, (255 - pos * 3) >> 1, 0);
    }
};
