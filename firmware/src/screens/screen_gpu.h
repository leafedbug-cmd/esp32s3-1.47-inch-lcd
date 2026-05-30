#pragma once
// =============================================================================
// Screen 3: GPU + VRAM + Disk Stats (portrait — big readable numbers)
// =============================================================================

#include "screen_base.h"

class ScreenGPU : public ScreenBase {
public:
    const char* name()      const override { return ">_ GPU / DISK"; }
    const char* index_str() const override { return "3/8"; }

    void draw() override {
        display_clear();
        draw_header(name(), index_str(), g_data.wifi_ok, g_data.api_ok);

        SystemData& s = g_data.system;
        char buf[32];

        // ====  GPU SECTION  ===============================================
        int y = CONTENT_Y + 4;

        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("GPU LOAD", COL1_X, y);

        if (s.gpu_temp > 0) {
            uint16_t tc = s.gpu_temp >= 85 ? COLOR_RED
                        : s.gpu_temp >= 70 ? COLOR_ORANGE
                        : COLOR_CYAN_DIM;
            snprintf(buf, sizeof(buf), "%.0f\xB0""C", s.gpu_temp);
            spr.setTextColor(tc, COLOR_BG);
            spr.setTextDatum(TR_DATUM);
            spr.drawString(buf, SCREEN_WIDTH - 4, y);
        }

        uint16_t gpu_col = s.gpu_pct >= 90 ? COLOR_RED
                         : s.gpu_pct >= 75 ? COLOR_ORANGE
                         : COLOR_ORANGE;
        snprintf(buf, sizeof(buf), "%d%%", s.gpu_pct);
        spr.setTextFont(FONT_LARGE);
        spr.setTextColor(gpu_col, COLOR_BG);
        spr.setTextDatum(MC_DATUM);
        spr.drawString(buf, SCREEN_WIDTH / 2, y + 36);

        y += 76;

        draw_full_bar(COL1_X, y, CONTENT_W, s.gpu_pct, COLOR_ORANGE);
        y += BAR_H + 6;

        float ordered[HISTORY_LEN];
        s.get_ordered(s.gpu_hist, ordered);
        draw_sparkline(COL1_X, y, SPARKLINE_W, SPARKLINE_H, ordered, HISTORY_LEN, COLOR_ORANGE);
        y += SPARKLINE_H + 10;

        // ====  DIVIDER  ===================================================
        draw_divider(y);
        y += 6;

        // ====  VRAM + DISK mini stats  ====================================
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("VRAM", COL1_X, y);
        spr.drawString("DISK", COL2_X, y);

        y += 10;

        // VRAM bar (half width)
        draw_full_bar(COL1_X, y, COL_W - 2, s.vram_pct, COLOR_CYAN);

        // DISK bar (half width)
        draw_full_bar(COL2_X, y, COL_W - 2, s.disk_pct, COLOR_PURPLE);

        y += BAR_H + 10;

        // Big vram/disk values side by side
        snprintf(buf, sizeof(buf), "%d%%", s.vram_pct);
        uint16_t vram_col = s.vram_pct >= 90 ? COLOR_RED
                          : s.vram_pct >= 75 ? COLOR_ORANGE
                          : COLOR_CYAN;
        spr.setTextFont(FONT_MEDIUM);
        spr.setTextColor(vram_col, COLOR_BG);
        spr.setTextDatum(MC_DATUM);
        spr.drawString(buf, COL1_X + COL_W / 2, y + 13);

        snprintf(buf, sizeof(buf), "%d%%", s.disk_pct);
        uint16_t disk_col = s.disk_pct >= 90 ? COLOR_RED
                          : s.disk_pct >= 75 ? COLOR_ORANGE
                          : COLOR_PURPLE;
        spr.setTextColor(disk_col, COLOR_BG);
        spr.drawString(buf, COL2_X + COL_W / 2, y + 13);

        y += 34;

        // Net speeds
        draw_divider(y);
        y += 6;

        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("NET DOWN", COL1_X, y);
        spr.drawString("NET UP", COL2_X, y);

        y += 10;
        snprintf(buf, sizeof(buf), "%.1f", s.net_down);
        spr.setTextFont(FONT_SMALL);
        spr.setTextColor(COLOR_GREEN, COLOR_BG);
        spr.setTextDatum(MC_DATUM);
        spr.drawString(buf, COL1_X + COL_W / 2, y + 8);

        snprintf(buf, sizeof(buf), "%.1f", s.net_up);
        spr.setTextColor(COLOR_CYAN_DIM, COLOR_BG);
        spr.drawString(buf, COL2_X + COL_W / 2, y + 8);

        y += 24;
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
        spr.setTextDatum(MC_DATUM);
        spr.drawString("Mb/s", COL1_X + COL_W / 2, y);
        spr.drawString("Mb/s", COL2_X + COL_W / 2, y);

        draw_footer("SYSTEM TELEMETRY", true);
        display_flush();
    }
};
