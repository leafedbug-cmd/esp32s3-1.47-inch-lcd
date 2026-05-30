#pragma once
// Signal Analyzer screen — combined WiFi+BLE sorted by RSSI
#include "../display/display_mgr.h"
#include "../sniffer/sniffer_mgr.h"

extern SnifferMgr sniffer_mgr;

#define SIG_MAX_ENTRIES 16
#define RSSI_MIN        -100
#define RSSI_MAX        0

class SnifferSignalScreen {
public:
    void draw() {
        display_clear();
        _header();
        _build_sorted();
        _draw_bars();
        _footer();
        display_flush();
    }

private:
    struct SigEntry {
        char  label[17];
        int   rssi;
        bool  is_wifi;  // true=cyan, false=purple
    };
    SigEntry _entries[SIG_MAX_ENTRIES];
    int      _count = 0;

    void _header() {
        spr.fillRect(0, 0, SCREEN_WIDTH, HEADER_H, 0x0841);
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREEN, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("SIGNAL ANALYZER", 4, 6);

        char buf[12];
        snprintf(buf, sizeof(buf), "W%d B%d",
                 (int)sniffer_mgr.wifi_count,
                 (int)sniffer_mgr.ble_count);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TR_DATUM);
        spr.drawString(buf, SCREEN_WIDTH - 4, 6);
    }

    void _build_sorted() {
        _count = 0;

        int wc = min((int)sniffer_mgr.wifi_count, SIG_MAX_ENTRIES);
        for (int i = 0; i < wc && _count < SIG_MAX_ENTRIES; i++) {
            SniffedWifi& w = sniffer_mgr.wifi[i];
            const char* src = w.ssid[0] ? w.ssid : "(hidden)";
            strncpy(_entries[_count].label, src, 16);
            _entries[_count].label[16] = '\0';
            _entries[_count].rssi    = w.rssi;
            _entries[_count].is_wifi = true;
            _count++;
        }

        int bc = min((int)sniffer_mgr.ble_count, SIG_MAX_ENTRIES - _count);
        for (int i = 0; i < bc && _count < SIG_MAX_ENTRIES; i++) {
            SniffedBle& b = sniffer_mgr.ble[i];
            strncpy(_entries[_count].label, b.name, 16);
            _entries[_count].label[16] = '\0';
            _entries[_count].rssi    = b.rssi;
            _entries[_count].is_wifi = false;
            _count++;
        }

        // Insertion sort descending by RSSI (strongest first)
        for (int i = 1; i < _count; i++) {
            SigEntry key = _entries[i];
            int j = i - 1;
            while (j >= 0 && _entries[j].rssi < key.rssi) {
                _entries[j + 1] = _entries[j];
                j--;
            }
            _entries[j + 1] = key;
        }
    }

    void _draw_bars() {
        if (_count == 0) {
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
            spr.setTextDatum(MC_DATUM);
            spr.drawString("no devices yet...", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
            return;
        }

        int content_h = SCREEN_HEIGHT - HEADER_H - FOOTER_H - 4;
        int row_h     = content_h / _count;
        if (row_h > 18) row_h = 18;
        if (row_h < 10) row_h = 10;

        int bar_x     = 48;                       // label area width
        int bar_w     = SCREEN_WIDTH - bar_x - 4; // bar drawing area

        int y = CONTENT_Y + 3;
        char buf[10];

        for (int i = 0; i < _count; i++) {
            SigEntry& e = _entries[i];
            uint16_t col = e.is_wifi ? COLOR_CYAN : COLOR_PURPLE;
            if (e.rssi < -80) col = COLOR_RED;
            else if (e.rssi < -67) {
                // dim the strong color
                col = e.is_wifi ? COLOR_CYAN_DIM : COLOR_PURPLE_DIM;
            }

            // Type badge  W / B
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(e.is_wifi ? COLOR_CYAN : COLOR_PURPLE, COLOR_BG);
            spr.setTextDatum(TL_DATUM);
            spr.drawString(e.is_wifi ? "W" : "B", COL1_X, y + (row_h - 8) / 2);

            // Label (max 7 chars to fit)
            char lbl[8]; strncpy(lbl, e.label, 7); lbl[7] = '\0';
            spr.setTextColor(COLOR_GREY, COLOR_BG);
            spr.drawString(lbl, COL1_X + 8, y + (row_h - 8) / 2);

            // Bar background
            int bh = row_h - 4;
            spr.fillRect(bar_x, y + 2, bar_w, bh, COLOR_BG_PANEL);
            spr.drawRect(bar_x, y + 2, bar_w, bh, COLOR_GREY_DARK);

            // Bar fill — map RSSI [-100, 0] → [0, bar_w]
            int rssi_clamped = constrain(e.rssi, RSSI_MIN, RSSI_MAX);
            int fill = (bar_w - 2) * (rssi_clamped - RSSI_MIN) / (RSSI_MAX - RSSI_MIN);
            if (fill > 0)
                spr.fillRect(bar_x + 1, y + 3, fill, bh - 2, col);

            // dBm label inside/after bar
            snprintf(buf, sizeof(buf), "%d", e.rssi);
            spr.setTextColor(COLOR_WHITE, COLOR_BG);
            spr.setTextDatum(TR_DATUM);
            spr.drawString(buf, SCREEN_WIDTH - 2, y + (row_h - 8) / 2);

            y += row_h;
            if (y + row_h > SCREEN_HEIGHT - FOOTER_H) break;
        }

        // X-axis legend at bottom of content
        int ax = SCREEN_HEIGHT - FOOTER_H - 10;
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("-100", bar_x, ax);
        spr.setTextDatum(TR_DATUM);
        spr.drawString("0dBm", SCREEN_WIDTH - 2, ax);
        spr.drawFastHLine(bar_x, ax - 1, bar_w, COLOR_GREY_DARK);
    }

    void _footer() {
        int fy = SCREEN_HEIGHT - FOOTER_H;
        spr.fillRect(0, fy, SCREEN_WIDTH, FOOTER_H, 0x0841);
        spr.setTextFont(FONT_TINY);
        spr.setTextDatum(MC_DATUM);
        spr.setTextColor(COLOR_GREEN_DIM, COLOR_BG);
        spr.drawString("[BOOT] NEXT SCREEN: WIFI", SCREEN_WIDTH / 2, fy + 4);
    }
};
