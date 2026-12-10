// Bura Monitor firmware for the ESP32 "Cheap Yellow Display".
#include <Arduino.h>
#include <Preferences.h>
#include <lvgl.h>
#include "app.h"
#include "hw/display.h"
#include "net/net.h"
#include "ui/ui.h"

Settings settings;
Place place;

static CydDisplay tft;
static Preferences prefs;
static lv_display_t *display;
static uint8_t drawBuffer[320 * 20 * 2];
static int cpuPct = 0;

// Stored as one blob; bump the key if the layout of Settings changes.
static const char *const KEY = "settings1";
static const char *const PLACE_KEY = "place1";

static void loadSettings() {
    prefs.begin("bura");
    if (prefs.getBytesLength(KEY) == sizeof settings) prefs.getBytes(KEY, &settings, sizeof settings);
    if (prefs.getBytesLength(PLACE_KEY) == sizeof place) prefs.getBytes(PLACE_KEY, &place, sizeof place);
}

// Raw touch ranges and axis directions differ between boards, so the first boot
// asks for the four corners and keeps the result (until "erase everything").
static void calibrateTouch() {
    static const char *const CAL = "touch1";
    uint16_t points[8];
    if (prefs.getBytesLength(CAL) == sizeof points) {
        prefs.getBytes(CAL, points, sizeof points);
        tft.setTouchCalibrate(points);
        return;
    }
    tft.setRotation(1);
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setTextDatum(textdatum_t::middle_center);
    tft.drawString("Tap the marked corners", tft.width() / 2, tft.height() / 2 - 8, &fonts::Font2);
    tft.drawString("Toque nos cantos marcados", tft.width() / 2, tft.height() / 2 + 10, &fonts::Font2);
    tft.calibrateTouch(points, TFT_ORANGE, TFT_BLACK, 20);
    prefs.putBytes(CAL, points, sizeof points);
    Serial.print("touch calibration:");
    for (uint16_t p : points) Serial.printf(" %u", p);
    Serial.println();
}

static void flush(lv_display_t *d, const lv_area_t *a, uint8_t *pixels) {
    tft.startWrite();
    tft.pushImage(a->x1, a->y1, lv_area_get_width(a), lv_area_get_height(a),
                  reinterpret_cast<lgfx::rgb565_t *>(pixels));
    tft.endWrite();
    lv_display_flush_ready(d);
}

static void readTouch(lv_indev_t *, lv_indev_data_t *data) {
    int32_t x, y;
    const bool pressed = tft.getTouch(&x, &y);
    data->state = pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
    if (!pressed) return;
    data->point.x = x;
    data->point.y = y;
}

namespace plat {

void save() {
    prefs.putBytes(KEY, &settings, sizeof settings);
    prefs.putBytes(PLACE_KEY, &place, sizeof place);
}

void applyBrightness() { tft.setBrightness(settings.brightness * 255 / 100); }

void applyRotation() {
    tft.setRotation(settings.portrait ? 0 : 1);
    lv_display_set_resolution(display, tft.width(), tft.height());
}

void restart() { ESP.restart(); }

void factoryReset() {
    prefs.clear();
    ESP.restart();
}

SysInfo sys() {
    return {temperatureRead(), (int)((ESP.getHeapSize() - ESP.getFreeHeap()) / 1024), (int)(ESP.getHeapSize() / 1024),
            cpuPct, (uint32_t)(esp_timer_get_time() / 1000000)};
}

} // namespace plat

void setup() {
    Serial.begin(115200);
    loadSettings();

    tft.init();
    plat::applyBrightness();
    calibrateTouch();
    lv_init();
    lv_tick_set_cb([]() -> uint32_t { return millis(); });
    display = lv_display_create(320, 240);
    lv_display_set_buffers(display, drawBuffer, nullptr, sizeof drawBuffer, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display, flush);
    plat::applyRotation();

    lv_indev_t *touch = lv_indev_create();
    lv_indev_set_type(touch, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(touch, readTouch);

    uiBegin();
    net::begin();
}

void loop() {
    // CPU load: share of wall time spent working in this loop, once a second.
    static uint32_t busy = 0, window = 0;
    const uint32_t start = micros();
    net::loop();
    lv_timer_handler();
    busy += micros() - start;
    if (micros() - window >= 1000000) {
        cpuPct = min<uint32_t>(100, busy / ((micros() - window) / 100));
        busy = 0;
        window = micros();
    }
    delay(5);
}
