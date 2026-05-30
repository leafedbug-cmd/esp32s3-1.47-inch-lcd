// =============================================================================
// Blip Sniffer — Standalone WiFi + BLE Scanner
// Waveshare ESP32-S3-LCD-1.47 | 172x320 Portrait
// Boot button: cycle through WiFi list → BLE list → Signal analyzer
// =============================================================================

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <WiFi.h>

#include "config.h"
#include "data/data_store.h"
#include "display/display_mgr.h"
#include "led/led_mgr.h"
#include "sniffer/sniffer_mgr.h"
#include "screens/sniffer_screen_wifi.h"
#include "screens/sniffer_screen_ble.h"
#include "screens/sniffer_screen_signal.h"

#define BOOT_BUTTON_PIN         0
#define BOOT_BUTTON_DEBOUNCE_MS 50
#define NUM_SNIFFER_SCREENS     3

// Required globals
TFT_eSPI    tft;
TFT_eSprite spr = TFT_eSprite(&tft);
DataStore   g_data;   // needed by led_mgr status mode

static LedMgr             led_mgr;
SnifferMgr                sniffer_mgr;

static SnifferWifiScreen  scr_wifi;
static SnifferBleScreen   scr_ble;
static SnifferSignalScreen scr_signal;

static int      current_screen      = 0;   // 0=WiFi, 1=BLE, 2=Signal
static uint32_t last_boot_press     = 0;
static bool     boot_button_pressed = false;

// ---------------------------------------------------------------------------
static void show_splash_step(const char* step_text, uint16_t col) {
    display_clear();
    spr.setTextFont(FONT_MEDIUM);
    spr.setTextColor(0xF800, COLOR_BG);
    spr.setTextDatum(MC_DATUM);
    spr.drawString(">_ SNIFFER", SCREEN_WIDTH / 2, 90);
    spr.setTextFont(FONT_TINY);
    spr.setTextColor(col, COLOR_BG);
    spr.drawString(step_text, SCREEN_WIDTH / 2, 120);
    display_flush();
}

static void check_boot_button() {
    bool pressed = (digitalRead(BOOT_BUTTON_PIN) == LOW);
    uint32_t now = millis();

    if (pressed && !boot_button_pressed && (now - last_boot_press) > BOOT_BUTTON_DEBOUNCE_MS) {
        boot_button_pressed = true;
        last_boot_press     = now;
        current_screen      = (current_screen + 1) % NUM_SNIFFER_SCREENS;
    } else if (!pressed) {
        boot_button_pressed = false;
    }
}

static void draw_current_screen() {
    switch (current_screen) {
        case 0: scr_wifi.draw();   break;
        case 1: scr_ble.draw();    break;
        case 2: scr_signal.draw(); break;
    }
}

// ---------------------------------------------------------------------------
void setup() {
    pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);

    display_init();
    led_mgr.begin();
    led_mgr.set_mode(12);  // scanner blue/teal sweep

    show_splash_step("INIT DISPLAY...", COLOR_GREY_DIM);
    delay(150);

    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    show_splash_step("INIT WIFI...", COLOR_CYAN_DIM);
    delay(100);

    show_splash_step("INIT BLE...", COLOR_PURPLE);
    sniffer_mgr.begin();
    sniffer_mgr.start();

    show_splash_step("SCANNING...", COLOR_GREEN);
    delay(500);
}

void loop() {
    led_mgr.tick();
    check_boot_button();

    sniffer_mgr.tick();

    if (sniffer_mgr.new_wifi) {
        sniffer_mgr.new_wifi = false;
        led_mgr.blink_wifi();
    }
    if (sniffer_mgr.new_ble) {
        sniffer_mgr.new_ble = false;
        led_mgr.blink_ble();
    }

    draw_current_screen();
    yield();
}

