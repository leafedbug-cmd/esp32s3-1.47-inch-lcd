#pragma once
// =============================================================================
// Screen Sniffer: Live ESP32 WiFi + BLE Promiscuous Scanner (portrait 172x320)
// =============================================================================

#include "screen_base.h"
#include "../sniffer/sniffer_mgr.h"

// Defined in main.cpp
extern SnifferMgr sniffer_mgr;

class ScreenSniffer : public ScreenBase {
public:
    const char* name()      const override { return ">_ SNIFFER"; }
    const char* index_str() const override { return "LIVE"; }

    void draw() override {
        display_clear();
        _draw_sniffer_header();

        int y = CONTENT_Y + 2;

        y = _draw_wifi_section(y);
        draw_divider(y);
        y += 5;
        _draw_ble_section(y);

        _draw_sniffer_footer();
        display_flush();
    }

private:
    // Pulsing scan indicator: . .. ... ....
    void _draw_sniffer_header() {
        spr.fillRect(0, 0, SCREEN_WIDTH, HEADER_H, 0x1800);  // deep red header
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(0xFB00, COLOR_BG);  // hot red
        spr.setTextDatum(TL_DATUM);
        spr.drawString(">_ SNIFFER MODE", 4, 6);

        // Animated dots to show scanning is live
        uint8_t dot = (millis() / 400) % 4;
        char dots[5] = {'.', '.', '.', '.', '\0'};
        dots[dot] = ' ';  // one trailing space to "blink" a dot
        spr.setTextColor(0xF800, COLOR_BG);
        spr.setTextDatum(TR_DATUM);
        spr.drawString(dots, SCREEN_WIDTH - 3, 6);
    }

    int _draw_wifi_section(int y) {
        char buf[40];
        int wc = sniffer_mgr.wifi_count;

        spr.setTextFont(FONT_TINY);
        spr.setTextDatum(TL_DATUM);
        spr.setTextColor(COLOR_CYAN, COLOR_BG);
        snprintf(buf, sizeof(buf), "WIFI (%d found)", wc);
        spr.drawString(buf, COL1_X, y);

        spr.setTextColor(COLOR_GREEN_DIM, COLOR_BG);
        spr.setTextDatum(TR_DATUM);
        spr.drawString(_wifi_scan_status(), SCREEN_WIDTH - 4, y);

        y += 11;

        if (wc == 0) {
            spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
            spr.setTextDatum(TL_DATUM);
            spr.drawString("  scanning...", COL1_X, y);
            return y + 11;
        }

        int show = min(wc, 8);
        for (int i = 0; i < show; i++) {
            SniffedWifi& w = sniffer_mgr.wifi[i];
            int bars = _rssi_bars(w.rssi);
            uint16_t col = bars >= 3 ? COLOR_GREEN : bars >= 2 ? COLOR_ORANGE : COLOR_RED;

            char ssid[17]; strncpy(ssid, w.ssid[0] ? w.ssid : "(hidden)", 16); ssid[16] = '\0';
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(col, COLOR_BG);
            spr.setTextDatum(TL_DATUM);
            spr.drawString(ssid, COL1_X + 2, y);

            // Signal bars (right side)
            int bx = SCREEN_WIDTH - 22;
            for (int b = 0; b < 4; b++) {
                uint16_t bc = b < bars ? col : COLOR_GREY_DARK;
                spr.fillRect(bx + b * 5, y + (3 - b), 4, (b + 1) * 2 + 1, bc);
            }

            // Ch + lock indicator (small, dim)
            snprintf(buf, sizeof(buf), "ch%d%s", w.channel, w.open ? "!" : "");
            spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
            spr.setTextDatum(TR_DATUM);
            spr.drawString(buf, bx - 2, y + 2);

            y += 12;
        }
        if (wc > 8) {
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
            spr.setTextDatum(TL_DATUM);
            snprintf(buf, sizeof(buf), "  +%d more", wc - 8);
            spr.drawString(buf, COL1_X, y);
            y += 11;
        }
        return y + 2;
    }

    void _draw_ble_section(int y) {
        char buf[40];
        int bc = sniffer_mgr.ble_count;

        spr.setTextFont(FONT_TINY);
        spr.setTextDatum(TL_DATUM);
        spr.setTextColor(COLOR_PURPLE, COLOR_BG);
        snprintf(buf, sizeof(buf), "BLE  (%d found)", bc);
        spr.drawString(buf, COL1_X, y);

        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TR_DATUM);
        spr.drawString("SCAN", SCREEN_WIDTH - 4, y);
        y += 11;

        if (bc == 0) {
            spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
            spr.setTextDatum(TL_DATUM);
            spr.drawString("  scanning...", COL1_X, y);
            return;
        }

        int show = min(bc, 8);
        for (int i = 0; i < show; i++) {
            SniffedBle& b = sniffer_mgr.ble[i];
            char name[17]; strncpy(name, b.name, 16); name[16] = '\0';

            uint16_t col = b.rssi >= -60 ? COLOR_PURPLE : b.rssi >= -80 ? COLOR_CYAN_DIM : COLOR_GREY_DIM;
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(col, COLOR_BG);
            spr.setTextDatum(TL_DATUM);
            spr.drawString(name, COL1_X + 2, y);

            snprintf(buf, sizeof(buf), "%d", b.rssi);
            spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
            spr.setTextDatum(TR_DATUM);
            spr.drawString(buf, SCREEN_WIDTH - 4, y);

            y += 12;
        }
        if (bc > 8) {
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
            spr.setTextDatum(TL_DATUM);
            snprintf(buf, sizeof(buf), "  +%d more", bc - 8);
            spr.drawString(buf, COL1_X, y);
        }
    }

    void _draw_sniffer_footer() {
        spr.fillRect(0, SCREEN_HEIGHT - FOOTER_H, SCREEN_WIDTH, FOOTER_H, 0x1800);
        spr.setTextFont(FONT_TINY);
        spr.setTextDatum(MC_DATUM);
        spr.setTextColor(0xFB00, COLOR_BG);
        spr.drawString("HOLD BOOT TO EXIT SNIFFER", SCREEN_WIDTH / 2, SCREEN_HEIGHT - FOOTER_H + 4);
    }

    // Tiny status string showing scan phase
    const char* _wifi_scan_status() {
        uint8_t t = (millis() / 600) % 4;
        static const char* states[] = { "SCAN", "SCA.", "SC..", "S..." };
        return states[t];
    }

    int _rssi_bars(int rssi) {
        if (rssi >= -55) return 4;
        if (rssi >= -67) return 3;
        if (rssi >= -78) return 2;
        if (rssi >= -89) return 1;
        return 0;
    }
};
