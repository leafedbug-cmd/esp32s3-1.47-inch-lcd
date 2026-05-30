// =============================================================================
// Blip Terminal - Main Entry Point
// Waveshare ESP32-S3-LCD-1.47 | 172x320 Portrait
// Cyberpunk dashboard for Blip AI / BuggedLab ecosystem
// =============================================================================

#include <Arduino.h>
#include <TFT_eSPI.h>

#include "config.h"
#include "data/data_store.h"
#include "display/display_mgr.h"
#include "net/wifi_mgr.h"
#include "net/api_client.h"
#include "led/led_mgr.h"
#include "screens/screen_base.h"
#include "screens/screen_blip.h"
#include "screens/screen_cpu.h"
#include "screens/screen_internet.h"
#include "screens/screen_discord.h"
#include "screens/screen_openclaw.h"
#include "screens/screen_oclogs.h"
#include "screens/screen_network.h"
#include "input/touch_mgr.h"
#include "sniffer/sniffer_mgr.h"
#include "screens/screen_sniffer.h"

// Boot button on GPIO 0
#define BOOT_BUTTON_PIN         0
#define BOOT_BUTTON_DEBOUNCE_MS 50
#define BOOT_BUTTON_LONG_MS     1500   // hold ≥1.5 s → toggle sniffer mode

// -----------------------------------------------------------------------------
// Globals
// -----------------------------------------------------------------------------
TFT_eSPI  tft;
TFT_eSprite spr = TFT_eSprite(&tft);

DataStore g_data;

static WiFiMgr    wifi_mgr;
static ApiClient  api_client;
static TouchMgr   touch_mgr;
static LedMgr     led_mgr;
SnifferMgr        sniffer_mgr;   // also extern'd in screen_sniffer.h

// 7-screen rotation
static ScreenBlip     scr_blip;
static ScreenCPU      scr_cpu;
static ScreenInternet scr_internet;
static ScreenDiscord  scr_discord;
static ScreenOpenClaw scr_openclaw;
static ScreenOCLogs   scr_oclogs;
static ScreenNetwork  scr_network;
static ScreenSniffer  scr_sniffer;  // overlay — not in normal rotation

static ScreenBase* screens[SCREEN_COUNT] = {
    &scr_blip,
    &scr_cpu,
    &scr_internet,
    &scr_discord,
    &scr_openclaw,
    &scr_oclogs,
    &scr_network,
};

static int      current_screen      = 0;
static bool     auto_rotate         = true;
static uint32_t last_rotate         = 0;
static uint32_t last_fetch          = 0;
static uint32_t last_clock          = 0;
static uint32_t last_boot_press     = 0;
static bool     boot_button_pressed = false;
static uint32_t boot_hold_start     = 0;
static bool     boot_long_fired     = false;
static bool     sniffer_mode        = false;

// Forward declarations
static uint8_t get_led_mode_for_screen(int screen_idx);
static void    switch_screen(int idx);
static void    boot_splash();

// -----------------------------------------------------------------------------
// Boot splash screen
// -----------------------------------------------------------------------------
static void boot_splash() {
    display_clear();

    spr.setTextFont(FONT_MEDIUM);
    spr.setTextColor(COLOR_GREEN, COLOR_BG);
    spr.setTextDatum(MC_DATUM);
    spr.drawString("BLIP TERMINAL", SCREEN_WIDTH / 2, 80);

    spr.setTextFont(FONT_TINY);
    spr.setTextColor(COLOR_GREEN_DIM, COLOR_BG);
    spr.drawString("v" BLIP_TERMINAL_VERSION " | BUGGEDLAB.COM", SCREEN_WIDTH / 2, 104);

    spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
    spr.drawString("ESP32-S3 | 172x320 | TFT_eSPI", SCREEN_WIDTH / 2, 116);

    // Animated progress bar
    for (int i = 0; i <= 100; i += 2) {
        int bw = (SCREEN_WIDTH - 60) * i / 100;
        spr.fillRect(30, 140, SCREEN_WIDTH - 60, 12, COLOR_BG_PANEL);
        spr.drawRect(30, 140, SCREEN_WIDTH - 60, 12, COLOR_GREEN_DARK);
        spr.fillRect(31, 141, bw, 10, COLOR_GREEN);

        spr.setTextFont(FONT_TINY);
        spr.setTextColor(COLOR_GREEN_DIM, COLOR_BG);
        spr.setTextDatum(MC_DATUM);

        char pct_buf[8];
        snprintf(pct_buf, sizeof(pct_buf), "%d%%", i);
        spr.drawString(pct_buf, SCREEN_WIDTH / 2, 160);

        // Status messages
        if (i < 30) {
            spr.setTextColor(COLOR_GREY_DIM, COLOR_BG);
            spr.drawString("INIT DISPLAY...", SCREEN_WIDTH / 2, 176);
        } else if (i < 60) {
            spr.drawString("CONNECTING WIFI...", SCREEN_WIDTH / 2, 176);
        } else if (i < 90) {
            spr.drawString("FETCHING STATUS...", SCREEN_WIDTH / 2, 176);
        } else {
            spr.setTextColor(COLOR_GREEN, COLOR_BG);
            spr.drawString("READY", SCREEN_WIDTH / 2, 176);
        }

        display_flush();
        delay(20);
    }
    delay(400);
}

// -----------------------------------------------------------------------------
// Boot button handler — short press: pause/resume · long press: sniffer toggle
// -----------------------------------------------------------------------------
static void check_boot_button() {
    bool held = (digitalRead(BOOT_BUTTON_PIN) == LOW);  // active-low
    uint32_t now = millis();

    if (held) {
        if (!boot_button_pressed) {
            // Fresh press — debounce guard
            if ((now - last_boot_press) > BOOT_BUTTON_DEBOUNCE_MS) {
                boot_button_pressed = true;
                boot_hold_start     = now;
                boot_long_fired     = false;
                last_boot_press     = now;
            }
        } else {
            // Button is still held — check for long-press threshold
            if (!boot_long_fired && (now - boot_hold_start) >= BOOT_BUTTON_LONG_MS) {
                boot_long_fired = true;

                // Long-press: toggle sniffer mode
                sniffer_mode = !sniffer_mode;
                if (sniffer_mode) {
                    sniffer_mgr.start();
                    led_mgr.set_mode(12);  // scanner mode
                    Serial.println("[BOOT] Entering sniffer mode");
                } else {
                    sniffer_mgr.stop();
                    boot_splash();
                    led_mgr.set_mode(get_led_mode_for_screen(current_screen));
                    Serial.println("[BOOT] Exiting sniffer mode");
                }
            }
        }
    } else {
        // Released
        if (boot_button_pressed && !boot_long_fired) {
            // Short press: toggle auto-rotate (only when not in sniffer mode)
            if (!sniffer_mode) {
                auto_rotate = !auto_rotate;
                led_mgr.set_mode(auto_rotate
                    ? get_led_mode_for_screen(current_screen)
                    : 11);  // police flash = paused
                Serial.printf("[BOOT] auto-rotate %s\n", auto_rotate ? "ON" : "OFF");
            }
        }
        boot_button_pressed = false;
        boot_long_fired     = false;
    }
}

// =============================================================================
// LED mode mapping for each screen
// =============================================================================
static uint8_t get_led_mode_for_screen(int screen_idx) {
    // Map each screen to a unique LED mode
    switch (screen_idx) {
        case 0: return 9;   // Screen 1 (Blip) → cyberpunk
        case 1: return 1;   // Screen 2 (CPU/GPU/RAM/VRAM) → breathe green
        case 2: return 2;   // Screen 3 (Internet) → breathe cyan
        case 3: return 4;   // Screen 4 (Discord) → breathe orange
        case 4: return 3;   // Screen 5 (OpenClaw) → breathe purple
        case 5: return 5;   // Screen 6 (OC Logs) → disco
        case 6: return 10;  // Screen 7 (Network Scan) → ocean
        default: return 0;
    }
}

// =============================================================================
// Switch to a screen index and update LED mode
// =============================================================================
static void switch_screen(int idx) {
    screens[current_screen]->on_exit();
    current_screen = (idx + SCREEN_COUNT) % SCREEN_COUNT;
    screens[current_screen]->on_enter();
    last_rotate = millis();

    // Set LED mode for this screen
    uint8_t led_mode = get_led_mode_for_screen(current_screen);
    led_mgr.set_mode(led_mode);

    Serial.printf("[SCREEN] switched to screen %d, LED mode %d\n", current_screen, led_mode);
}

// -----------------------------------------------------------------------------
// setup
// -----------------------------------------------------------------------------
void setup() {
    Serial.begin(115200);
    Serial.println("[BLIP] Boot start");

    // Boot button (GPIO 0, active-low)
    pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);

    // Display
    display_init();
    boot_splash();

    // RGB LED
    led_mgr.begin();

    // Sniffer (lazy BLE init — just allocates mutex here)
    sniffer_mgr.begin();

    // WiFi
    wifi_mgr.begin();

    // Initial data fetch
    api_client.fetch();

    // Touch controller (no-op when TOUCH_ENABLED=0)
    touch_mgr.begin();

    // Enter first screen
    screens[current_screen]->on_enter();
    last_rotate = millis();
    last_fetch  = millis();

    Serial.println("[BLIP] Boot complete");
}

// -----------------------------------------------------------------------------
// loop
// -----------------------------------------------------------------------------
void loop() {
    uint32_t now = millis();
    g_data.uptime_ms = now;

    // RGB LED tick
    led_mgr.tick();

    // WiFi health check
    wifi_mgr.tick();

    // Boot button check (pause/resume auto-rotate, long-press sniffer)
    check_boot_button();

    // ---- Sniffer mode takes over the entire loop ----
    if (sniffer_mode) {
        sniffer_mgr.tick();
        if (sniffer_mgr.new_wifi) {
            sniffer_mgr.new_wifi = false;
            led_mgr.blink_wifi();
        }
        if (sniffer_mgr.new_ble) {
            sniffer_mgr.new_ble = false;
            led_mgr.blink_ble();
        }
        scr_sniffer.draw();
        yield();
        return;
    }
    // -------------------------------------------------

    // Touch input
    {
        TouchEvent te;
        if (touch_mgr.poll(te)) {
            switch (te.gesture) {
                case GESTURE_SINGLE_TAP:
                case GESTURE_SWIPE_LEFT:
                    // Advance to next screen; pause auto-rotate for one cycle
                    switch_screen(current_screen + 1);
                    last_rotate = millis();
                    break;
                case GESTURE_SWIPE_RIGHT:
                    // Go to previous screen
                    switch_screen(current_screen - 1);
                    last_rotate = millis();
                    break;
                case GESTURE_LONG_PRESS:
                    // Toggle auto-rotate
                    auto_rotate = !auto_rotate;
                    Serial.printf("[TOUCH] auto-rotate %s\n", auto_rotate ? "ON" : "OFF");
                    break;
                case GESTURE_DOUBLE_TAP:
                    // Return to first screen
                    switch_screen(0);
                    break;
                default:
                    break;
            }
        }
    }

    // Periodic API fetch
    if (now - last_fetch >= FETCH_INTERVAL) {
        last_fetch = now;
        api_client.fetch();
    }

    // Auto screen rotation
    if (auto_rotate && now - last_rotate >= AUTO_ROTATE_INTERVAL) {
        switch_screen(current_screen + 1);
    }

    // Draw current screen
    screens[current_screen]->draw();

    // Small yield to prevent watchdog trips during heavy drawing
    yield();
}
