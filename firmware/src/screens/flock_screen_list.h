#pragma once
// =============================================================================
// FLOK Detector - detections list screen
// One row per detected Flock device: MAC, band, reason, RSSI, hit count, age.
// Confirmed hits sort to the top; strongest signal first within a tier.
// =============================================================================
#include "../display/display_mgr.h"
#include "../flock/flock_detector.h"

extern FlockDetector flok;

class FlockListScreen {
public:
    void draw(float /*cycle_pct*/) {
        display_clear();
        _header();
        _list();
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
        spr.drawString("DETECTIONS", 4, 2);

        char buf[10];
        snprintf(buf, sizeof(buf), "%d", flok.hit_count);
        spr.setTextFont(FONT_TINY);
        spr.setTextDatum(TR_DATUM);
        spr.setTextColor(COLOR_WHITE, COLOR_BG);
        spr.drawString(buf, SCREEN_WIDTH - 4, 6);
    }

    // Rank: confirmed first, then by RSSI descending.
    void _sorted(int* idx, int n) {
        for (int i = 0; i < n; i++) idx[i] = i;
        for (int i = 1; i < n; i++) {
            int key = idx[i], j = i - 1;
            while (j >= 0 && _rank(idx[j]) < _rank(key)) { idx[j + 1] = idx[j]; j--; }
            idx[j + 1] = key;
        }
    }
    long _rank(int i) {
        // confirmed weight dominates; RSSI (negative) breaks ties
        long conf = flock_reason_confirmed(flok.hits[i].reason) ? 100000 : 0;
        return conf + flok.hits[i].rssi;
    }

    void _list() {
        int n = flok.hit_count;
        if (n == 0) {
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(COLOR_GREEN_DIM, COLOR_BG);
            spr.setTextDatum(MC_DATUM);
            spr.drawString("no flock devices seen", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 10);
            spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
            spr.drawString("scanning wifi + ble...", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 + 6);
            return;
        }

        int idx[FLOCK_MAX_HITS];
        _sorted(idx, n);

        int row_h    = 30;
        int max_rows = (SCREEN_HEIGHT - HEADER_H - FOOTER_H - 4) / row_h;
        int show     = min(n, max_rows);
        int y        = CONTENT_Y + 2;
        uint32_t now = millis();
        char buf[40];

        for (int i = 0; i < show; i++) {
            FlockHit& h = flok.hits[idx[i]];
            bool confirmed = flock_reason_confirmed(h.reason);
            bool stale     = (now - h.last_seen) >= FLOCK_ALERT_HOLD_MS;
            uint16_t accent = stale ? COLOR_GREY_DARK : (confirmed ? COLOR_RED : COLOR_YELLOW);

            spr.drawRect(1, y, SCREEN_WIDTH - 2, row_h - 2, COLOR_GREY_DARK);
            spr.fillRect(1, y, 3, row_h - 2, accent);   // status stripe

            // Line 1: MAC
            spr.setTextFont(FONT_SMALL);
            spr.setTextColor(stale ? COLOR_GREY_DIM : COLOR_WHITE, COLOR_BG);
            spr.setTextDatum(TL_DATUM);
            spr.drawString(h.mac, 8, y + 2);

            // Line 2: band + reason + rssi + count
            snprintf(buf, sizeof(buf), "%s %s  %ddBm x%lu",
                     h.band == 0 ? "WiFi" : "BLE",
                     flock_reason_str(h.reason),
                     h.rssi, (unsigned long)h.count);
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(accent, COLOR_BG);
            spr.drawString(buf, 8, y + 18);

            y += row_h;
        }

        if (n > show) {
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
            spr.setTextDatum(MC_DATUM);
            snprintf(buf, sizeof(buf), "+%d more", n - show);
            spr.drawString(buf, SCREEN_WIDTH / 2, y + 2);
        }
    }

    void _footer() {
        int fy = SCREEN_HEIGHT - FOOTER_H;
        spr.fillRect(0, fy, SCREEN_WIDTH, FOOTER_H, COLOR_BG);
        spr.drawFastHLine(0, fy, SCREEN_WIDTH, COLOR_GREEN_DARK);
        spr.setTextFont(FONT_TINY);
        spr.setTextDatum(MC_DATUM);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.drawString("BOOT: INFO", SCREEN_WIDTH / 2, fy + FOOTER_H / 2);
    }
};
