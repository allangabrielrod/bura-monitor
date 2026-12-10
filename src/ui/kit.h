// Theme, fonts and the small set of building blocks every screen uses.
#pragma once
#include <lvgl.h>
#include "../app.h"
#include "icons.h"
#include "ui.h"

LV_FONT_DECLARE(font_500_10)
LV_FONT_DECLARE(font_500_12)
LV_FONT_DECLARE(font_700_10)
LV_FONT_DECLARE(font_700_12)
LV_FONT_DECLARE(font_700_14)
LV_FONT_DECLARE(font_800_14)
LV_FONT_DECLARE(font_800_16)
LV_FONT_DECLARE(font_800_22)
LV_FONT_DECLARE(font_800_28)
LV_FONT_DECLARE(font_800_32)
LV_FONT_DECLARE(font_800_48)
LV_FONT_DECLARE(icons_10)
LV_FONT_DECLARE(icons_12)
LV_FONT_DECLARE(icons_14)
LV_FONT_DECLARE(icons_16)
LV_FONT_DECLARE(icons_22)
LV_FONT_DECLARE(icons_32)

struct Theme {
    const char *names[3]; // indexed like Settings::lang
    uint32_t bg, bar, card, line, line2, sel, sl, t1, t2, t3, t4, acc, onacc, up, down, info;
    bool light;
};
constexpr int THEME_COUNT = 9;
extern const Theme THEMES[THEME_COUNT];

struct Lang {
    const char *name;
    const char *tabs[5];
    const char *tag, *qr, *readPhone, *bri, *upd, *lang, *cur, *theme, *rot;
};
extern const Lang LANGS[3];

inline const Theme &theme() { return THEMES[settings.theme % THEME_COUNT]; }
inline const Lang &tr() { return LANGS[settings.lang % 3]; }
// Picks the string for the current language.
inline const char *tx(const char *en, const char *pt, const char *es) {
    return settings.lang % 3 == 0 ? pt : settings.lang % 3 == 2 ? es : en;
}
inline const char *themeName(const Theme &t) { return t.names[settings.lang % 3]; }
inline lv_color_t col(uint32_t hex) { return lv_color_hex(hex); }
bool portrait();

// Layout containers: no background, border, padding or scrolling.
lv_obj_t *box(lv_obj_t *parent, lv_flex_flow_t flow, int gap = 0);
lv_obj_t *row(lv_obj_t *parent, int gap = 0); // centered on the cross axis
lv_obj_t *column(lv_obj_t *parent, int gap = 0);
void center(lv_obj_t *o);   // center children on both axes
void grow(lv_obj_t *o);     // take the remaining main-axis space
void surface(lv_obj_t *o, uint32_t bg, uint32_t border, int radius = 8);
lv_obj_t *card(lv_obj_t *parent, lv_flex_flow_t flow = LV_FLEX_FLOW_COLUMN);
void onTap(lv_obj_t *o, lv_event_cb_t cb, int arg = 0);
inline int tapArg(lv_event_t *e) { return (int)(intptr_t)lv_event_get_user_data(e); }

lv_obj_t *label(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t color);
lv_obj_t *clampLabel(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t color, int lines);
// One line that scrolls round and round when the text does not fit.
lv_obj_t *marquee(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t color);
lv_obj_t *wrapLabel(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t color, int width);
lv_obj_t *button(lv_obj_t *parent, const char *text, bool primary, int height, lv_event_cb_t cb, int arg = 0);
lv_obj_t *iconButton(lv_obj_t *parent, const char *icon, int size, lv_event_cb_t cb, int arg = 0);
lv_obj_t *progress(lv_obj_t *parent, int width, int height, int pct, uint32_t color, uint32_t track);
lv_obj_t *dot(lv_obj_t *parent, int w, int h, uint32_t color);
lv_obj_t *qrCode(lv_obj_t *parent, const char *text, int size); // white tile with the code inside

// Line chart. baseline draws a dashed line at the first value.
lv_obj_t *chart(lv_obj_t *parent, uint32_t color, int lineWidth, bool baseline);
void chartSet(lv_obj_t *c, const float *values, int count);

lv_obj_t *owl(lv_obj_t *parent, int scale, bool animated);

void formatNumber(char *out, size_t n, float value, int decimals);
void formatPercent(char *out, size_t n, float pct);
