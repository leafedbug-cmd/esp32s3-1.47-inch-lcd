#pragma once
// =============================================================================
// Screen 5: Discord Status (portrait 172x320, big readable numbers)
// =============================================================================

#include "screen_base.h"

class ScreenDiscord : public ScreenBase {
public:
    const char* name()      const override { return ">_ DISCORD"; }
    const char* index_str() const override { return "5/8"; }

    void draw() override {
        display_clear();
        draw_header(name(), index_str(), g_data.wifi_ok, g_data.api_ok);

        DiscordData& d = g_data.discord;
        char buf[32];

        int y = CONTENT_Y + 6;

        // ---- Connection status ----
        draw_status_dot(COL1_X, y, d.connected ? "CONNECTED" : "DISCONNECTED",
                        d.connected);

        y += 22;
        draw_divider(y);
        y += 10;

        // ---- MEMBERS — hero number ----
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(MC_DATUM);
        spr.drawString("MEMBERS", SCREEN_WIDTH / 2, y);
        y += 12;

        snprintf(buf, sizeof(buf), "%d", d.members);
        spr.setTextFont(FONT_LARGE);
        spr.setTextColor(COLOR_CYAN, COLOR_BG);
        spr.setTextDatum(MC_DATUM);
        spr.drawString(buf, SCREEN_WIDTH / 2, y + 28);

        y += 62;
        draw_divider(y);
        y += 10;

        // ---- ONLINE | MSG TODAY — 2-col ----
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(MC_DATUM);
        spr.drawString("ONLINE", COL1_X + COL_W / 2, y);
        spr.drawString("MSG TODAY", COL2_X + COL_W / 2, y);

        y += 12;

        snprintf(buf, sizeof(buf), "%d", d.online);
        spr.setTextFont(FONT_MEDIUM);
        spr.setTextColor(COLOR_GREEN, COLOR_BG);
        spr.setTextDatum(MC_DATUM);
        spr.drawString(buf, COL1_X + COL_W / 2, y + 14);

        snprintf(buf, sizeof(buf), "%d", d.msgs_today);
        spr.setTextColor(COLOR_ORANGE, COLOR_BG);
        spr.drawString(buf, COL2_X + COL_W / 2, y + 14);

        y += 40;
        draw_divider(y);
        y += 10;

        // ---- Voice ----
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("VOICE CHAT", COL1_X, y);
        y += 12;

        if (d.voice_users > 0) {
            snprintf(buf, sizeof(buf), "%d USER%s IN VC",
                     d.voice_users, d.voice_users == 1 ? "" : "S");
            spr.setTextColor(COLOR_GREEN, COLOR_BG);
            if (blink_state()) {
                spr.fillRect(COL1_X, y + 1, 4, 6, COLOR_GREEN);
                spr.fillRect(COL1_X + 6, y - 1, 4, 10, COLOR_GREEN);
                spr.fillRect(COL1_X + 12, y + 2, 4, 4, COLOR_GREEN);
            }
            spr.drawString(buf, COL1_X + 20, y);
        } else {
            spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
            spr.drawString("NO ACTIVE VOICE", COL1_X, y);
        }

        y += 18;

        // ---- Online % bar ----
        int online_pct = d.members > 0 ? (d.online * 100 / d.members) : 0;
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("ONLINE %", COL1_X, y);
        y += 10;
        draw_full_bar(COL1_X, y, CONTENT_W, online_pct, COLOR_GREEN);

        draw_footer("DISCORD MONITOR", true);
        display_flush();
    }
};
