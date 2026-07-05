#pragma once
// WiFi AP List screen for standalone sniffer
#include "../display/display_mgr.h"
#include "../sniffer/sniffer_mgr.h"

extern SnifferMgr sniffer_mgr;

class SnifferWifiScreen {
public:
    void draw(float cycle_pct) {
        display_clear();
        _header();
        _list();
        _footer(cycle_pct);
        display_flush();
    }

private:
    // Sort WiFi by RSSI descending into a local index array
    void _sorted_idx(int* idx, int n) {
        for (int i = 0; i < n; i++) idx[i] = i;
        for (int i = 1; i < n; i++) {
            int key = idx[i];
            int j = i - 1;
            while (j >= 0 && sniffer_mgr.wifi[idx[j]].rssi < sniffer_mgr.wifi[key].rssi) {
                idx[j + 1] = idx[j]; j--;
            }
            idx[j + 1] = key;
        }
    }

    void _header() {
        spr.fillRect(0, 0, SCREEN_WIDTH, HEADER_H, COLOR_BG);
        spr.drawFastHLine(0, HEADER_H - 1, SCREEN_WIDTH, COLOR_GREEN);
        spr.setTextFont(FONT_SMALL);
        spr.setTextColor(COLOR_GREEN, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("WIFI SCAN", 4, 2);

        uint8_t d = (millis() / 450) % 4;
        const char* anim[] = { "SCAN.", "SCAN..", "SCAN...", "SCAN...." };
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREEN, COLOR_BG);
        spr.drawString(anim[d], 66, 8);

        char buf[10];
        snprintf(buf, sizeof(buf), "%d AP", (int)sniffer_mgr.wifi_count);
        spr.setTextDatum(TR_DATUM);
        spr.setTextColor(COLOR_WHITE, COLOR_BG);
        spr.drawString(buf, SCREEN_WIDTH - 4, 8);
    }

    void _list() {
        int wc = sniffer_mgr.wifi_count;
        if (wc == 0) {
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
            spr.setTextDatum(MC_DATUM);
            spr.drawString("scanning...", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 20);
            return;
        }

        int idx[SNIFFER_MAX_WIFI];
        _sorted_idx(idx, wc);

        int row_h   = 24;
        int max_rows = (SCREEN_HEIGHT - HEADER_H - FOOTER_H - 6) / row_h;
        int show    = min(wc, max_rows);
        int y       = CONTENT_Y + 3;
        char buf[32];
        uint32_t now = millis();

        for (int i = 0; i < show; i++) {
            SniffedWifi& w = sniffer_mgr.wifi[idx[i]];
            int bars = _rssi_bars(w.rssi);
            uint16_t col = bars >= 3 ? COLOR_GREEN : bars >= 2 ? COLOR_YELLOW : COLOR_RED;
            bool is_new = (now - w.first_seen_ms) < SNIFFER_NEW_MS;

            spr.drawRect(1, y - 1, SCREEN_WIDTH - 2, row_h - 2, COLOR_GREY_DARK);

            // Signal bars (4 mini rects)
            int bx = COL1_X;
            for (int b = 0; b < 4; b++) {
                uint16_t bc = b < bars ? col : COLOR_GREY_DARK;
                int bh = (b + 1) * 4;
                spr.fillRect(bx + b * 5, y + row_h - bh - 3, 4, bh, bc);
            }

            // Primary line: SSID
            char ssid[15]; strncpy(ssid, w.ssid[0] ? w.ssid : "(hidden)", 14); ssid[14] = '\0';
            spr.setTextFont(FONT_SMALL);
            spr.setTextColor(col, COLOR_BG);
            spr.setTextDatum(TL_DATUM);
            spr.drawString(ssid, bx + 26, y + 1);

            // Secondary line: channel + lock + RSSI
            snprintf(buf, sizeof(buf), "CH%d %s %ddBm", w.channel, w.open ? "OPEN" : "LOCK", w.rssi);
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(COLOR_WHITE, COLOR_BG);
            spr.drawString(buf, bx + 26, y + 14);

            // NEW badge
            if (is_new) {
                spr.setTextFont(FONT_TINY);
                spr.setTextColor(COLOR_YELLOW, COLOR_BG);
                spr.setTextDatum(TR_DATUM);
                spr.drawString("NEW", SCREEN_WIDTH - 3, y + 2);
            }

            y += row_h;
        }

        // Overflow indicator
        if (wc > show) {
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
            spr.setTextDatum(MC_DATUM);
            snprintf(buf, sizeof(buf), "+%d more", wc - show);
            spr.drawString(buf, SCREEN_WIDTH / 2, y + 2);
        }
    }

    void _footer(float cycle_pct) {
        int fy = SCREEN_HEIGHT - FOOTER_H;
        spr.fillRect(0, fy, SCREEN_WIDTH, FOOTER_H, COLOR_BG);

        // Cycle progress bar
        int pw = (int)((SCREEN_WIDTH - 4) * cycle_pct);
        if (pw > 0) spr.fillRect(2, fy + 1, pw, 2, COLOR_GREEN);

        spr.setTextFont(FONT_TINY);
        spr.setTextDatum(MC_DATUM);
        spr.setTextColor(COLOR_WHITE, COLOR_BG);
        spr.drawString("BOOT: NEXT BLE", SCREEN_WIDTH / 2, fy + 5);
    }

    int _rssi_bars(int rssi) {
        if (rssi >= -55) return 4;
        if (rssi >= -67) return 3;
        if (rssi >= -78) return 2;
        if (rssi >= -89) return 1;
        return 0;
    }
};
