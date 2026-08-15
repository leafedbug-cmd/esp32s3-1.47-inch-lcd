#pragma once
// =============================================================================
// FLOK Detector - full-screen alert
// Takes over the whole display (any screen, any time) on a confirmed hit —
// the small radar blips are easy to miss on a 1.47" panel at a glance, this
// isn't.
// =============================================================================
#include "../display/display_mgr.h"
#include "../flock/flock_detector.h"

extern FlockDetector flok;

class FlockAlertScreen {
public:
    void draw() {
        bool flash = (millis() / 350) & 1;
        uint16_t bg = flash ? COLOR_RED : COLOR_BG;
        uint16_t fg = flash ? COLOR_WHITE : COLOR_RED;

        spr.fillSprite(bg);
        spr.setTextDatum(MC_DATUM);
        spr.setTextColor(fg, bg);

        spr.setTextFont(FONT_MEDIUM);
        spr.setTextSize(2);
        spr.drawString("FLOCK", SCREEN_WIDTH / 2, 108);
        spr.setTextSize(1);
        spr.drawString("DETECTED", SCREEN_WIDTH / 2, 160);

        char buf[32];
        snprintf(buf, sizeof(buf), "%d device(s)", flok.active_count());
        spr.setTextFont(FONT_SMALL);
        spr.drawString(buf, SCREEN_WIDTH / 2, 196);

        int rssi = flok.nearest_rssi();
        if (rssi > -127) {
            snprintf(buf, sizeof(buf), "%d dBm", rssi);
            spr.setTextFont(FONT_TINY);
            spr.drawString(buf, SCREEN_WIDTH / 2, 218);
        }

        spr.setTextFont(FONT_TINY);
        spr.setTextColor(fg, bg);
        spr.drawString("BOOT for details", SCREEN_WIDTH / 2, SCREEN_HEIGHT - 12);

        display_flush();
    }
};
