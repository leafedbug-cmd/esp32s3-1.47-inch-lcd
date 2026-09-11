#pragma once
// =============================================================================
// Screen 1: Blip AI Status (portrait 172x320)
// =============================================================================

#include "screen_base.h"

class ScreenBlip : public ScreenBase {
public:
    const char* name()      const override { return ">_ BLIP STATUS"; }
    const char* index_str() const override { return "1/8"; }

    void on_enter() override { _pulse_t = millis(); }

    void draw() override {
        display_clear();
        draw_header(name(), index_str(), g_data.wifi_ok, g_data.api_ok);

        BlipData& b = g_data.blip;
        bool online = b.online;
        char buf[48];

        int y = CONTENT_Y + 8;

        // ---- Pulsing status circle + big ONLINE/OFFLINE ----
        uint32_t elapsed  = millis() - _pulse_t;
        int pulse_r = 8 + (int)(3.0f * sinf((float)elapsed / (PULSE_PERIOD_MS / 6.2832f)));
        uint16_t pulse_col = online ? COLOR_GREEN : COLOR_RED;
        spr.fillCircle(18, y + pulse_r + 4, pulse_r, pulse_col);
        spr.drawCircle(18, y + pulse_r + 4, pulse_r + 3, pulse_col);

        spr.setTextFont(FONT_MEDIUM);
        spr.setTextColor(online ? COLOR_GREEN : COLOR_RED, COLOR_BG);
        spr.setTextDatum(ML_DATUM);
        spr.drawString(online ? "ONLINE" : "OFFLINE", 38, y + 12);

        y += 34;

        // Agent status
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_CYAN_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString(b.agent_status, COL1_X, y);

        y += 16;
        draw_divider(y);
        y += 8;

        // ---- Model ----
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.drawString("MODEL", COL1_X, y);
        y += 10;
        spr.setTextFont(FONT_SMALL);
        spr.setTextColor(COLOR_ORANGE, COLOR_BG);
        spr.setTextDatum(MC_DATUM);
        spr.drawString(b.model, SCREEN_WIDTH / 2, y + 8);

        y += 24;
        draw_divider(y);
        y += 8;

        // ---- Metrics 2-col: TPM | LATENCY ----
        // TPM (left)
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("TOKENS/MIN", COL1_X, y);
        snprintf(buf, sizeof(buf), "%d", b.tpm);
        spr.setTextFont(FONT_MEDIUM);
        spr.setTextColor(COLOR_GREEN, COLOR_BG);
        spr.setTextDatum(MC_DATUM);
        spr.drawString(buf, COL1_X + COL_W / 2, y + 22);

        // Latency (right)
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("LATENCY", COL2_X, y);
        snprintf(buf, sizeof(buf), "%d ms", b.latency_ms);
        spr.setTextFont(FONT_SMALL);
        spr.setTextColor(COLOR_CYAN, COLOR_BG);
        spr.setTextDatum(MC_DATUM);
        spr.drawString(buf, COL2_X + COL_W / 2, y + 24);

        y += 48;
        draw_divider(y);
        y += 8;

        // ---- Convos + uptime 2-col ----
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("CONVOS", COL1_X, y);
        snprintf(buf, sizeof(buf), "%d", b.conversations);
        spr.setTextFont(FONT_MEDIUM);
        spr.setTextColor(COLOR_ORANGE, COLOR_BG);
        spr.setTextDatum(MC_DATUM);
        spr.drawString(buf, COL1_X + COL_W / 2, y + 22);

        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("UPTIME", COL2_X, y);
        spr.setTextFont(FONT_SMALL);
        spr.setTextColor(COLOR_CYAN_DIM, COLOR_BG);
        spr.setTextDatum(MC_DATUM);
        spr.drawString(b.uptime, COL2_X + COL_W / 2, y + 24);

        y += 48;
        draw_divider(y);
        y += 8;

        // ---- Memory bar ----
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("AI MEMORY", COL1_X, y);
        y += 12;
        draw_full_bar(COL1_X, y, CONTENT_W, b.mem_pct, COLOR_PURPLE);

        y += BAR_H + 10;
        if (blink_state()) {
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(COLOR_GREEN, COLOR_BG);
            spr.setTextDatum(TL_DATUM);
            spr.drawString("_", COL1_X, y);
        }

        // Footer with last-update age
        snprintf(buf, sizeof(buf), "UPD: %lus AGO",
                 (millis() - g_data.last_update) / 1000);
        draw_footer(buf, true);

        display_flush();
    }

private:
    uint32_t _pulse_t = 0;
};

