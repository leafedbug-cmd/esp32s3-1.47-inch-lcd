#pragma once
// =============================================================================
// FLOK Detector - Radar / alert screen (primary)
// Big CLEAR / DETECTED banner + sweeping radar with a blip per Flock device.
// =============================================================================
#include <math.h>
#include "../display/display_mgr.h"
#include "../flock/flock_detector.h"

extern FlockDetector flok;

class FlockRadarScreen {
public:
    void draw(float /*cycle_pct*/) {
        display_clear();
        bool alert = flok.alert_active();
        _header();
        _banner(alert);
        _radar(alert);
        _readout(alert);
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
        spr.drawString(">_ FLOK", 4, 2);

        char buf[10];
        snprintf(buf, sizeof(buf), "CH%02d", flok.channel());
        spr.setTextFont(FONT_TINY);
        spr.setTextDatum(TR_DATUM);
        spr.setTextColor(COLOR_CYAN, COLOR_BG);
        spr.drawString(buf, SCREEN_WIDTH - 4, 6);
    }

    void _banner(bool alert) {
        int by = HEADER_H + 4;
        int bh = 34;
        if (alert) {
            bool flash = (millis() / 350) & 1;
            uint16_t bg = flash ? COLOR_RED : COLOR_RED_DIM;
            spr.fillRect(2, by, SCREEN_WIDTH - 4, bh, bg);
            spr.setTextColor(COLOR_WHITE, bg);
            spr.setTextDatum(MC_DATUM);
            spr.setTextFont(FONT_SMALL);
            spr.drawString("FLOCK DETECTED", SCREEN_WIDTH / 2, by + 12);
            spr.setTextFont(FONT_TINY);
            char buf[24];
            snprintf(buf, sizeof(buf), "%d device(s) nearby", flok.active_count());
            spr.drawString(buf, SCREEN_WIDTH / 2, by + 25);
        } else {
            spr.drawRect(2, by, SCREEN_WIDTH - 4, bh, COLOR_GREEN_DARK);
            spr.setTextColor(COLOR_GREEN, COLOR_BG);
            spr.setTextDatum(MC_DATUM);
            spr.setTextFont(FONT_SMALL);
            spr.drawString("AREA CLEAR", SCREEN_WIDTH / 2, by + 12);
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(COLOR_GREEN_DIM, COLOR_BG);
            spr.drawString("no flock signatures", SCREEN_WIDTH / 2, by + 25);
        }
    }

    void _radar(bool alert) {
        const int cx = SCREEN_WIDTH / 2;
        const int cy = 168;
        const int R  = 66;
        uint16_t ring = alert ? COLOR_RED_DIM : COLOR_GREEN_DARK;

        // Concentric rings + crosshair
        for (int r = R; r > 0; r -= 22) spr.drawCircle(cx, cy, r, ring);
        spr.drawFastHLine(cx - R, cy, 2 * R, ring);
        spr.drawFastVLine(cx, cy - R, 2 * R, ring);

        // Sweep line (rotating) + short trailing fade
        float base = (millis() / 900.0f) * 2.0f * PI;
        for (int t = 0; t < 4; t++) {
            float a = base - t * 0.13f;
            uint16_t c = (t == 0) ? (alert ? COLOR_RED : COLOR_GREEN)
                                  : (alert ? COLOR_RED_DIM : COLOR_GREEN_DARK);
            spr.drawLine(cx, cy, cx + (int)(cosf(a) * R), cy + (int)(sinf(a) * R), c);
        }

        // Blips: one per active device, angle from MAC hash, radius from RSSI
        uint32_t now = millis();
        for (int i = 0; i < flok.hit_count; i++) {
            FlockHit& h = flok.hits[i];
            if ((now - h.last_seen) >= FLOCK_ALERT_HOLD_MS) continue;

            uint32_t hash = 5381;
            for (const char* s = h.mac; *s; s++) hash = hash * 33 + (uint8_t)*s;
            float ang = (hash % 360) * PI / 180.0f;

            int rr = _rssi_radius(h.rssi, R);
            int bx = cx + (int)(cosf(ang) * rr);
            int by = cy + (int)(sinf(ang) * rr);

            bool confirmed = flock_reason_confirmed(h.reason);
            uint16_t col = confirmed ? COLOR_RED : COLOR_YELLOW;
            spr.fillCircle(bx, by, confirmed ? 3 : 2, col);
            if (confirmed) spr.drawCircle(bx, by, 5, COLOR_RED_DIM);   // ping halo
        }

        // Center marker (us)
        spr.fillCircle(cx, cy, 2, COLOR_CYAN);
    }

    void _readout(bool alert) {
        int y = 250;
        int rssi = flok.nearest_rssi();

        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("NEAREST", CONTENT_X + 2, y);

        // Proximity bar (stronger RSSI => fuller/redder)
        int bx = CONTENT_X + 2, bw = CONTENT_W - 4, bh = 10;
        spr.drawRect(bx, y + 12, bw, bh, COLOR_GREY_DARK);
        if (rssi > -127 && alert) {
            int pct = constrain(map(rssi, -95, -30, 4, 100), 4, 100);
            uint16_t c = pct > 70 ? COLOR_RED : pct > 40 ? COLOR_ORANGE : COLOR_YELLOW;
            spr.fillRect(bx + 1, y + 13, (bw - 2) * pct / 100, bh - 2, c);

            char buf[16];
            snprintf(buf, sizeof(buf), "%d dBm", rssi);
            spr.setTextDatum(TR_DATUM);
            spr.setTextColor(COLOR_WHITE, COLOR_BG);
            spr.drawString(buf, CONTENT_X + CONTENT_W - 2, y);
        } else {
            spr.setTextDatum(TR_DATUM);
            spr.setTextColor(COLOR_GREEN_DIM, COLOR_BG);
            spr.drawString("--", CONTENT_X + CONTENT_W - 2, y);
        }
    }

    void _footer() {
        int fy = SCREEN_HEIGHT - FOOTER_H;
        spr.fillRect(0, fy, SCREEN_WIDTH, FOOTER_H, COLOR_BG);
        spr.drawFastHLine(0, fy, SCREEN_WIDTH, COLOR_GREEN_DARK);
        spr.setTextFont(FONT_TINY);
        spr.setTextDatum(ML_DATUM);
        spr.setTextColor(COLOR_GREEN_DIM, COLOR_BG);
        char buf[20];
        snprintf(buf, sizeof(buf), "W%lu B%lu",
                 (unsigned long)flok.wifi_hits, (unsigned long)flok.ble_hits);
        spr.drawString(buf, 4, fy + FOOTER_H / 2);
        spr.setTextDatum(MR_DATUM);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.drawString("BOOT: LIST", SCREEN_WIDTH - 4, fy + FOOTER_H / 2);
    }

    int _rssi_radius(int rssi, int R) {
        // Strong signal (close) => small radius (near center)
        int d = constrain(map(rssi, -30, -95, 8, R - 4), 8, R - 4);
        return d;
    }
};
