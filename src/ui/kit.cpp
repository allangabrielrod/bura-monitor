#include "kit.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

const Theme THEMES[THEME_COUNT] = {
    {{"Noite", "Night", "Noche"}, 0x0D1117, 0x0A0E14, 0x161B22, 0x1F242C, 0x2D3748, 0x221E17, 0x534434, 0xF8FAFC, 0xDFE2EB, 0xD8C3AD, 0xA08E7A, 0xF59E0B, 0x0D1117, 0x10B981, 0xEF4444, 0x38BDF8, false},
    {{"Alto contraste", "High contrast", "Alto contraste"}, 0x000000, 0x000000, 0x1C2028, 0x363D48, 0x4A5466, 0x3A2806, 0x8A6A3A, 0xFFFFFF, 0xEEF0F4, 0xF0DCC4, 0xC2AE96, 0xFFA820, 0x000000, 0x20E08A, 0xFF4848, 0x48C8FF, false},
    {{"Âmbar", "Amber", "Ámbar"}, 0x000000, 0x0C0700, 0x1C1204, 0x3A2808, 0x5A3E10, 0x3A2600, 0x8A5A10, 0xFFE2B0, 0xFFD088, 0xE8B060, 0xB88440, 0xFFB020, 0x000000, 0x8CE060, 0xFF5838, 0xFFD088, false},
    {{"Claro", "Light", "Claro"}, 0xF3EFE6, 0xE6E0D2, 0xFFFFFF, 0xDDD5C4, 0xBDB29C, 0xFCE7C0, 0xC8A060, 0x10141A, 0x262C34, 0x5C4E3C, 0x786A56, 0xB86E00, 0xFFFFFF, 0x08875A, 0xD42020, 0x0277B8, true},
    {{"Ciano", "Cyan", "Cian"}, 0x000000, 0x000000, 0x0E1A22, 0x1E3644, 0x2C5064, 0x06303A, 0x2C5064, 0xE8FBFF, 0xC4E6EE, 0x8FBFCC, 0x6A98A6, 0x00D1FF, 0x000000, 0x3CFF8F, 0xFF4F6D, 0x00D1FF, false},
    {{"Fósforo", "Phosphor", "Fósforo"}, 0x000000, 0x000000, 0x07160C, 0x13301C, 0x1F4A2C, 0x0E3A1A, 0x1F4A2C, 0xC8FFD4, 0x9EF0B2, 0x6CCB86, 0x4E9A64, 0x39FF6A, 0x000000, 0x39FF6A, 0xFF5A4A, 0x7FE3FF, false},
    {{"Grafite e lima", "Graphite & lime", "Grafito y lima"}, 0x121212, 0x0A0A0A, 0x1F1F1F, 0x333333, 0x4D4D4D, 0x2A3310, 0x4D4D4D, 0xFFFFFF, 0xE0E0E0, 0xBDBDBD, 0x949494, 0xC6F432, 0x000000, 0x4ADE80, 0xFF5C5C, 0x5CC8FF, false},
    {{"Marinho e coral", "Navy & coral", "Marino y coral"}, 0x0A1430, 0x060E24, 0x13224A, 0x22356A, 0x344C8C, 0x3A1E2A, 0x344C8C, 0xFFFFFF, 0xDCE4FF, 0xAEBBE6, 0x8494C4, 0xFF7A59, 0x0A1430, 0x3DDC97, 0xFF5470, 0x6FC3FF, false},
    {{"Papel", "Paper", "Papel"}, 0xFAFAF7, 0xEDEDE8, 0xFFFFFF, 0xDADAD2, 0xB8B8AE, 0xE3ECFF, 0x7D9BE0, 0x111111, 0x2B2B2B, 0x555555, 0x737373, 0x2950E8, 0xFFFFFF, 0x0B8A4A, 0xD3263A, 0x2950E8, true},
};

const Lang LANGS[3] = {
    {"Português", {"Painel", "Ações", "Notícias", "Tempo", "Ajustes"}, "ações · notícias · tempo",
     "Aponte a câmera do celular para ler a matéria completa.", "Ler no celular", "Brilho", "Atualizar", "Idioma", "Moeda", "Tema", "Girar tela"},
    {"English", {"Home", "Stocks", "News", "Weather", "Settings"}, "stocks · news · weather",
     "Point your phone camera here to read the full story.", "Read on phone", "Brightness", "Refresh", "Language", "Currency", "Theme", "Rotate"},
    {"Español", {"Panel", "Acciones", "Noticias", "Tiempo", "Ajustes"}, "acciones · noticias · tiempo",
     "Apunta la cámara del móvil para leer la noticia completa.", "Leer en el móvil", "Brillo", "Actualizar", "Idioma", "Moneda", "Tema", "Girar"},
};

bool portrait() {
    return lv_display_get_vertical_resolution(nullptr) > lv_display_get_horizontal_resolution(nullptr);
}

lv_obj_t *box(lv_obj_t *parent, lv_flex_flow_t flow, int gap) {
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_size(o, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(o, flow);
    lv_obj_set_style_pad_row(o, gap, 0);
    lv_obj_set_style_pad_column(o, gap, 0);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
    // Taps on children reach the tappable ancestor.
    lv_obj_add_flag(o, LV_OBJ_FLAG_EVENT_BUBBLE);
    return o;
}

lv_obj_t *row(lv_obj_t *parent, int gap) {
    lv_obj_t *o = box(parent, LV_FLEX_FLOW_ROW, gap);
    lv_obj_set_flex_align(o, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    return o;
}

lv_obj_t *column(lv_obj_t *parent, int gap) { return box(parent, LV_FLEX_FLOW_COLUMN, gap); }

void center(lv_obj_t *o) {
    lv_obj_set_flex_align(o, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
}

void grow(lv_obj_t *o) { lv_obj_set_flex_grow(o, 1); }

void surface(lv_obj_t *o, uint32_t bg, uint32_t border, int radius) {
    lv_obj_set_style_bg_color(o, col(bg), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(o, col(border), 0);
    lv_obj_set_style_border_width(o, 1, 0);
    lv_obj_set_style_radius(o, radius, 0);
}

lv_obj_t *card(lv_obj_t *parent, lv_flex_flow_t flow) {
    lv_obj_t *o = box(parent, flow);
    surface(o, theme().card, theme().line);
    return o;
}

void onTap(lv_obj_t *o, lv_event_cb_t cb, int arg) {
    lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_EVENT_BUBBLE);
    lv_obj_add_event_cb(o, cb, LV_EVENT_CLICKED, (void *)(intptr_t)arg);
    lv_obj_set_style_opa(o, LV_OPA_70, LV_STATE_PRESSED);
}

lv_obj_t *label(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t color) {
    lv_obj_t *l = lv_label_create(parent);
    lv_label_set_text(l, text);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, col(color), 0);
    return l;
}

lv_obj_t *clampLabel(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t color, int lines) {
    lv_obj_t *l = label(parent, text, font, color);
    lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
    lv_obj_set_width(l, lv_pct(100));
    lv_obj_set_style_max_height(l, lines * lv_font_get_line_height(font), 0);
    // A single line needs a fixed height so it truncates instead of wrapping.
    if (lines == 1) lv_obj_set_height(l, lv_font_get_line_height(font));
    return l;
}

lv_obj_t *marquee(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t color) {
    lv_obj_t *l = label(parent, text, font, color);
    // 20 px a second whatever the length (LVGL's speed setting stops at 10 s a turn).
    lv_point_t size;
    lv_text_get_size(&size, text, font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_EXPAND);
    lv_obj_set_style_anim_duration(l, size.x * 1000 / 20, 0);
    // Rest a second at the start of each turn, long enough to begin reading.
    static lv_anim_t rest;
    lv_anim_init(&rest);
    lv_anim_set_delay(&rest, 1000);
    lv_anim_set_repeat_delay(&rest, 1000);
    lv_anim_set_repeat_count(&rest, LV_ANIM_REPEAT_INFINITE);
    lv_obj_set_style_anim(l, &rest, 0);
    lv_label_set_long_mode(l, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_size(l, lv_pct(100), lv_font_get_line_height(font));
    return l;
}

lv_obj_t *wrapLabel(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t color, int width) {
    lv_obj_t *l = label(parent, text, font, color);
    lv_obj_set_width(l, width);
    return l;
}

lv_obj_t *button(lv_obj_t *parent, const char *text, bool primary, int height, lv_event_cb_t cb, int arg) {
    const Theme &T = theme();
    lv_obj_t *b = row(parent, 6);
    center(b);
    surface(b, primary ? T.acc : T.card, primary ? T.acc : T.line2);
    lv_obj_set_height(b, height);
    lv_obj_set_style_pad_hor(b, 12, 0);
    label(b, text, &font_700_12, primary ? T.onacc : T.t1);
    onTap(b, cb, arg);
    return b;
}

lv_obj_t *iconButton(lv_obj_t *parent, const char *icon, int size, lv_event_cb_t cb, int arg) {
    lv_obj_t *b = row(parent);
    center(b);
    surface(b, theme().card, theme().line2);
    lv_obj_set_size(b, size, size);
    label(b, icon, size >= 28 ? &icons_14 : &icons_12, theme().t1);
    onTap(b, cb, arg);
    lv_obj_set_ext_click_area(b, 4);
    return b;
}

lv_obj_t *dot(lv_obj_t *parent, int w, int h, uint32_t color) {
    lv_obj_t *o = box(parent, LV_FLEX_FLOW_ROW);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, col(color), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
    return o;
}

lv_obj_t *progress(lv_obj_t *parent, int width, int height, int pct, uint32_t color, uint32_t track) {
    lv_obj_t *bar = dot(parent, width, height, track);
    lv_obj_set_style_clip_corner(bar, true, 0);
    lv_obj_t *fill = dot(bar, lv_pct(pct), lv_pct(100), color);
    lv_obj_set_style_radius(fill, 0, 0);
    return bar;
}

lv_obj_t *qrCode(lv_obj_t *parent, const char *text, int size) {
    lv_obj_t *tile = row(parent);
    center(tile);
    lv_obj_set_size(tile, size, size);
    lv_obj_set_style_bg_color(tile, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(tile, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(tile, 6, 0);
    lv_obj_t *qr = lv_qrcode_create(tile);
    lv_qrcode_set_size(qr, size - 8);
    lv_qrcode_set_dark_color(qr, lv_color_black());
    lv_qrcode_set_light_color(qr, lv_color_white());
    lv_qrcode_update(qr, text, strlen(text));
    lv_obj_remove_flag(qr, LV_OBJ_FLAG_CLICKABLE);
    return tile;
}

// ---- chart ----

constexpr int CHART_MAX = 80;
struct ChartData {
    float v[CHART_MAX];
    int n;
    uint32_t color;
    int width;
    bool baseline;
};

static void chartEvent(lv_event_t *e) {
    lv_obj_t *o = (lv_obj_t *)lv_event_get_target(e);
    ChartData *d = (ChartData *)lv_event_get_user_data(e);
    if (lv_event_get_code(e) == LV_EVENT_DELETE) {
        lv_free(d);
        return;
    }
    if (d->n < 2) return;
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    float mn = d->v[0], mx = d->v[0];
    for (int i = 1; i < d->n; i++) {
        mn = fminf(mn, d->v[i]);
        mx = fmaxf(mx, d->v[i]);
    }
    const float range = mx - mn > 0 ? mx - mn : 1;
    const float pad = 2, w = lv_area_get_width(&a) - 1, h = lv_area_get_height(&a) - 1;
    auto y = [&](float v) { return a.y1 + pad + (h - 2 * pad) * (1 - (v - mn) / range); };

    lv_layer_t *layer = lv_event_get_layer(e);
    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    if (d->baseline) {
        line.color = col(theme().sl);
        line.width = 1;
        line.dash_width = 4;
        line.dash_gap = 3;
        line.p1 = {(lv_value_precise_t)a.x1, (lv_value_precise_t)(int)y(d->v[0])};
        line.p2 = {(lv_value_precise_t)a.x2, (lv_value_precise_t)(int)y(d->v[0])};
        lv_draw_line(layer, &line);
        line.dash_width = line.dash_gap = 0;
    }
    line.color = col(d->color);
    line.width = d->width;
    line.round_start = line.round_end = 1;
    for (int i = 1; i < d->n; i++) {
        line.p1 = {(lv_value_precise_t)(a.x1 + (i - 1) * w / (d->n - 1)), (lv_value_precise_t)y(d->v[i - 1])};
        line.p2 = {(lv_value_precise_t)(a.x1 + i * w / (d->n - 1)), (lv_value_precise_t)y(d->v[i])};
        lv_draw_line(layer, &line);
    }
}

lv_obj_t *chart(lv_obj_t *parent, uint32_t color, int lineWidth, bool baseline) {
    lv_obj_t *o = box(parent, LV_FLEX_FLOW_ROW);
    ChartData *d = (ChartData *)lv_malloc(sizeof(ChartData));
    d->n = 0;
    d->color = color;
    d->width = lineWidth;
    d->baseline = baseline;
    lv_obj_set_user_data(o, d);
    lv_obj_add_event_cb(o, chartEvent, LV_EVENT_DRAW_MAIN, d);
    lv_obj_add_event_cb(o, chartEvent, LV_EVENT_DELETE, d);
    return o;
}

void chartSet(lv_obj_t *c, const float *values, int count) {
    ChartData *d = (ChartData *)lv_obj_get_user_data(c);
    d->n = count > CHART_MAX ? CHART_MAX : count;
    memcpy(d->v, values, d->n * sizeof(float));
    lv_obj_invalidate(c);
}

// ---- numbers ----

void formatNumber(char *out, size_t n, float value, int decimals) {
    if (isnan(value)) {
        snprintf(out, n, "\xE2\x80\x94"); // not known yet
        return;
    }
    const bool en = settings.lang == 1;
    char raw[24];
    snprintf(raw, sizeof raw, "%.*f", decimals, (double)fabsf(value));
    const char *point = strchr(raw, '.');
    const int whole = point ? (int)(point - raw) : (int)strlen(raw);
    // pt-BR groups from four digits on; es-ES only from five.
    const bool group = whole > (settings.lang == 2 ? 4 : 3);
    size_t j = 0;
    if (value < 0 && j + 1 < n) out[j++] = '-';
    for (int i = 0; i < whole && j + 1 < n; i++) {
        if (group && i && (whole - i) % 3 == 0) out[j++] = en ? ',' : '.';
        if (j + 1 < n) out[j++] = raw[i];
    }
    if (point && j + 1 < n) {
        out[j++] = en ? '.' : ',';
        for (const char *p = point + 1; *p && j + 1 < n; p++) out[j++] = *p;
    }
    out[j] = 0;
}

void formatPercent(char *out, size_t n, float pct) {
    char num[16];
    formatNumber(num, sizeof num, fabsf(pct), 2);
    snprintf(out, n, "%s%s%%", pct >= 0 ? "+" : "\xE2\x88\x92", num);
}
