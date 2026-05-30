// =============================================================================
// Blip Sniffer — Standalone WiFi + BLE Scanner
// Waveshare ESP32-S3-LCD-1.47 | 172x320 Portrait
// Boot button: press to clear device list and restart scan
// =============================================================================

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <WiFi.h>

#include "config.h"
#include "data/data_store.h"
#include "display/display_mgr.h"
#include "led/led_mgr.h"
#include "sniffer/sniffer_mgr.h"
#include "screens/screen_base.h"
#include "screens/screen_sniffer.h"

#define BOOT_BUTTON_PIN         0
#define BOOT_BUTTON_DEBOUNCE_MS 50

// required globals
TFT_eSPI    tft;
TFT_eSprite spr = TFT_eSprite(&tft);
DataStore   g_data;                   // needed by led_mgr status mode

static LedMgr        led_mgr;
SnifferMgr           sniffer_mgr;
static ScreenSniffer scr_sniffer;

static uint32_t last_boot_press     = 0;
static bool     boot_button_pressed = false;

// ---------------------------------------------------------------------------
static void splash() {
    display_clear();
    spr.setTextFont(FONT_MEDIUM);
    spr.setTextColor(0xF800, COLOR_BG);   // red
    spr.setTextDatum(MC_DATUM);
    spr.drawString(">_ SNIFFER", SCREEN_WIDTH / 2, 100);
    spr.setTextFont(FONT_TINY);
    spr.setTextColor(0xFB00, COLOR_BG);
    spr.drawString("SCANNING...", SCREEN_WIDTH / 2, 126);
    spr.setTextColor(COLOR_GREY_DARK, COLOR_BG);
    spr.drawString("PRESS BOOT TO RESET SCAN", SCREEN_WIDTH / 2, 180);
    display_flush();
    delay(800);
}

static void check_boot_button() {
    bool pressed = (digitalRead(BOOT_BUTTON_PIN) == LOW);
    uint32_t now = millis();

    if (pressed && !boot_button_pressed && (now - last_boot_press) > BOOT_BUTTON_DEBOUNCE_MS) {
        boot_button_pressed = true;
        last_boot_press = now;

        // Reset: stop, clear counts, restart
        sniffer_mgr.stop();
        delay(100);
        sniffer_mgr.start();
        Serial.println("[BOOT] Scan reset");
    } else if (!pressed) {
        boot_button_pressed = false;
    }
}

// ---------------------------------------------------------------------------
void setup() {
    Serial.begin(115200);
    Serial.println("[SNIFFER] Boot");

    pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);

    display_init();
    led_mgr.begin();
    led_mgr.set_mode(12);  // scanner mode

    // WiFi STA mode (no connection needed — just enables scanning)
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    delay(100);

    sniffer_mgr.begin();
    sniffer_mgr.start();

    splash();
    Serial.println("[SNIFFER] Running");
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

    scr_sniffer.draw();
    yield();
}
