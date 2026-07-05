#pragma once
// BLE Device List screen for standalone sniffer
#include "../display/display_mgr.h"
#include "../sniffer/sniffer_mgr.h"

extern SnifferMgr sniffer_mgr;

class SnifferBleScreen {
public:
    void draw(float cycle_pct) {
        display_clear();
        _header();
        _list();
        _footer(cycle_pct);
        display_flush();
    }

private:
    // Sort BLE by RSSI descending
    void _sorted_idx(int* idx, int n) {
        for (int i = 0; i < n; i++) idx[i] = i;
        for (int i = 1; i < n; i++) {
            int key = idx[i];
            int j = i - 1;
            while (j >= 0 && sniffer_mgr.ble[idx[j]].rssi < sniffer_mgr.ble[key].rssi) {
                idx[j + 1] = idx[j]; j--;
            }
            idx[j + 1] = key;
        }
    }

    int _rssi_bars(int rssi) {
        if (rssi >= -55) return 4;
        if (rssi >= -67) return 3;
        if (rssi >= -78) return 2;
        if (rssi >= -89) return 1;
        return 0;
    }

    void _header() {
        spr.fillRect(0, 0, SCREEN_WIDTH, HEADER_H, COLOR_BG);
        spr.drawFastHLine(0, HEADER_H - 1, SCREEN_WIDTH, COLOR_CYAN);
        spr.setTextFont(FONT_SMALL);
        spr.setTextColor(COLOR_CYAN, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("BLE SCAN", 4, 2);

        uint8_t d = (millis() / 450) % 4;
        const char* anim[] = { "SCAN.", "SCAN..", "SCAN...", "SCAN...." };
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREEN, COLOR_BG);
        spr.drawString(anim[d], 58, 8);

        char buf[10];
        snprintf(buf, sizeof(buf), "%d DEV", (int)sniffer_mgr.ble_count);
        spr.setTextDatum(TR_DATUM);
        spr.setTextColor(COLOR_WHITE, COLOR_BG);
        spr.drawString(buf, SCREEN_WIDTH - 4, 8);
    }

    void _list() {
        int bc = sniffer_mgr.ble_count;
        if (bc == 0) {
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
            spr.setTextDatum(MC_DATUM);
            spr.drawString("scanning...", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 20);
            return;
        }

        int idx[SNIFFER_MAX_BLE];
        _sorted_idx(idx, bc);

        int row_h    = 24;
        int max_rows = (SCREEN_HEIGHT - HEADER_H - FOOTER_H - 6) / row_h;
        int show     = min(bc, max_rows);
        int y        = CONTENT_Y + 3;
        char buf[32];
        uint32_t now = millis();

        for (int i = 0; i < show; i++) {
            SniffedBle& b = sniffer_mgr.ble[idx[i]];
            bool is_new   = (now - b.first_seen_ms) < SNIFFER_NEW_MS;
            int bars      = _rssi_bars(b.rssi);
            uint16_t col  = bars >= 3 ? COLOR_CYAN : bars >= 2 ? COLOR_YELLOW : COLOR_RED;

            spr.drawRect(1, y - 1, SCREEN_WIDTH - 2, row_h - 2, COLOR_GREY_DARK);

            // Mini signal bars
            int bx = COL1_X;
            for (int bb = 0; bb < 4; bb++) {
                uint16_t bc_col = bb < bars ? col : COLOR_GREY_DARK;
                int bh = (bb + 1) * 4;
                spr.fillRect(bx + bb * 5, y + row_h - bh - 4, 4, bh, bc_col);
            }

            // Primary line: name
            char name[13]; strncpy(name, b.name, 12); name[12] = '\0';
            spr.setTextFont(FONT_SMALL);
            spr.setTextColor(col, COLOR_BG);
            spr.setTextDatum(TL_DATUM);
            spr.drawString(name, bx + 26, y);

            // Secondary line: addr + RSSI
            snprintf(buf, sizeof(buf), "%s %ddBm", b.address, b.rssi);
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

        if (bc > show) {
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
            spr.setTextDatum(MC_DATUM);
            snprintf(buf, sizeof(buf), "+%d more", bc - show);
            spr.drawString(buf, SCREEN_WIDTH / 2, y + 2);
        }
    }

    void _footer(float cycle_pct) {
        int fy = SCREEN_HEIGHT - FOOTER_H;
        spr.fillRect(0, fy, SCREEN_WIDTH, FOOTER_H, COLOR_BG);
        int pw = (int)((SCREEN_WIDTH - 4) * cycle_pct);
        if (pw > 0) spr.fillRect(2, fy + 1, pw, 2, COLOR_CYAN);
        spr.setTextFont(FONT_TINY);
        spr.setTextDatum(MC_DATUM);
        spr.setTextColor(COLOR_WHITE, COLOR_BG);
        spr.drawString("BOOT: NEXT SIGNAL", SCREEN_WIDTH / 2, fy + 5);
    }
};
