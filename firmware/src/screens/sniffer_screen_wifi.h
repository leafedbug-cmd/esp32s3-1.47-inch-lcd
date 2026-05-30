#pragma once
// WiFi AP List screen for standalone sniffer
#include "../display/display_mgr.h"
#include "../sniffer/sniffer_mgr.h"

extern SnifferMgr sniffer_mgr;

class SnifferWifiScreen {
public:
    void draw() {
        display_clear();
        _header();
        _list();
        _footer();
        display_flush();
    }

private:
    void _header() {
        spr.fillRect(0, 0, SCREEN_WIDTH, HEADER_H, 0x2000);  // deep red
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(0xF800, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("WIFI  APs", 4, 6);

        char buf[16];
        snprintf(buf, sizeof(buf), "%d FOUND", (int)sniffer_mgr.wifi_count);
        spr.setTextDatum(TR_DATUM);
        spr.setTextColor(COLOR_CYAN_DIM, COLOR_BG);
        spr.drawString(buf, SCREEN_WIDTH - 4, 6);
    }

    void _list() {
        int wc = sniffer_mgr.wifi_count;
        int y = CONTENT_Y + 2;
        char buf[40];

        if (wc == 0) {
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
            spr.setTextDatum(MC_DATUM);
            uint8_t dot = (millis() / 400) % 4;
            const char* dots[] = { "scanning .  ", "scanning .. ", "scanning ...", "scanning    " };
            spr.drawString(dots[dot], SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
            return;
        }

        int max_rows = (SCREEN_HEIGHT - HEADER_H - FOOTER_H - 4) / 13;
        int show = min(wc, max_rows);

        for (int i = 0; i < show; i++) {
            SniffedWifi& w = sniffer_mgr.wifi[i];
            int bars = _rssi_bars(w.rssi);
            uint16_t col = bars >= 3 ? COLOR_GREEN : bars >= 2 ? COLOR_ORANGE : COLOR_RED;

            // Signal bars (4 tiny rects)
            int bx = COL1_X + 1;
            for (int b = 0; b < 4; b++) {
                uint16_t bc = b < bars ? col : COLOR_GREY_DARK;
                int bh = (b + 1) * 2 + 1;
                spr.fillRect(bx + b * 4, y + (8 - bh), 3, bh, bc);
            }

            // SSID (truncate to 14 chars)
            char ssid[15];
            const char* src = w.ssid[0] ? w.ssid : "(hidden)";
            strncpy(ssid, src, 14); ssid[14] = '\0';
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(col, COLOR_BG);
            spr.setTextDatum(TL_DATUM);
            spr.drawString(ssid, bx + 18, y);

            // Channel + open/lock
            snprintf(buf, sizeof(buf), "ch%d%s", w.channel, w.open ? " !" : "");
            spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
            spr.setTextDatum(TR_DATUM);
            spr.drawString(buf, SCREEN_WIDTH - 3, y);

            y += 13;
        }
        if (wc > max_rows) {
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
            spr.setTextDatum(ML_DATUM);
            snprintf(buf, sizeof(buf), "  +%d more", wc - max_rows);
            spr.drawString(buf, COL1_X, y);
        }
    }

    void _footer() {
        int fy = SCREEN_HEIGHT - FOOTER_H;
        spr.fillRect(0, fy, SCREEN_WIDTH, FOOTER_H, 0x2000);
        spr.setTextFont(FONT_TINY);
        spr.setTextDatum(MC_DATUM);
        spr.setTextColor(0xFB00, COLOR_BG);
        spr.drawString("[BOOT] NEXT SCREEN: BLE", SCREEN_WIDTH / 2, fy + 4);
    }

    int _rssi_bars(int rssi) {
        if (rssi >= -55) return 4;
        if (rssi >= -67) return 3;
        if (rssi >= -78) return 2;
        if (rssi >= -89) return 1;
        return 0;
    }
};
