#pragma once
// =============================================================================
// Screen 7: ESP32 Network Scan (portrait — show nearby WiFi + BLE from device)
// =============================================================================

#include "screen_base.h"

class ScreenNetwork : public ScreenBase {
public:
    const char* name()      const override { return ">_ ESP32 SCAN"; }
    const char* index_str() const override { return "7/7"; }

    void draw() override {
        display_clear();
        draw_header(name(), index_str(), g_data.wifi_ok, g_data.api_ok);

        NetworkScanData& n = g_data.network;
        char buf[48];

        int y = CONTENT_Y + 4;

        // ---- WiFi Networks (from ESP32 scan) ----
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREEN, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("WIFI NETWORKS", COL1_X, y);

        snprintf(buf, sizeof(buf), "%d", n.wifi_count);
        spr.setTextColor(COLOR_GREEN_DIM, COLOR_BG);
        spr.setTextDatum(TR_DATUM);
        spr.drawString(buf, SCREEN_WIDTH - 4, y);

        y += 10;

        int max_wifi = min(n.wifi_count, 7);
        if (max_wifi == 0) {
            spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
            spr.setTextDatum(TL_DATUM);
            spr.drawString("SCANNING...", COL1_X, y);
        }
        for (int i = 0; i < max_wifi; i++) {
            int bar_w = _rssi_to_bars(n.wifi[i].rssi);
            uint16_t sig_col = bar_w >= 3 ? COLOR_GREEN
                             : bar_w >= 2 ? COLOR_ORANGE
                             : COLOR_RED;

            char ssid_buf[18];
            strncpy(ssid_buf, n.wifi[i].ssid, 17);
            ssid_buf[17] = '\0';

            spr.setTextFont(FONT_TINY);
            spr.setTextColor(COLOR_GREY, COLOR_BG);
            spr.setTextDatum(TL_DATUM);
            spr.drawString(ssid_buf, COL1_X, y + i * 11);

            // Signal bars
            int bx = SCREEN_WIDTH - 22;
            for (int b = 0; b < 4; b++) {
                uint16_t bc = b < bar_w ? sig_col : COLOR_GREY_DARK;
                spr.fillRect(bx + b * 5, y + i * 11 + (3 - b),
                             4, (b + 1) * 2 + 1, bc);
            }
        }

        y += max_wifi * 11 + 8;
        draw_divider(y);
        y += 6;

        // ---- BLE Devices (from ESP32 scan) ----
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_PURPLE, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("BLE DEVICES", COL1_X, y);

        snprintf(buf, sizeof(buf), "%d", n.ble_count);
        spr.setTextColor(COLOR_PURPLE, COLOR_BG);
        spr.setTextDatum(TR_DATUM);
        spr.drawString(buf, SCREEN_WIDTH - 4, y);

        y += 10;

        int max_ble = min(n.ble_count, 5);
        if (max_ble == 0) {
            spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
            spr.setTextDatum(TL_DATUM);
            spr.drawString("SCANNING...", COL1_X, y);
        }
        for (int i = 0; i < max_ble; i++) {
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(COLOR_GREY, COLOR_BG);
            spr.setTextDatum(TL_DATUM);
            char ble_buf[16];
            strncpy(ble_buf, n.ble[i].name[0] ? n.ble[i].name : "Unknown", 15);
            ble_buf[15] = '\0';
            spr.drawString(ble_buf, COL1_X, y + i * 11);

            snprintf(buf, sizeof(buf), "%d", n.ble[i].rssi);
            spr.setTextColor(COLOR_PURPLE, COLOR_BG);
            spr.setTextDatum(TR_DATUM);
            spr.drawString(buf, SCREEN_WIDTH - 4, y + i * 11);
            spr.setTextDatum(TL_DATUM);
        }

        draw_footer("ESP32 NETWORK SCAN", true);
        display_flush();
    }

private:
    int _rssi_to_bars(int rssi) {
        if (rssi >= -55) return 4;
        if (rssi >= -67) return 3;
        if (rssi >= -78) return 2;
        if (rssi >= -89) return 1;
        return 0;
    }
};
