#pragma once
// =============================================================================
// Screen 6: OpenClaw Operations (portrait 172x320)
// Status + tool + last task + scrolling log
// =============================================================================

#include "screen_base.h"

class ScreenOpenClaw : public ScreenBase {
public:
    const char* name()      const override { return ">_ OPENCLAW OPS"; }
    const char* index_str() const override { return "6/8"; }

    void on_enter() override {
        _scroll_y  = 0;
        _last_tick = millis();
    }

    void draw() override {
        display_clear();
        draw_header(name(), index_str(), g_data.wifi_ok, g_data.api_ok);

        OpenClawData& oc = g_data.openclaw;
        char buf[64];

        int y = CONTENT_Y + 6;

        // ---- Status row ----
        draw_status_dot(COL1_X, y, oc.running ? "RUNNING" : "IDLE", oc.running);

        // Agents + Tasks on the right
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TR_DATUM);
        snprintf(buf, sizeof(buf), "AGT:%d  TSK:%d  Q:%d",
                 oc.agents, oc.tasks, oc.queue_len);
        spr.drawString(buf, SCREEN_WIDTH - 4, y);

        y += 16;

        // ---- Current tool — big ----
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("CURRENT TOOL", COL1_X, y);
        y += 10;

        spr.setTextFont(FONT_SMALL);
        spr.setTextColor(COLOR_CYAN, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        char tool_buf[22];
        strncpy(tool_buf, oc.current_tool, 21);
        tool_buf[21] = '\0';
        spr.drawString(tool_buf, COL1_X, y);

        if (oc.running && blink_state()) {
            int tw = spr.textWidth(tool_buf);
            spr.setTextColor(COLOR_GREEN, COLOR_BG);
            spr.drawString("|", COL1_X + tw + 2, y);
        }

        y += 22;

        // ---- Last task ----
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("LAST TASK", COL1_X, y);
        y += 10;

        spr.setTextColor(COLOR_ORANGE_DIM, COLOR_BG);
        char task_buf[28];
        strncpy(task_buf, oc.last_task, 27);
        task_buf[27] = '\0';
        spr.drawString(task_buf, COL1_X, y);

        y += 14;
        draw_divider(y);
        y += 4;

        // ---- Scrolling log terminal ----
        int footer_y = SCREEN_HEIGHT - FOOTER_H;
        int lw = CONTENT_W;
        int lh = footer_y - y - 2;

        spr.fillRect(COL1_X, y, lw, lh, COLOR_BG_PANEL);
        spr.drawRect(COL1_X, y, lw, lh, COLOR_GREEN_DARK);

        uint32_t now = millis();
        if (now - _last_tick >= 60) {
            _scroll_y = (_scroll_y + SCROLL_SPEED_PX) % 10;
            _last_tick = now;
        }

        int clip_top    = y + 1;
        int clip_bottom = y + lh - 1;

        spr.setTextFont(FONT_TINY);
        spr.setTextDatum(TL_DATUM);

        for (int i = 0; i < 4; i++) {
            int line_y = y + 2 + i * 10 - _scroll_y;
            if (line_y >= clip_top && line_y + 8 <= clip_bottom) {
                spr.setTextColor(i == 3 ? COLOR_GREEN : COLOR_GREEN_DARK, COLOR_BG_PANEL);
                snprintf(buf, sizeof(buf), "> %s", oc.log_lines[i]);
                buf[27] = '\0';
                spr.drawString(buf, COL1_X + 2, line_y);
            }
        }
        int prompt_y = y + 2 + 4 * 10 - _scroll_y;
        if (prompt_y >= clip_top && prompt_y + 8 <= clip_bottom) {
            spr.setTextColor(COLOR_GREEN, COLOR_BG_PANEL);
            spr.drawString(blink_state() ? "> _" : ">", COL1_X + 2, prompt_y);
        }

        draw_footer("OPENCLAW AI ENGINE", true);
        display_flush();
    }

private:
    int      _scroll_y  = 0;
    uint32_t _last_tick = 0;
};
