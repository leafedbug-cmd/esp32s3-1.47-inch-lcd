#include <Arduino.h>
#include <TFT_eSPI.h>

static constexpr int kBacklightPin = 48;

TFT_eSPI tft;
TFT_eSprite spr = TFT_eSprite(&tft);

void setup() {
    Serial.begin(115200);
    delay(300);
    Serial.println("[DISPLAY_TEST] boot");

    // --- Memory / PSRAM diagnostics ---
    Serial.printf("[DIAG] psramFound=%d psramSize=%u\n", (int)psramFound(), (unsigned)ESP.getPsramSize());
    Serial.printf("[DIAG] heap free=%u  maxAlloc=%u\n",
                  (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());

    pinMode(kBacklightPin, OUTPUT);
    digitalWrite(kBacklightPin, HIGH);

    Serial.println("[DISPLAY_TEST] tft.init begin");
    tft.init();
    Serial.println("[DISPLAY_TEST] tft.init done");
    tft.setRotation(2);

    // --- Reproduce the dashboard's full-screen sprite allocation ---
    spr.setColorDepth(16);
    void* p = spr.createSprite(172, 320);
    Serial.printf("[DIAG] createSprite(172x320) ptr=%p created=%d\n", p, (int)(spr.created()));
    Serial.printf("[DIAG] heap after sprite: free=%u\n", (unsigned)ESP.getFreeHeap());

    // Direct-draw test pattern (always works, no sprite)
    tft.fillScreen(TFT_BLACK);
    tft.fillRect(0, 0, 172, 320, TFT_NAVY);
    tft.fillRect(8, 8, 156, 304, TFT_BLACK);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_GREEN, TFT_BLACK);
    tft.drawString("DISPLAY OK", 86, 120, 4);
    tft.setTextColor(TFT_CYAN, TFT_BLACK);
    tft.drawString(psramFound() ? "PSRAM: YES" : "PSRAM: NO", 86, 160, 2);
    tft.setTextColor(spr.created() ? TFT_GREEN : TFT_RED, TFT_BLACK);
    tft.drawString(spr.created() ? "SPRITE: OK" : "SPRITE: FAIL", 86, 185, 2);
    Serial.println("[DISPLAY_TEST] drawn");
}

void loop() {
    static bool on = false;
    on = !on;
    tft.fillCircle(86, 270, 8, on ? TFT_GREEN : TFT_DARKGREY);
    delay(500);
}
