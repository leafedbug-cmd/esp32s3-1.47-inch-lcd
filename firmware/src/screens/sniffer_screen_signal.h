#pragma once
// Signal visualizer screen — aggregate RF energy analyzer
#include "../display/display_mgr.h"
#include "../sniffer/sniffer_mgr.h"

extern SnifferMgr sniffer_mgr;

#define RSSI_MIN        -100
#define RSSI_MAX        0
#define ENERGY_BANDS    16

class SnifferSignalScreen {
public:
    void draw(float cycle_pct) {
        display_clear();
        _update_energy_bands();
        _draw_energy_analyzer();
        _draw_overlay(cycle_pct);
        display_flush();
    }

private:
    float _bands[ENERGY_BANDS] = {0.0f};
    float _total_energy = 0.0f;

    int _rssi_to_energy(int rssi) {
        int v = constrain(rssi, RSSI_MIN, RSSI_MAX);
        return (v - RSSI_MIN) * 100 / (RSSI_MAX - RSSI_MIN);  // 0..100
    }

    int _ble_to_band(const char* addr) {
        // Stable hash so BLE devices spread across BLE half of analyzer bands.
        uint8_t h = 0;
        for (int i = 0; addr && addr[i] != '\0'; i++) {
            h = (uint8_t)(h * 33 + (uint8_t)addr[i]);
        }
        return 8 + (h % 8);  // BLE region: bands 8..15
    }

    void _update_energy_bands() {
        // Fade old energy so bars fluctuate continuously instead of jumping.
        for (int i = 0; i < ENERGY_BANDS; i++) {
            _bands[i] *= 0.86f;
        }

        int wc = sniffer_mgr.wifi_count;
        for (int i = 0; i < wc; i++) {
            const SniffedWifi& w = sniffer_mgr.wifi[i];
            int ch = constrain((int)w.channel, 1, 14);
            int band = (ch - 1) * 8 / 14;  // WiFi region: bands 0..7
            int e = _rssi_to_energy(w.rssi);
            _bands[band] += (float)e * 0.025f;
        }

        int bc = sniffer_mgr.ble_count;
        for (int i = 0; i < bc; i++) {
            const SniffedBle& b = sniffer_mgr.ble[i];
            int band = _ble_to_band(b.address);
            int e = _rssi_to_energy(b.rssi);
            _bands[band] += (float)e * 0.020f;
        }

        float sum = 0.0f;
        for (int i = 0; i < ENERGY_BANDS; i++) {
            if (_bands[i] > 100.0f) _bands[i] = 100.0f;
            sum += _bands[i];
        }
        _total_energy = sum / (float)ENERGY_BANDS;
    }

    void _draw_energy_analyzer() {
        const int top = 22;
        const int bottom = 18;
        const int area_h = SCREEN_HEIGHT - top - bottom;

        // Horizontal energy grid.
        for (int g = 1; g <= 4; g++) {
            int y = top + (area_h * g) / 5;
            spr.drawFastHLine(0, y, SCREEN_WIDTH, COLOR_GREY_DARK);
        }

        const int gap = 2;
        const int bw = (SCREEN_WIDTH - (ENERGY_BANDS + 1) * gap) / ENERGY_BANDS;
        int x = gap;

        for (int i = 0; i < ENERGY_BANDS; i++) {
            float e = _bands[i];
            int h = (int)((e * (area_h - 6)) / 100.0f);
            if (h < 1) h = 1;

            uint16_t col;
            if (e < 35.0f) col = COLOR_GREEN;
            else if (e < 70.0f) col = COLOR_YELLOW;
            else col = COLOR_RED;

            // Left half = WiFi energy, right half = BLE energy.
            if (i < 8) {
                if (e > 30.0f) col = COLOR_CYAN;
            } else {
                if (e > 30.0f) col = COLOR_YELLOW;
            }

            int y0 = top + area_h - h;
            spr.fillRect(x, y0, bw, h, col);
            spr.drawRect(x, top, bw, area_h, COLOR_BG_PANEL);
            x += bw + gap;
        }

        // Central RF intensity meter
        int rf_pct = (int)_total_energy;
        if (rf_pct > 99) rf_pct = 99;
        char rf[20];
        snprintf(rf, sizeof(rf), "RF %d%%", rf_pct);
        spr.setTextFont(FONT_SMALL);
        spr.setTextColor(COLOR_WHITE, COLOR_BG);
        spr.setTextDatum(MC_DATUM);
        spr.drawString(rf, SCREEN_WIDTH / 2, top + 12);
    }

    void _draw_overlay(float cycle_pct) {
        spr.fillRect(0, 0, SCREEN_WIDTH, 18, COLOR_BG);
        spr.drawFastHLine(0, 17, SCREEN_WIDTH, COLOR_GREEN_DARK);

        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREEN, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("ENERGY ANALYZER", 4, 5);

        char stat[16];
        snprintf(stat, sizeof(stat), "W%d B%d", (int)sniffer_mgr.wifi_count, (int)sniffer_mgr.ble_count);
        spr.setTextColor(COLOR_WHITE, COLOR_BG);
        spr.setTextDatum(TR_DATUM);
        spr.drawString(stat, SCREEN_WIDTH - 4, 5);

        int fy = SCREEN_HEIGHT - 12;
        spr.fillRect(0, fy, SCREEN_WIDTH, 12, COLOR_BG);
        int pw = (int)((SCREEN_WIDTH - 4) * cycle_pct);
        if (pw > 0) spr.fillRect(2, fy + 1, pw, 2, COLOR_GREEN);
        spr.setTextFont(FONT_TINY);
        spr.setTextDatum(MC_DATUM);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.drawString("BOOT: NEXT WIFI", SCREEN_WIDTH / 2, fy + 3);
    }
};
