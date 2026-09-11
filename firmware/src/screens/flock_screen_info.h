#pragma once
// =============================================================================
// FLOK Detector - info / stats screen
// Live counters, scan status, SD-log state, and a short detection legend.
// =============================================================================
#include "../display/display_mgr.h"
#include "../flock/flock_detector.h"

extern FlockDetector flok;
extern bool g_flock_sd_ready;   // defined in main_flock.cpp

class FlockInfoScreen {
public:
    void draw(float /*cycle_pct*/) {
        display_clear();
        _header();
        _stats();
        _legend();
        _footer();
        display_flush();
    }

private:
    void _header() {
        spr.fillRect(0, 0, SCREEN_WIDTH, HEADER_H, COLOR_BG);
        spr.drawFastHLine(0, HEADER_H - 1, SCREEN_WIDTH, COLOR_GREEN_DARK);
        spr.setTextFont(FONT_SMALL);
        spr.setTextColor(COLOR_GREEN, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("SYS / INFO", 4, 2);
    }

    void _kv(int y, const char* k, const char* v, uint16_t vc) {
        spr.setTextFont(FONT_TINY);
        spr.setTextDatum(TL_DATUM);
        spr.setTextColor(COLOR_GREY, COLOR_BG);
        spr.drawString(k, CONTENT_X + 2, y);
        spr.setTextDatum(TR_DATUM);
        spr.setTextColor(vc, COLOR_BG);
        spr.drawString(v, CONTENT_X + CONTENT_W - 2, y);
    }

    void _stats() {
        int y = CONTENT_Y + 6;
        int line = 15;
        char buf[24];

        snprintf(buf, sizeof(buf), "%d", flok.hit_count);
        _kv(y, "Devices",   buf, COLOR_WHITE);            y += line;
        snprintf(buf, sizeof(buf), "%lu", (unsigned long)flok.wifi_hits);
        _kv(y, "WiFi hits", buf, COLOR_CYAN);             y += line;
        snprintf(buf, sizeof(buf), "%lu", (unsigned long)flok.ble_hits);
        _kv(y, "BLE hits",  buf, COLOR_PURPLE);           y += line;
        snprintf(buf, sizeof(buf), "%lu", (unsigned long)flok.total_frames);
        _kv(y, "Sig frames", buf, COLOR_GREY);            y += line;
        snprintf(buf, sizeof(buf), "%d", flok.channel());
        _kv(y, "WiFi ch",   buf, COLOR_GREEN);            y += line;

        uint32_t s = millis() / 1000;
        snprintf(buf, sizeof(buf), "%lu:%02lu", (unsigned long)(s / 60), (unsigned long)(s % 60));
        _kv(y, "Uptime",    buf, COLOR_GREEN_DIM);        y += line;
        _kv(y, "SD log", g_flock_sd_ready ? "ON" : "off",
            g_flock_sd_ready ? COLOR_GREEN : COLOR_GREY_DIM);
    }

    void _legend() {
        int y = CONTENT_Y + 118;
        spr.drawFastHLine(CONTENT_X, y, CONTENT_W, COLOR_GREEN_DARK);
        y += 6;
        spr.setTextFont(FONT_TINY);
        spr.setTextDatum(TL_DATUM);

        spr.setTextColor(COLOR_GREEN, COLOR_BG);
        spr.drawString("DETECTS", CONTENT_X + 2, y);  y += 13;

        spr.setTextColor(COLOR_RED, COLOR_BG);
        spr.drawString("* WiFi vendor-IE sig", CONTENT_X + 2, y);    y += 11;
        spr.setTextColor(COLOR_RED, COLOR_BG);
        spr.drawString("* BLE mfg/name/Raven", CONTENT_X + 2, y);    y += 11;
        spr.setTextColor(COLOR_YELLOW, COLOR_BG);
        spr.drawString("o OUI only (weak)", CONTENT_X + 2, y);       y += 15;

        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.drawString("Passive / receive-only.", CONTENT_X + 2, y); y += 11;
        spr.drawString("32 OUIs + probe IE sig.", CONTENT_X + 2, y);
    }

    void _footer() {
        int fy = SCREEN_HEIGHT - FOOTER_H;
        spr.fillRect(0, fy, SCREEN_WIDTH, FOOTER_H, COLOR_BG);
        spr.drawFastHLine(0, fy, SCREEN_WIDTH, COLOR_GREEN_DARK);
        spr.setTextFont(FONT_TINY);
        spr.setTextDatum(MC_DATUM);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.drawString("BOOT: RADAR", SCREEN_WIDTH / 2, fy + FOOTER_H / 2);
    }
};
