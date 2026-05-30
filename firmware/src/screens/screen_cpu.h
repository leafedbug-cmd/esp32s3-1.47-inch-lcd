#pragma once
// =============================================================================
// Screen 2: CPU + GPU + RAM + VRAM (consolidated system metrics — compact)
// =============================================================================

#include "screen_base.h"

class ScreenCPU : public ScreenBase {
public:
    const char* name()      const override { return ">_ SYSTEM LOAD"; }
    const char* index_str() const override { return "2/7"; }

    void draw() override {
        display_clear();
        draw_header(name(), index_str(), g_data.wifi_ok, g_data.api_ok);

        SystemData& s = g_data.system;
        char buf[32];
        int y = CONTENT_Y + 4;

        // ====  CPU  ========================================================
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("CPU", COL1_X, y);

        uint16_t cpu_col = s.cpu_pct >= 90 ? COLOR_RED
                         : s.cpu_pct >= 75 ? COLOR_ORANGE
                         : COLOR_GREEN;
        snprintf(buf, sizeof(buf), "%d%%", s.cpu_pct);
        spr.setTextFont(FONT_MEDIUM);
        spr.setTextColor(cpu_col, COLOR_BG);
        spr.setTextDatum(MC_DATUM);
        spr.drawString(buf, COL1_X + 40, y + 8);

        // Temp on right
        if (s.cpu_temp > 0) {
            uint16_t tc = s.cpu_temp >= 85 ? COLOR_RED
                        : s.cpu_temp >= 70 ? COLOR_ORANGE
                        : COLOR_CYAN_DIM;
            snprintf(buf, sizeof(buf), "%.0f°C", s.cpu_temp);
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(tc, COLOR_BG);
            spr.setTextDatum(TR_DATUM);
            spr.drawString(buf, SCREEN_WIDTH - 4, y + 8);
        }

        y += 26;

        // CPU bar (compact)
        draw_full_bar(COL1_X, y, CONTENT_W, s.cpu_pct, COLOR_GREEN);
        y += BAR_H + 4;

        // ====  RAM  ========================================================
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("RAM", COL1_X, y);

        uint16_t ram_col = s.ram_pct >= 90 ? COLOR_RED
                         : s.ram_pct >= 75 ? COLOR_ORANGE
                         : COLOR_CYAN;
        snprintf(buf, sizeof(buf), "%d%%", s.ram_pct);
        spr.setTextFont(FONT_MEDIUM);
        spr.setTextColor(ram_col, COLOR_BG);
        spr.setTextDatum(MC_DATUM);
        spr.drawString(buf, COL1_X + 40, y + 8);

        y += 26;

        draw_full_bar(COL1_X, y, CONTENT_W, s.ram_pct, COLOR_CYAN);
        y += BAR_H + 4;

        // ====  GPU  ========================================================
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("GPU", COL1_X, y);

        uint16_t gpu_col = s.gpu_pct >= 90 ? COLOR_RED
                         : s.gpu_pct >= 75 ? COLOR_ORANGE
                         : COLOR_PURPLE;
        snprintf(buf, sizeof(buf), "%d%%", s.gpu_pct);
        spr.setTextFont(FONT_MEDIUM);
        spr.setTextColor(gpu_col, COLOR_BG);
        spr.setTextDatum(MC_DATUM);
        spr.drawString(buf, COL1_X + 40, y + 8);

        // GPU Temp on right
        if (s.gpu_temp > 0) {
            uint16_t gt = s.gpu_temp >= 85 ? COLOR_RED
                        : s.gpu_temp >= 70 ? COLOR_ORANGE
                        : COLOR_PURPLE_DIM;
            snprintf(buf, sizeof(buf), "%.0f°C", s.gpu_temp);
            spr.setTextFont(FONT_TINY);
            spr.setTextColor(gt, COLOR_BG);
            spr.setTextDatum(TR_DATUM);
            spr.drawString(buf, SCREEN_WIDTH - 4, y + 8);
        }

        y += 26;

        draw_full_bar(COL1_X, y, CONTENT_W, s.gpu_pct, COLOR_PURPLE);
        y += BAR_H + 4;

        // ====  VRAM  =======================================================
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("VRAM", COL1_X, y);

        uint16_t vram_col = s.vram_pct >= 90 ? COLOR_RED
                          : s.vram_pct >= 75 ? COLOR_ORANGE
                          : COLOR_YELLOW;
        snprintf(buf, sizeof(buf), "%d%%", s.vram_pct);
        spr.setTextFont(FONT_MEDIUM);
        spr.setTextColor(vram_col, COLOR_BG);
        spr.setTextDatum(MC_DATUM);
        spr.drawString(buf, COL1_X + 40, y + 8);

        y += 26;

        draw_full_bar(COL1_X, y, CONTENT_W, s.vram_pct, COLOR_YELLOW);
        y += BAR_H + 6;

        // ====  DISK  =======================================================
        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
        spr.setTextDatum(TL_DATUM);
        spr.drawString("DISK", COL1_X, y);

        uint16_t disk_col = s.disk_pct >= 90 ? COLOR_RED
                          : s.disk_pct >= 75 ? COLOR_ORANGE
                          : COLOR_GREY;
        snprintf(buf, sizeof(buf), "%d%%", s.disk_pct);
        spr.setTextFont(FONT_MEDIUM);
        spr.setTextColor(disk_col, COLOR_BG);
        spr.setTextDatum(MC_DATUM);
        spr.drawString(buf, COL1_X + 40, y + 8);

        y += 26;

        draw_full_bar(COL1_X, y, CONTENT_W, s.disk_pct, COLOR_GREY);

        draw_footer("SYSTEM METRICS", true);
        display_flush();
    }
};
