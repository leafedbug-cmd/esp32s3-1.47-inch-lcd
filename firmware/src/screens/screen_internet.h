#pragma once
// =============================================================================
// Screen 4: Internet Status (portrait 172x320, bigger text)
// =============================================================================

#include "screen_base.h"

class ScreenInternet : public ScreenBase {
public:
    const char* name()      const override { return ">_ INTERNET"; }
    const char* index_str() const override { return "4/8"; }

    void draw() override {
        display_clear();
        draw_header(name(), index_str(), g_data.wifi_ok, g_data.api_ok);

        InternetData& d = g_data.internet;
        char buf[48];

        int y = CONTENT_Y + 6;

        // ---- Weather ----
        spr.setTextFont(FONT_SMALL);
        spr.setTextColor(COLOR_ORANGE, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString(d.weather, COL1_X, y);

        spr.setTextFont(FONT_SMALL);
        spr.setTextColor(COLOR_YELLOW, COLOR_BG);
        spr.setTextDatum(TR_DATUM);
        spr.drawString(d.weather_icon, SCREEN_WIDTH - 4, y);

        y += 22;
        draw_divider(y);
        y += 10;

        // ---- External IP ----
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("EXT IP", COL1_X, y);
        y += 10;
        spr.setTextFont(FONT_SMALL);
        spr.setTextColor(COLOR_CYAN, COLOR_BG);
        spr.drawString(d.external_ip, COL1_X, y);

        y += 24;
        draw_divider(y);
        y += 10;

        // ---- Ping — big colour-coded ----
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("PING LATENCY", COL1_X, y);
        y += 10;

        uint16_t ping_col = d.latency_ms > 200 ? COLOR_RED
                          : d.latency_ms > 80  ? COLOR_ORANGE
                          : COLOR_GREEN;
        snprintf(buf, sizeof(buf), "%d ms", d.latency_ms);
        spr.setTextFont(FONT_MEDIUM);
        spr.setTextColor(ping_col, COLOR_BG);
        spr.setTextDatum(MC_DATUM);
        spr.drawString(buf, SCREEN_WIDTH / 2, y + 13);

        y += 36;
        draw_divider(y);
        y += 10;

        // ---- Download speed ----
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("DOWNLOAD", COL1_X, y);
        y += 10;

        snprintf(buf, sizeof(buf), "%.1f Mb/s", d.dl_mbps);
        spr.setTextFont(FONT_MEDIUM);
        spr.setTextColor(COLOR_GREEN, COLOR_BG);
        spr.setTextDatum(MC_DATUM);
        spr.drawString(buf, SCREEN_WIDTH / 2, y + 13);

        y += 36;

        float max_speed = 1000.0f;
        int dl_pct = constrain((int)(d.dl_mbps / max_speed * 100.0f), 0, 100);
        draw_full_bar(COL1_X, y, CONTENT_W, dl_pct, COLOR_GREEN);

        y += BAR_H + 16;
        draw_divider(y);
        y += 10;

        // ---- Upload speed ----
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("UPLOAD", COL1_X, y);
        y += 10;

        snprintf(buf, sizeof(buf), "%.1f Mb/s", d.ul_mbps);
        spr.setTextFont(FONT_MEDIUM);
        spr.setTextColor(COLOR_CYAN_DIM, COLOR_BG);
        spr.setTextDatum(MC_DATUM);
        spr.drawString(buf, SCREEN_WIDTH / 2, y + 13);

        y += 36;
        int ul_pct = constrain((int)(d.ul_mbps / max_speed * 100.0f), 0, 100);
        draw_full_bar(COL1_X, y, CONTENT_W, ul_pct, COLOR_CYAN);

        draw_footer("NETWORK STATUS", true);
        display_flush();
    }
};
