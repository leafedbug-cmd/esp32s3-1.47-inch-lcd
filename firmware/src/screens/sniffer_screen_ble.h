#pragma once
// BLE Device List screen for standalone sniffer
#include "../display/display_mgr.h"
#include "../sniffer/sniffer_mgr.h"

extern SnifferMgr sniffer_mgr;

class SnifferBleScreen {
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
        spr.fillRect(0, 0, SCREEN_WIDTH, HEADER_H, 0x100A);  // deep purple
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_PURPLE, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("BLE  DEVICES", 4, 6);

        char buf[16];
        snprintf(buf, sizeof(buf), "%d FOUND", (int)sniffer_mgr.ble_count);
        spr.setTextDatum(TR_DATUM);
        spr.setTextColor(COLOR_PURPLE_DIM, COLOR_BG);
        spr.drawString(buf, SCREEN_WIDTH - 4, 6);
    }

    void _list() {
        int bc = sniffer_mgr.ble_count;
        int y = CONTENT_Y + 2;
        char buf[40];

        if (bc == 0) {
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
            spr.setTextDatum(MC_DATUM);
            uint8_t dot = (millis() / 400) % 4;
            const char* dots[] = { "scanning .  ", "scanning .. ", "scanning ...", "scanning    " };
            spr.drawString(dots[dot], SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
            return;
        }

        int max_rows = (SCREEN_HEIGHT - HEADER_H - FOOTER_H - 4) / 15;
        int show = min(bc, max_rows);

        for (int i = 0; i < show; i++) {
            SniffedBle& b = sniffer_mgr.ble[i];
            uint16_t col = b.rssi >= -60 ? COLOR_PURPLE
                         : b.rssi >= -75 ? COLOR_CYAN_DIM
                         :                 COLOR_GREY_DIM;

            // Name row
            char name[17]; strncpy(name, b.name, 16); name[16] = '\0';
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(col, COLOR_BG);
            spr.setTextDatum(TL_DATUM);
            spr.drawString(name, COL1_X + 2, y);

            // RSSI right-aligned
            snprintf(buf, sizeof(buf), "%ddBm", b.rssi);
            spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
            spr.setTextDatum(TR_DATUM);
            spr.drawString(buf, SCREEN_WIDTH - 3, y);

            // Address row (smaller, dim)
            spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
            spr.setTextDatum(TL_DATUM);
            spr.drawString(b.address, COL1_X + 2, y + 7);

            y += 15;
        }
        if (bc > max_rows) {
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
            snprintf(buf, sizeof(buf), "  +%d more", bc - max_rows);
            spr.setTextDatum(TL_DATUM);
            spr.drawString(buf, COL1_X, y);
        }
    }

    void _footer() {
        int fy = SCREEN_HEIGHT - FOOTER_H;
        spr.fillRect(0, fy, SCREEN_WIDTH, FOOTER_H, 0x100A);
        spr.setTextFont(FONT_TINY);
        spr.setTextDatum(MC_DATUM);
        spr.setTextColor(COLOR_PURPLE_DIM, COLOR_BG);
        spr.drawString("[BOOT] NEXT SCREEN: SIGNAL", SCREEN_WIDTH / 2, fy + 4);
    }
};
