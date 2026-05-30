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

    // Blink cyan — WiFi device newly detected
    void blink_wifi(int pulses = 2) {
        _blink_color = _strip.Color(0, 140, 255);   // cyan
        _blink_count = pulses * 2;
        _blink_ms    = millis();
    }

    // Blink purple — BLE device newly detected
    void blink_ble(int pulses = 2) {
        _blink_color = _strip.Color(160, 0, 255);   // purple
        _blink_count = pulses * 2;
        _blink_ms    = millis();
    }

    uint8_t current_mode() const { return _mode; }

    static constexpr int NUM_MODES       = 12;  // normal modes (0-11)
    static constexpr int NUM_TOTAL_MODES = 13;  // includes scanner mode (12)

private:
    Adafruit_NeoPixel _strip { RGB_LED_COUNT, RGB_LED_PIN, NEO_GRB + NEO_KHZ800 };
    uint8_t  _mode        = 0;
    uint32_t _mode_timer  = 0;
    uint32_t _last_update = 0;
    uint32_t _phase       = 0;
    bool     _lock_mode   = false;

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
            case 2:  c = _breathe(0, 200, 255);   break;  // cyan
            case 3:  c = _breathe(160, 0, 255);   break;  // purple
            case 4:  c = _breathe(255, 140, 0);   break;  // orange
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
        return _wheel((uint8_t)(_phase & 0xFF));
    }

    uint32_t _breathe(uint8_t r, uint8_t g, uint8_t b) {
        float t   = sinf((float)_phase * (2.0f * 3.14159f / 166.0f));
        uint8_t d = (uint8_t)(40.0f + 80.0f * (0.5f + 0.5f * t));
        return _strip.Color((uint32_t)r * d / 255, (uint32_t)g * d / 255, (uint32_t)b * d / 255);
    }

    uint32_t _disco() {
        static const uint8_t pal[][3] = {
            {255, 0,   80 }, {0, 255, 20  }, {0,   80,  255},
            {255, 180, 0  }, {200, 0, 255 }, {0,   255, 200},
            {255, 255, 0  }, {0,   220, 220},
        };
        uint8_t idx = (_phase / 5) % 8;
        return _strip.Color(pal[idx][0] >> 1, pal[idx][1] >> 1, pal[idx][2] >> 1);
    }

    uint32_t _fire() {
        uint8_t f = 60 + (uint8_t)((_phase * 37 + _phase * _phase * 3) & 0x5F);
        return _strip.Color(f, f >> 3, 0);
    }

    uint32_t _ice() {
        float t   = sinf((float)_phase * 0.04f);
        uint8_t b = (uint8_t)(80.0f + 70.0f * t);
        uint8_t w = (uint8_t)(30.0f + 30.0f * t);
        return _strip.Color(w, w, b);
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
        uint8_t p = (uint8_t)(_phase & 0xFF);
        uint8_t r = (p < 128) ? 0 : (uint8_t)((p - 128) * 2);
        uint8_t b = (p < 128) ? (uint8_t)(p * 2) : (uint8_t)((255 - p) * 2);
        return _strip.Color(r >> 1, 0, b >> 1);
    }

    uint32_t _ocean() {
        float t   = sinf((float)_phase * 0.03f);
        uint8_t b = (uint8_t)(80.0f + 70.0f * t);
        uint8_t g = (uint8_t)(20.0f + 35.0f * t);
        return _strip.Color(0, g, b);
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

    // Mode 12: fast blue/teal sweep — sniffer is actively scanning
    uint32_t _scanner() {
        uint8_t p = (uint8_t)((_phase * 4) & 0xFF);
        uint8_t b = (p < 128) ? p * 2 : (uint8_t)((255 - p) * 2);
        uint8_t g = b >> 3;
        return _strip.Color(0, g, b >> 1);
    }

    uint32_t _wheel(uint8_t pos) {
        pos = 255 - pos;
        if (pos < 85)  return _strip.Color((255 - pos * 3) >> 1, 0, (pos * 3) >> 1);
        if (pos < 170) { pos -= 85; return _strip.Color(0, (pos * 3) >> 1, (255 - pos * 3) >> 1); }
        pos -= 170;
        return _strip.Color((pos * 3) >> 1, (255 - pos * 3) >> 1, 0);
    }
};
