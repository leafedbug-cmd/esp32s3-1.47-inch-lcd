#pragma once
// =============================================================================
// Screen 7: OpenClaw Full-Screen Log Terminal
// Scrolling log with larger font for readability
// =============================================================================

#include "screen_base.h"

class ScreenOCLogs : public ScreenBase {
public:
    const char* name()      const override { return ">_ OC LOG"; }
    const char* index_str() const override { return "7/8"; }

    void on_enter() override {
        _scroll_y  = 0;
        _last_tick = millis();
    }

    void draw() override {
        display_clear();
        draw_header(name(), index_str(), g_data.wifi_ok, g_data.api_ok);

        OpenClawData& oc = g_data.openclaw;
        char buf[80];

        // Last task line at top
        int y = CONTENT_Y + 4;
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("LAST TASK:", COL1_X, y);
        y += 10;
        spr.setTextColor(COLOR_ORANGE, COLOR_BG);
        // Truncate last_task to fit screen width
        char task_buf[28];
        strncpy(task_buf, oc.last_task, 27);
        task_buf[27] = '\0';
        spr.drawString(task_buf, COL1_X, y);
        y += 12;

        // Tool on second line
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.drawString("TOOL:", COL1_X, y);
        spr.setTextColor(COLOR_CYAN, COLOR_BG);
        char tool_buf[22];
        strncpy(tool_buf, oc.current_tool, 21);
        tool_buf[21] = '\0';
        spr.drawString(tool_buf, COL1_X + 34, y);
        y += 14;

        draw_divider(y);
        y += 4;

        // Full-height log terminal box
        int footer_y = SCREEN_HEIGHT - FOOTER_H;
        int lx  = COL1_X;
        int lw  = CONTENT_W;
        int lh  = footer_y - y - 2;

        spr.fillRect(lx, y, lw, lh, COLOR_BG_PANEL);
        spr.drawRect(lx, y, lw, lh, COLOR_GREEN_DARK);

        // Scrolling: advance 1px every 60ms
        uint32_t now = millis();
        if (now - _last_tick >= 60) {
            _scroll_y = (_scroll_y + SCROLL_SPEED_PX) % 10;
            _last_tick = now;
        }

        // Draw 4 log lines using FONT_TINY
        int clip_top    = y + 1;
        int clip_bottom = y + lh - 1;
        int line_h      = 10;

        spr.setTextFont(FONT_TINY);
        spr.setTextDatum(TL_DATUM);

        for (int i = 0; i < 4; i++) {
            int line_y = y + 2 + i * line_h - _scroll_y;
            if (line_y >= clip_top && line_y + 8 <= clip_bottom) {
                spr.setTextColor(i == 3 ? COLOR_GREEN : COLOR_GREEN_DARK, COLOR_BG_PANEL);
                snprintf(buf, sizeof(buf), "> %s", oc.log_lines[i]);
                buf[27] = '\0';  // truncate to fit portrait width
                spr.drawString(buf, lx + 2, line_y);
            }
        }

        // Blinking prompt
        int prompt_y = y + 2 + 4 * line_h - _scroll_y;
        if (prompt_y >= clip_top && prompt_y + 8 <= clip_bottom) {
            spr.setTextColor(COLOR_GREEN, COLOR_BG_PANEL);
            spr.drawString(blink_state() ? "> _" : ">", lx + 2, prompt_y);
        }

        draw_footer("OPENCLAW AI LOG", true);
        display_flush();
    }

private:
    int      _scroll_y  = 0;
    uint32_t _last_tick = 0;
};
