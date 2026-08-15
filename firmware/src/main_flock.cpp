// =============================================================================
// FLOK Detector — Flock Safety camera counter-surveillance scanner
// Waveshare ESP32-S3-LCD-1.47 (N16R8) | 172x320 portrait
//
// Passive, receive-only detection of Flock Safety ALPR cameras and BLE gear:
//   - WiFi promiscuous mode: channel-hopping probe-request + OUI + wildcard sig
//   - BLE active scan:       manufacturer company ID 0x09C8
//
// UI: 3 screens (RADAR / DETECTIONS / INFO), cycled with the BOOT button.
// Detections are logged to the microSD card (CSV) for later wardriving review.
// =============================================================================

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <SD_MMC.h>
#include <FS.h>

#include "config.h"
#include "data/data_store.h"
#include "display/display_mgr.h"
#include "led/led_mgr.h"
#include "flock/flock_detector.h"
#include "screens/flock_screen_radar.h"
#include "screens/flock_screen_list.h"
#include "screens/flock_screen_info.h"
#include "screens/flock_screen_alert.h"

#define BOOT_BUTTON_PIN         0
#define BOOT_BUTTON_DEBOUNCE_MS 50
#define NUM_FLOCK_SCREENS       3

// microSD (SDIO) pins — Waveshare ESP32-S3-LCD-1.47
#define SD_CLK_PIN  14
#define SD_CMD_PIN  15
#define SD_D0_PIN   16
#define SD_D1_PIN   18
#define SD_D2_PIN   17
#define SD_D3_PIN   21

// ---- Required globals ----
TFT_eSPI      tft;
TFT_eSprite   spr = TFT_eSprite(&tft);
DataStore     g_data;            // referenced by led_mgr status modes
FlockDetector flok;
bool          g_flock_sd_ready = false;

static LedMgr           led_mgr;
static FlockRadarScreen scr_radar;
static FlockListScreen  scr_list;
static FlockInfoScreen  scr_info;
static FlockAlertScreen scr_alert;

static int      current_screen      = 0;
static uint32_t last_boot_press     = 0;
static bool     boot_button_pressed = false;
static int      last_led_mode       = -1;

static const char* FLOCK_LOG_PATH = "/flock_log.csv";
static uint32_t sd_logged_count[FLOCK_MAX_HITS] = {0};
static uint32_t sd_last_log_ms[FLOCK_MAX_HITS]  = {0};
static uint32_t serial_last_status_ms            = 0;

// USB CDC protocol consumed by the ESP32-P4 host. Lines are deliberately
// comma-delimited, versioned, and free of human log prefixes so partial boot
// logs can be ignored safely by the receiver.
static const char* serial_reason_token(uint8_t reason) {
    switch (reason) {
        case FLOCK_WIFI_OUI:  return "WIFI_OUI";
        case FLOCK_BLE_OUI:   return "BLE_OUI";
        case FLOCK_BLE_RAVEN: return "RAVEN";
        case FLOCK_BLE_NAME:  return "BLE_NAME";
        case FLOCK_WIFI_SIG:  return "WIFI_SIG";
        case FLOCK_BLE_MFG:   return "BLE_MFG";
        default:              return "UNKNOWN";
    }
}

static void serial_emit_detection(const FlockDetectionEvent& event) {
    const FlockHit& h = event.hit;
    Serial.printf("FLOK1,D,%lu,%lu,%s,%s,%u,%s,%d,%lu,%lu,%lu,%u\n",
                  (unsigned long)event.sequence,
                  (unsigned long)event.event_ms,
                  h.mac,
                  h.band == 0 ? "WIFI" : "BLE",
                  (unsigned)h.reason,
                  serial_reason_token(h.reason),
                  h.rssi,
                  (unsigned long)h.count,
                  (unsigned long)h.first_seen,
                  (unsigned long)h.last_seen,
                  flock_reason_confirmed(h.reason) ? 1U : 0U);
}

static void serial_drain_events() {
    FlockDetectionEvent event;
    while (flok.pop_event(event)) serial_emit_detection(event);

    uint32_t now = millis();
    if (now - serial_last_status_ms >= 5000) {
        serial_last_status_ms = now;
        Serial.printf("FLOK1,S,%lu,%d,%lu,%lu,%lu\n",
                      (unsigned long)now,
                      flok.hit_count,
                      (unsigned long)flok.wifi_hits,
                      (unsigned long)flok.ble_hits,
                      (unsigned long)flok.dropped_events);
    }
}

// ---------------------------------------------------------------------------
static void splash(const char* step, uint16_t col) {
    display_clear();
    spr.setTextFont(FONT_MEDIUM);
    spr.setTextColor(COLOR_RED, COLOR_BG);
    spr.setTextDatum(MC_DATUM);
    spr.drawString(">_ FLOK", SCREEN_WIDTH / 2, 96);
    spr.setTextFont(FONT_TINY);
    spr.setTextColor(COLOR_GREEN_DIM, COLOR_BG);
    spr.drawString("FLOCK DETECTOR", SCREEN_WIDTH / 2, 120);
    spr.setTextColor(col, COLOR_BG);
    spr.drawString(step, SCREEN_WIDTH / 2, 150);
    display_flush();
}

static void csv_sanitize(char* dst, size_t n, const char* src) {
    if (!dst || n == 0) return;
    if (!src) { dst[0] = '\0'; return; }
    size_t j = 0;
    for (size_t i = 0; src[i] && j + 1 < n; i++) {
        char c = src[i];
        if (c == ',' || c == '\n' || c == '\r' || c == '"') c = ' ';
        dst[j++] = c;
    }
    dst[j] = '\0';
}

// Try to mount the microSD, walking a fallback ladder for finicky/older cards
// (a 2 GB SDSC card often refuses 4-bit or high-speed mode). Returns true on
// a mount that reports a real card.
static bool sd_try_mount() {
    struct { bool one_bit; int khz; const char* label; } modes[] = {
        { false, 20000, "4-bit 20MHz" },
        { true,  20000, "1-bit 20MHz" },
        { true,    400, "1-bit 400kHz" },
    };
    for (auto& m : modes) {
        SD_MMC.end();
        SD_MMC.setPins(SD_CLK_PIN, SD_CMD_PIN, SD_D0_PIN, SD_D1_PIN, SD_D2_PIN, SD_D3_PIN);
        if (SD_MMC.begin("/sdcard", m.one_bit, false, m.khz) &&
            SD_MMC.cardType() != CARD_NONE) {
            Serial.printf("[SD] mounted (%s)\n", m.label);
            return true;
        }
        Serial.printf("[SD] mount failed (%s), trying next...\n", m.label);
    }
    return false;
}

static void init_sd_logging() {
    if (!sd_try_mount()) {
        Serial.println("[SD] no card / mount failed — logging disabled");
        g_flock_sd_ready = false;
        return;
    }

    uint8_t type = SD_MMC.cardType();
    const char* tname = type == CARD_MMC  ? "MMC" :
                        type == CARD_SD   ? "SDSC" :
                        type == CARD_SDHC ? "SDHC" : "UNKNOWN";
    uint64_t mb = SD_MMC.cardSize() / (1024ULL * 1024ULL);
    Serial.printf("[SD] card OK: %s, %llu MB\n", tname, mb);

    fs::File f = SD_MMC.open(FLOCK_LOG_PATH, FILE_APPEND);
    if (!f) {
        Serial.println("[SD] cannot open log file — logging disabled");
        g_flock_sd_ready = false;
        return;
    }
    if (f.size() == 0) {
        f.println("# FLOK detector log");
        f.println("millis,mac,band,reason,rssi,count");
    }
    f.close();
    g_flock_sd_ready = true;
    Serial.printf("[SD] logging to %s\n", FLOCK_LOG_PATH);
}

static void log_hits() {
    if (!g_flock_sd_ready) return;
    uint32_t now = millis();
    int n = flok.hit_count;
    for (int i = 0; i < n && i < FLOCK_MAX_HITS; i++) {
        FlockHit& h = flok.hits[i];
        if (h.count == sd_logged_count[i]) continue;
        if (now - sd_last_log_ms[i] < 2000) continue;   // throttle per device

        fs::File f = SD_MMC.open(FLOCK_LOG_PATH, FILE_APPEND);
        if (!f) return;
        char mac[24];
        csv_sanitize(mac, sizeof(mac), h.mac);
        f.printf("%lu,%s,%s,%s,%d,%lu\n",
                 (unsigned long)now, mac,
                 h.band == 0 ? "WiFi" : "BLE",
                 flock_reason_str(h.reason), h.rssi,
                 (unsigned long)h.count);
        f.close();

        sd_logged_count[i] = h.count;
        sd_last_log_ms[i]  = now;
    }
}

static void check_boot_button() {
    bool pressed = (digitalRead(BOOT_BUTTON_PIN) == LOW);
    uint32_t now = millis();
    if (pressed && !boot_button_pressed && (now - last_boot_press) > BOOT_BUTTON_DEBOUNCE_MS) {
        boot_button_pressed = true;
        last_boot_press     = now;
        current_screen      = (current_screen + 1) % NUM_FLOCK_SCREENS;
    } else if (!pressed) {
        boot_button_pressed = false;
    }
}

static void update_led(bool alert) {
    // Only call set_mode on change — set_mode resets the animation phase.
    int want = alert ? 11 /*police red/blue*/ : 1 /*breathe green*/;
    if (want != last_led_mode) {
        led_mgr.set_mode(want);
        last_led_mode = want;
    }
    led_mgr.tick();
}

static void draw_current() {
    // A confirmed detection takes over the whole display no matter which
    // screen is selected — the radar's tiny blips are easy to miss on a
    // 1.47" panel, a full-screen flash isn't.
    if (flok.alert_active()) {
        scr_alert.draw();
        return;
    }
    switch (current_screen) {
        case 0: scr_radar.draw(0.0f); break;
        case 1: scr_list.draw(0.0f);  break;
        case 2: scr_info.draw(0.0f);  break;
    }
}

// ---------------------------------------------------------------------------
void setup() {
    pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);
    Serial.begin(115200);
    Serial.println("\n[FLOK] boot");
    Serial.println("FLOK1,READY,1,ESP32-S3-LCD-1.47");

    display_init();
    led_mgr.begin();
    splash("INIT DISPLAY", COLOR_GREY_DIM);
    delay(150);

    splash("INIT SD LOG", COLOR_CYAN_DIM);
    init_sd_logging();

    splash("INIT RADIO", COLOR_PURPLE);
    flok.begin();
    flok.start();
    Serial.println("[FLOK] wifi promiscuous + BLE scan active");

    splash("SCANNING", COLOR_RED);
    delay(400);
    Serial.println("[FLOK] ready");
}

void loop() {
    check_boot_button();
    flok.tick();

    bool alert = flok.alert_active();
    update_led(alert);

    if (flok.fresh_hit) {
        flok.fresh_hit = false;
        Serial.printf("[FLOK] hit: devices=%d wifi=%lu ble=%lu nearest=%ddBm\n",
                      flok.hit_count,
                      (unsigned long)flok.wifi_hits,
                      (unsigned long)flok.ble_hits,
                      flok.nearest_rssi());
    }

    serial_drain_events();
    log_hits();
    draw_current();
    yield();
}
