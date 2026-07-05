// =============================================================================
// Blip Sniffer — Standalone WiFi + BLE Scanner
// Waveshare ESP32-S3-LCD-1.47 | 172x320 Portrait
// Boot button: cycle through WiFi list → BLE list → Signal analyzer
// =============================================================================

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <WiFi.h>
#include <SD_MMC.h>
#include <FS.h>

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

#define SD_CLK_PIN 14
#define SD_CMD_PIN 15
#define SD_D0_PIN 16
#define SD_D1_PIN 18
#define SD_D2_PIN 17
#define SD_D3_PIN 21

static const char* SNIFFER_LOG_PATH = "/sniffer_log.csv";

static bool sd_logging_ready = false;

struct LoggedWifiState {
    char id[18];
    uint32_t seen_count;
};

struct LoggedBleState {
    char id[18];
    uint32_t seen_count;
};

static LoggedWifiState logged_wifi[SNIFFER_MAX_WIFI] = {};
static LoggedBleState logged_ble[SNIFFER_MAX_BLE] = {};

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

static void csv_copy_sanitized(char* dst, size_t dst_size, const char* src) {
    if (!dst || dst_size == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }

    size_t j = 0;
    for (size_t i = 0; src[i] != '\0' && j + 1 < dst_size; i++) {
        char c = src[i];
        if (c == ',' || c == '\n' || c == '\r' || c == '"') c = ' ';
        dst[j++] = c;
    }
    dst[j] = '\0';
}

static void init_sd_logging() {
    SD_MMC.setPins(SD_CLK_PIN, SD_CMD_PIN, SD_D0_PIN, SD_D1_PIN, SD_D2_PIN, SD_D3_PIN);
    if (!SD_MMC.begin("/sdcard", false, false)) {
        Serial.println("[SNIFFER][SD] Mount failed, logging disabled");
        sd_logging_ready = false;
        return;
    }

    fs::File f = SD_MMC.open(SNIFFER_LOG_PATH, FILE_APPEND);
    if (!f) {
        Serial.println("[SNIFFER][SD] Cannot open log file, logging disabled");
        sd_logging_ready = false;
        return;
    }

    if (f.size() == 0) {
        f.println("millis,type,id,name_or_ssid,rssi,channel,is_open,seen_count");
    }
    f.close();

    sd_logging_ready = true;
    Serial.println("[SNIFFER][SD] Logging enabled: /sdcard/sniffer_log.csv");
}

static void append_wifi_log(const SniffedWifi& w) {
    if (!sd_logging_ready) return;

    fs::File f = SD_MMC.open(SNIFFER_LOG_PATH, FILE_APPEND);
    if (!f) return;

    char ssid[48];
    csv_copy_sanitized(ssid, sizeof(ssid), w.ssid[0] ? w.ssid : "(hidden)");
    f.printf("%lu,WIFI,%s,%s,%d,%u,%u,%lu\n",
             (unsigned long)millis(),
             w.bssid,
             ssid,
             w.rssi,
             (unsigned)w.channel,
             w.open ? 1U : 0U,
             (unsigned long)w.seen_count);
    f.close();
}

static void append_ble_log(const SniffedBle& b) {
    if (!sd_logging_ready) return;

    fs::File f = SD_MMC.open(SNIFFER_LOG_PATH, FILE_APPEND);
    if (!f) return;

    char name[48];
    csv_copy_sanitized(name, sizeof(name), b.name[0] ? b.name : "(unknown)");
    f.printf("%lu,BLE,%s,%s,%d,,,%lu\n",
             (unsigned long)millis(),
             b.address,
             name,
             b.rssi,
             (unsigned long)b.seen_count);
    f.close();
}

static int find_or_create_wifi_slot(const char* id) {
    int empty = -1;
    for (int i = 0; i < SNIFFER_MAX_WIFI; i++) {
        if (logged_wifi[i].id[0] == '\0') {
            if (empty < 0) empty = i;
            continue;
        }
        if (strncmp(logged_wifi[i].id, id, 17) == 0) return i;
    }
    if (empty >= 0) {
        strncpy(logged_wifi[empty].id, id, 17);
        logged_wifi[empty].id[17] = '\0';
        logged_wifi[empty].seen_count = 0;
    }
    return empty;
}

static int find_or_create_ble_slot(const char* id) {
    int empty = -1;
    for (int i = 0; i < SNIFFER_MAX_BLE; i++) {
        if (logged_ble[i].id[0] == '\0') {
            if (empty < 0) empty = i;
            continue;
        }
        if (strncmp(logged_ble[i].id, id, 17) == 0) return i;
    }
    if (empty >= 0) {
        strncpy(logged_ble[empty].id, id, 17);
        logged_ble[empty].id[17] = '\0';
        logged_ble[empty].seen_count = 0;
    }
    return empty;
}

static void log_detection_updates() {
    int wc = sniffer_mgr.wifi_count;
    for (int i = 0; i < wc && i < SNIFFER_MAX_WIFI; i++) {
        const SniffedWifi& w = sniffer_mgr.wifi[i];
        if (w.seen_count == 0) continue;

        int slot = find_or_create_wifi_slot(w.bssid);
        if (slot < 0) continue;
        if (logged_wifi[slot].seen_count == w.seen_count) continue;

        append_wifi_log(w);
        logged_wifi[slot].seen_count = w.seen_count;
    }

    int bc = sniffer_mgr.ble_count;
    for (int i = 0; i < bc && i < SNIFFER_MAX_BLE; i++) {
        const SniffedBle& b = sniffer_mgr.ble[i];
        if (b.seen_count == 0) continue;

        int slot = find_or_create_ble_slot(b.address);
        if (slot < 0) continue;
        if (logged_ble[slot].seen_count == b.seen_count) continue;

        append_ble_log(b);
        logged_ble[slot].seen_count = b.seen_count;
    }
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
    const float cycle_pct = 0.0f;

    switch (current_screen) {
        case 0: scr_wifi.draw(cycle_pct);   break;
        case 1: scr_ble.draw(cycle_pct);    break;
        case 2: scr_signal.draw(cycle_pct); break;
    }
}

// ---------------------------------------------------------------------------
void setup() {
    pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);
    Serial.begin(115200);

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

    show_splash_step("INIT SD LOG...", COLOR_CYAN_DIM);
    init_sd_logging();

    show_splash_step("SCANNING...", COLOR_GREEN);
    delay(500);
}

void loop() {
    check_boot_button();

    sniffer_mgr.tick();

    led_mgr.set_sniffer_state((uint8_t)current_screen,
                              (int)sniffer_mgr.wifi_count,
                              (int)sniffer_mgr.ble_count,
                              sd_logging_ready);
    led_mgr.tick();

    if (sniffer_mgr.new_wifi) {
        sniffer_mgr.new_wifi = false;
        led_mgr.blink_wifi();
    }
    if (sniffer_mgr.new_ble) {
        sniffer_mgr.new_ble = false;
        led_mgr.blink_ble();
    }

    log_detection_updates();

    draw_current_screen();
    yield();
}

