// Renders every screen on the host to PPM files, with fake platform data.
#include <lvgl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../src/app.h"
#include "../../src/ui/ui.h"
#include "sample.h"

Settings settings;
Place place;

namespace plat {
void save() {}
void applyBrightness() {}
void applyRotation() {}
void restart() {}
void factoryReset() {}
void startSetup() { uiShow(SCR_SETUP_JOIN); }
void cancelSetup() {}
void finishSetup() { uiShow(SCR_DASHBOARD); }
void retryConnect() {}
NetInfo net() { return {"Bura-4F2A", "coruja42", "192.168.0.42", -58}; }
SysInfo sys() { return {47, 178, 320, 18, 4 * 86400 + 4 * 3600}; }
} // namespace plat

static uint16_t frame[320 * 320];
static uint32_t ticks = 0;

static void flush(lv_display_t *d, const lv_area_t *a, uint8_t *px) {
    const int W = lv_display_get_horizontal_resolution(d), w = lv_area_get_width(a);
    for (int y = a->y1; y <= a->y2; y++, px += w * 2) memcpy(&frame[y * W + a->x1], px, w * 2);
    lv_display_flush_ready(d);
}

static void run(int ms) {
    for (int i = 0; i < ms; i += 10) {
        ticks += 10;
        lv_timer_handler();
    }
}

static void shoot(lv_display_t *d, const char *dir, const char *name) {
    run(100);
    lv_refr_now(d);
    const int W = lv_display_get_horizontal_resolution(d), H = lv_display_get_vertical_resolution(d);
    char path[256];
    snprintf(path, sizeof path, "%s/%s.ppm", dir, name);
    FILE *f = fopen(path, "wb");
    fprintf(f, "P6\n%d %d\n255\n", W, H);
    for (int i = 0; i < W * H; i++) {
        const uint16_t p = frame[i];
        const uint8_t rgb[3] = {(uint8_t)((p >> 11) * 255 / 31), (uint8_t)(((p >> 5) & 63) * 255 / 63),
                                (uint8_t)((p & 31) * 255 / 31)};
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : ".";
    if (argc > 2) settings.lang = atoi(argv[2]); // 0 pt, 1 en (default), 2 es
    lv_init();
    lv_tick_set_cb([]() -> uint32_t { return ticks; });
    lv_display_t *d = lv_display_create(320, 240);
    static uint8_t buf[320 * 24 * 2];
    lv_display_set_buffers(d, buf, nullptr, sizeof buf, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(d, flush);
    strcpy(settings.ssid, "CasaNet");
    uiBegin();
    loadSample();

    static const char *const NAMES[SCR_COUNT] = {
        "boot", "setupLang", "setupJoin", "setupPhone", "setupConnecting", "setupError", "setupDone", "offline",
        "dashboard", "stocks", "detail", "news", "newsDetail", "weather", "settings", "setDisplay", "setRegion",
        "setData", "setConnection", "setSystem", "setAdvanced", "themes"};

    size_t peak = 0;
    for (int o = 0; o < 2; o++) {
        lv_display_set_resolution(d, o ? 240 : 320, o ? 320 : 240);
        for (int s = 0; s < SCR_COUNT; s++) {
            uiSetBootProgress(3);
            uiSetPortalStep(1);
            uiSetReconfiguring(s == SCR_SETUP_JOIN);
            uiShow((Screen)s);
            char name[48];
            snprintf(name, sizeof name, "%s-%s", o ? "p" : "l", NAMES[s]);
            shoot(d, dir, name);
            lv_mem_monitor_t m;
            lv_mem_monitor(&m);
            if (m.total_size - m.free_size > peak) peak = m.total_size - m.free_size;
        }
    }
    // Light theme check.
    lv_display_set_resolution(d, 320, 240);
    settings.theme = 3;
    uiShow(SCR_BOOT);
    shoot(d, dir, "x-claro-boot");
    uiShow(SCR_DASHBOARD);
    shoot(d, dir, "x-claro-dashboard");
    printf("peak LVGL heap used: %zu bytes (host, 64-bit)\n", peak);
}
