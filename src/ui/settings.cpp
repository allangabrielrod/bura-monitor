// Settings hub, its six areas and the theme picker.
#include <stdio.h>
#include "screens.h"

static const char *const INTERVALS[4] = {"1 min", "5 min", "15 min", "30 min"};
static const char *const CURRENCIES[3] = {"R$ · BRL", "US$ · USD", "€ · EUR"};

static void header(lv_obj_t *body, const char *title, Screen back) {
    lv_obj_t *head = row(body, 6);
    lv_obj_set_width(head, lv_pct(100));
    iconButton(head, ICON_ARROW_LEFT, 28, goEvent, back);
    label(head, title, &font_800_14, theme().t1);
}

static lv_obj_t *list(lv_obj_t *body) {
    lv_obj_t *l = column(body, 4);
    lv_obj_set_width(l, lv_pct(100));
    return l;
}

static lv_obj_t *item(lv_obj_t *parent) {
    lv_obj_t *r = card(parent, LV_FLEX_FLOW_ROW);
    lv_obj_set_size(r, lv_pct(100), 34);
    lv_obj_set_flex_align(r, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(r, 8, 0);
    lv_obj_set_style_pad_column(r, 6, 0);
    return r;
}

static void itemName(lv_obj_t *r, const char *name) {
    grow(clampLabel(r, name, &font_700_12, theme().t1, 1));
}

static lv_obj_t *choice(lv_obj_t *r, const char *value, lv_event_cb_t cb) {
    lv_obj_t *b = row(r, 4);
    surface(b, theme().bg, theme().line2, 6);
    lv_obj_set_height(b, 24);
    lv_obj_set_style_pad_hor(b, 8, 0);
    label(b, value, &font_700_12, theme().t1);
    label(b, ICON_CHEVRON_RIGHT, &icons_12, theme().t4);
    onTap(b, cb);
    lv_obj_set_ext_click_area(b, 6);
    return b;
}

// ---- hub ----

static lv_obj_t *systemSummary;

static void hubSecond() {
    const SysInfo s = plat::sys();
    char text[32];
    snprintf(text, sizeof text, "%.0f °C · CPU %d%%", (double)s.tempC, s.cpuPct);
    lv_label_set_text(systemSummary, text);
}

static void hub(lv_obj_t *body) {
    const Theme &T = theme();
    lv_obj_t *grid = box(body, LV_FLEX_FLOW_ROW_WRAP, 6);
    lv_obj_set_width(grid, lv_pct(100));
    grow(grid);
    static const char *const ICONS[6] = {ICON_SUN_MEDIUM, ICON_GLOBE, ICON_REFRESH_CW, ICON_WIFI, ICON_CPU, ICON_WRENCH};
    const char *const NAMES[6] = {tx("Display", "Tela", "Pantalla"), tx("Language & money", "Idioma e moeda", "Idioma y moneda"),
                                  tx("Data", "Dados", "Datos"), tx("Connection", "Conexão", "Conexión"),
                                  tx("System", "Sistema", "Sistema"), tx("Advanced", "Avançado", "Avanzado")};
    static const Screen TARGET[6] = {SCR_SET_DISPLAY, SCR_SET_REGION, SCR_SET_DATA, SCR_SET_CONNECTION,
                                     SCR_SET_SYSTEM, SCR_SET_ADVANCED};
    char values[6][64];
    const NetInfo n = plat::net();
    snprintf(values[0], 64, "%s", themeName(T));
    snprintf(values[1], 64, "%s · %s", tr().name, currencySymbol());
    snprintf(values[2], 64, tx("%s · %d assets", "%s · %d ativos", "%s · %d activos"), INTERVALS[settings.interval], followedCount());
    snprintf(values[3], 64, "%s · %s", settings.ssid, n.ip);
    values[4][0] = 0;
    snprintf(values[5], 64, "%s", tx("Restart, erase all", "Reiniciar, apagar tudo", "Reiniciar, borrar todo"));

    const int w = ((int)lv_display_get_horizontal_resolution(nullptr) - 16 - 6) / 2;
    const int h = ((int)lv_display_get_vertical_resolution(nullptr) - 26 - 16 - 12) / 3;
    for (int i = 0; i < 6; i++) {
        lv_obj_t *t = card(grid);
        lv_obj_set_size(t, w, h);
        lv_obj_set_style_pad_hor(t, 8, 0);
        lv_obj_set_style_pad_ver(t, 6, 0);
        lv_obj_set_flex_align(t, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_t *top = row(t);
        lv_obj_set_width(top, lv_pct(100));
        lv_obj_set_flex_align(top, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        label(top, ICONS[i], &icons_16, T.acc);
        label(top, ICON_CHEVRON_RIGHT, &icons_12, T.t4);
        lv_obj_t *text = column(t);
        lv_obj_set_width(text, lv_pct(100));
        wrapLabel(text, NAMES[i], &font_700_12, T.t1, lv_pct(100));
        lv_obj_t *v = clampLabel(text, values[i], &font_500_10, T.t4, 1);
        if (i == 4) systemSummary = v;
        onTap(t, goEvent, TARGET[i]);
    }
    hubSecond();
    onSecond = hubSecond;
}

// ---- areas ----

static void display(lv_obj_t *body) {
    const Theme &T = theme();
    header(body, tx("Display", "Tela", "Pantalla"), SCR_SETTINGS);
    lv_obj_t *l = list(body);

    lv_obj_t *bri = item(l);
    itemName(bri, tr().bri);
    auto adjust = [](lv_event_t *e) {
        int v = settings.brightness + tapArg(e);
        settings.brightness = v < 10 ? 10 : v > 100 ? 100 : v;
        plat::applyBrightness();
        changed();
    };
    iconButton(bri, ICON_MINUS, 24, adjust, -10);
    progress(bri, 56, 6, settings.brightness, T.acc, T.line);
    iconButton(bri, ICON_PLUS, 24, adjust, 10);

    lv_obj_t *rot = item(l);
    itemName(rot, tr().rot);
    lv_obj_t *sw = row(rot);
    lv_obj_set_size(sw, 36, 20);
    lv_obj_set_style_bg_color(sw, col(settings.portrait ? T.acc : T.line2), 0);
    lv_obj_set_style_bg_opa(sw, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(sw, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_pad_all(sw, 2, 0);
    if (settings.portrait) lv_obj_set_flex_align(sw, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    dot(sw, 16, 16, T.t1);
    onTap(sw, [](lv_event_t *) {
        settings.portrait = !settings.portrait;
        plat::applyRotation();
        changed();
    });
    lv_obj_set_ext_click_area(sw, 8);

    lv_obj_t *th = item(l);
    itemName(th, tr().theme);
    lv_obj_t *b = choice(th, themeName(T), [](lv_event_t *) { uiShow(SCR_THEMES); });
    lv_obj_t *swatch = dot(b, 8, 8, T.acc);
    lv_obj_move_to_index(swatch, 0);
}

static void region(lv_obj_t *body) {
    header(body, tx("Language & currency", "Idioma e moeda", "Idioma y moneda"), SCR_SETTINGS);
    lv_obj_t *l = list(body);
    lv_obj_t *lang = item(l);
    itemName(lang, tr().lang);
    choice(lang, tr().name, [](lv_event_t *) {
        settings.lang = (settings.lang + 1) % 3;
        changed();
    });
    lv_obj_t *cur = item(l);
    itemName(cur, tr().cur);
    choice(cur, CURRENCIES[settings.currency], [](lv_event_t *) {
        settings.currency = (settings.currency + 1) % 3;
        changed();
    });
}

static void data(lv_obj_t *body) {
    const Theme &T = theme();
    header(body, tx("Data", "Dados", "Datos"), SCR_SETTINGS);
    lv_obj_t *l = list(body);
    lv_obj_t *upd = item(l);
    itemName(upd, tr().upd);
    choice(upd, INTERVALS[settings.interval], [](lv_event_t *) {
        settings.interval = (settings.interval + 1) % 4;
        changed();
    });
    lv_obj_t *st = item(l);
    itemName(st, tx("Stocks", "Ações", "Acciones"));
    char text[24];
    snprintf(text, sizeof text, tx("%d assets", "%d ativos", "%d activos"), followedCount());
    label(st, text, &font_700_12, T.t3);
    lv_obj_t *city = item(l);
    itemName(city, tx("City", "Cidade", "Ciudad"));
    label(city, settings.city, &font_700_12, T.t3);

    lv_obj_t *link = row(body, 4);
    lv_obj_set_height(link, 28);
    label(link, ICON_SMARTPHONE, &icons_12, T.acc);
    label(link, tx("Edit stocks and city on phone", "Editar ações e cidade no celular", "Editar acciones y ciudad"), &font_700_12, T.acc);
    onTap(link, goEvent, SCR_SET_CONNECTION);
}

static void connection(lv_obj_t *body) {
    const Theme &T = theme();
    const NetInfo n = plat::net();
    header(body, tx("Connection", "Conexão", "Conexión"), SCR_SETTINGS);

    lv_obj_t *phone = row(body, 8);
    lv_obj_set_width(phone, lv_pct(100));
    surface(phone, T.sel, T.sl);
    lv_obj_set_style_pad_hor(phone, 8, 0);
    lv_obj_set_style_pad_ver(phone, 6, 0);
    char url[32];
    snprintf(url, sizeof url, "http://%s/", n.ip);
    qrCode(phone, url, 48);
    lv_obj_t *text = column(phone, 1);
    grow(text);
    wrapLabel(text, tx("To edit stocks and city, open on your phone (same network):", "Para editar ações e cidade, abra no celular (mesma rede):", "Para editar acciones y ciudad, abre en el móvil (misma red):"), &font_500_10, T.t3, lv_pct(100));
    label(text, n.ip, &font_800_14, T.acc);

    lv_obj_t *wifi = item(body);
    label(wifi, ICON_WIFI, &icons_14, T.up);
    itemName(wifi, settings.ssid);
    label(wifi, n.rssi > -60   ? tx("good signal", "sinal bom", "buena señal")
                : n.rssi > -75 ? tx("fair signal", "sinal médio", "señal media")
                               : tx("weak signal", "sinal fraco", "señal débil"), &font_700_12, T.t3);

    lv_obj_t *reopen = item(body);
    lv_obj_set_height(reopen, 36);
    label(reopen, ICON_ROTATE_CCW, &icons_14, T.acc);
    lv_obj_t *t = column(reopen);
    grow(t);
    label(t, tx("Reopen setup", "Reabrir configuração", "Reabrir configuración"), &font_700_12, T.t1);
    clampLabel(t, tx("Change Wi-Fi, keep your settings", "Trocar Wi-Fi sem apagar seus ajustes", "Cambiar Wi-Fi sin borrar tus ajustes"), &font_500_10, T.t4, 1);
    label(reopen, ICON_CHEVRON_RIGHT, &icons_12, T.t4);
    onTap(reopen, [](lv_event_t *) {
        ui.reconf = true;
        plat::startSetup();
    });
}

// ---- system ----

constexpr int HISTORY = 30;
static float history[3][HISTORY];
static int samples = 0;
static lv_obj_t *sysValue[3], *sysFill[3], *sysChart[3], *uptime, *signalLabel;

static void systemSecond() {
    const Theme &T = theme();
    const SysInfo s = plat::sys();
    const float v[3] = {s.tempC, (float)s.memUsedKb, (float)s.cpuPct};
    if (samples == HISTORY) {
        for (auto &h : history)
            for (int i = 1; i < HISTORY; i++) h[i - 1] = h[i];
        samples--;
    }
    for (int m = 0; m < 3; m++) history[m][samples] = v[m];
    samples++;

    const int pct[3] = {(int)(s.tempC * 100 / 85), s.memTotalKb ? s.memUsedKb * 100 / s.memTotalKb : 0, s.cpuPct};
    const uint32_t color[3] = {s.tempC < 60 ? T.up : s.tempC < 75 ? T.acc : T.down,
                               pct[1] < 75 ? T.up : pct[1] < 90 ? T.acc : T.down,
                               pct[2] < 70 ? T.up : pct[2] < 90 ? T.acc : T.down};
    char text[24];
    for (int m = 0; m < 3; m++) {
        if (m == 0) snprintf(text, sizeof text, "%.0f °C", (double)s.tempC);
        else if (m == 1) snprintf(text, sizeof text, "%d KB", s.memUsedKb);
        else snprintf(text, sizeof text, "%d%%", s.cpuPct);
        lv_label_set_text(sysValue[m], text);
        lv_obj_set_width(sysFill[m], lv_pct(pct[m] > 100 ? 100 : pct[m]));
        lv_obj_set_style_bg_color(sysFill[m], col(color[m]), 0);
        chartSet(sysChart[m], history[m], samples);
    }
    snprintf(text, sizeof text, "%ud %uh %um", (unsigned)(s.uptimeS / 86400), (unsigned)(s.uptimeS / 3600 % 24),
             (unsigned)(s.uptimeS / 60 % 60));
    lv_label_set_text(uptime, text);
    snprintf(text, sizeof text, "%d dBm", plat::net().rssi);
    lv_label_set_text(signalLabel, text);
}

static void systemInfo(lv_obj_t *body) {
    const Theme &T = theme();
    header(body, tx("System", "Sistema", "Sistema"), SCR_SETTINGS);
    lv_obj_t *cards = box(body, LV_FLEX_FLOW_ROW_WRAP, 6);
    lv_obj_set_width(cards, lv_pct(100));
    const int width = (int)lv_display_get_horizontal_resolution(nullptr) - 16;
    const int w = portrait() ? (width - 6) / 2 : (width - 12) / 3;
    static const char *const ICONS[3] = {ICON_THERMOMETER, ICON_MEMORY_STICK, ICON_CPU};
    const char *const NAMES[3] = {tx("Temp.", "Temperatura", "Temperatura"), tx("Memory", "Memória", "Memoria"),
                                  tx("Processor", "Processador", "Procesador")};
    char sub[3][32];
    snprintf(sub[0], 32, "%s", tx("limit 85 °C", "limite 85 °C", "límite 85 °C"));
    snprintf(sub[1], 32, tx("of %d KB", "de %d KB", "de %d KB"), plat::sys().memTotalKb);
    snprintf(sub[2], 32, "240 MHz");
    for (int m = 0; m < 3; m++) {
        lv_obj_t *c = card(cards);
        lv_obj_set_width(c, w);
        lv_obj_set_style_pad_hor(c, 8, 0);
        lv_obj_set_style_pad_ver(c, 6, 0);
        lv_obj_set_style_pad_row(c, portrait() ? 1 : 3, 0);
        lv_obj_t *head = row(c, 4);
        label(head, ICONS[m], &icons_10, T.t4);
        label(head, NAMES[m], &font_700_10, T.t4);
        sysValue[m] = label(c, "", &font_800_16, T.t1);
        wrapLabel(c, sub[m], &font_500_10, T.t4, lv_pct(100));
        lv_obj_t *bar = progress(c, lv_pct(100), 4, 0, T.up, T.line);
        sysFill[m] = lv_obj_get_child(bar, 0);
        sysChart[m] = chart(c, T.up, 2, false);
        lv_obj_set_size(sysChart[m], lv_pct(100), 16);
    }
    lv_obj_t *foot = box(body, LV_FLEX_FLOW_ROW_WRAP, 10);
    lv_obj_set_width(foot, lv_pct(100));
    lv_obj_set_style_pad_row(foot, 4, 0);
    auto pair = [&](const char *key, const char *value) {
        lv_obj_t *r = row(foot, 4);
        label(r, key, &font_500_10, T.t4);
        return label(r, value, &font_700_10, T.t2);
    };
    uptime = pair(tx("Up for", "Ligado há", "Encendido"), "");
    signalLabel = pair("Wi-Fi", "");
    pair("Firmware", "1.0.0");
    samples = 0;
    systemSecond();
    onSecond = systemSecond;
}

static void advanced(lv_obj_t *body) {
    const Theme &T = theme();
    header(body, tx("Advanced", "Avançado", "Avanzado"), SCR_SETTINGS);
    if (!ui.confirmReset) {
        lv_obj_t *l = list(body);
        lv_obj_t *restart = item(l);
        label(restart, ICON_POWER, &icons_14, T.acc);
        itemName(restart, tx("Restart bura", "Reiniciar o bura", "Reiniciar bura"));
        onTap(restart, [](lv_event_t *) { plat::restart(); });

        lv_obj_t *wipe = item(l);
        lv_obj_set_height(wipe, 36);
        lv_obj_set_style_border_color(wipe, col(T.down), 0);
        label(wipe, ICON_TRASH_2, &icons_14, T.down);
        lv_obj_t *t = column(wipe);
        grow(t);
        label(t, tx("Erase all and start over", "Apagar tudo e recomeçar", "Borrar todo y empezar"), &font_700_12, T.down);
        label(t, tx("Back to first-time setup", "Volta ao primeiro uso", "Vuelve al primer uso"), &font_500_10, T.t4);
        onTap(wipe, [](lv_event_t *) {
            ui.confirmReset = true;
            uiShow(SCR_SET_ADVANCED);
        });
        return;
    }
    lv_obj_t *wrap = column(body);
    lv_obj_set_width(wrap, lv_pct(100));
    grow(wrap);
    center(wrap);
    lv_obj_t *dialog = card(wrap);
    lv_obj_set_width(dialog, portrait() ? lv_pct(100) : 260);
    lv_obj_set_style_border_color(dialog, col(T.line2), 0);
    lv_obj_set_style_radius(dialog, 12, 0);
    lv_obj_set_style_pad_all(dialog, 10, 0);
    lv_obj_set_style_pad_row(dialog, 6, 0);
    label(dialog, tx("Erase everything?", "Apagar tudo?", "¿Borrar todo?"), &font_800_14, T.t1);
    wrapLabel(dialog,
              tx("Wi-Fi, stocks, city and preferences will be erased. bura goes back to first-time setup.",
                 "Wi-Fi, ações, cidade e preferências serão apagados. O bura volta ao primeiro uso.",
                 "Se borrarán Wi-Fi, acciones, ciudad y preferencias. bura vuelve al primer uso."),
              &font_500_12, T.t3, lv_pct(100));
    lv_obj_t *r = row(dialog, 6);
    lv_obj_set_width(r, lv_pct(100));
    lv_obj_t *yes = button(r, tx("Yes, Erase", "Sim, Apagar", "Sí, Borrar"), true, 32, [](lv_event_t *) { plat::factoryReset(); });
    surface(yes, T.down, T.down);
    lv_obj_set_style_text_color(lv_obj_get_child(yes, 0), lv_color_white(), 0);
    grow(yes);
    grow(button(r, tx("Cancel", "Cancelar", "Cancelar"), false, 32, [](lv_event_t *) {
        ui.confirmReset = false;
        uiShow(SCR_SET_ADVANCED);
    }));
}

static void themes(lv_obj_t *body) {
    header(body, tr().theme, SCR_SET_DISPLAY);
    lv_obj_t *grid = box(body, LV_FLEX_FLOW_ROW_WRAP, 6);
    lv_obj_set_width(grid, lv_pct(100));
    grow(grid);
    const int cols = portrait() ? 2 : 3, rows = (THEME_COUNT + cols - 1) / cols;
    const int w = ((int)lv_display_get_horizontal_resolution(nullptr) - 16 - 6 * (cols - 1)) / cols;
    const int h = ((int)lv_display_get_vertical_resolution(nullptr) - 26 - 16 - 28 - 6 - 6 * (rows - 1)) / rows;
    for (int i = 0; i < THEME_COUNT; i++) {
        const Theme &T = THEMES[i];
        const bool on = i == settings.theme;
        lv_obj_t *t = column(grid, 2);
        surface(t, T.bg, on ? T.acc : T.line);
        lv_obj_set_style_border_width(t, 2, 0);
        lv_obj_set_size(t, w, h);
        lv_obj_set_style_pad_hor(t, 6, 0);
        lv_obj_set_style_pad_ver(t, 3, 0);
        lv_obj_set_flex_align(t, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_t *name = row(t, 4);
        lv_obj_set_width(name, lv_pct(100));
        grow(clampLabel(name, themeName(T), &font_700_10, T.t1, 1));
        if (on) label(name, ICON_CHECK, &icons_10, T.t1);
        lv_obj_t *swatch = row(t, 3);
        lv_obj_set_width(swatch, lv_pct(100));
        lv_obj_set_style_bg_color(swatch, col(T.card), 0);
        lv_obj_set_style_bg_opa(swatch, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(swatch, 4, 0);
        lv_obj_set_style_pad_all(swatch, 3, 0);
        grow(dot(swatch, 10, 6, T.acc));
        dot(swatch, 6, 6, T.up);
        dot(swatch, 6, 6, T.down);
        onTap(t, [](lv_event_t *e) {
            settings.theme = tapArg(e);
            changed();
        }, i);
    }
}

void buildSettings(lv_obj_t *body) {
    switch (ui.screen) {
    case SCR_SETTINGS: hub(body); break;
    case SCR_SET_DISPLAY: display(body); break;
    case SCR_SET_REGION: region(body); break;
    case SCR_SET_DATA: data(body); break;
    case SCR_SET_CONNECTION: connection(body); break;
    case SCR_SET_SYSTEM: systemInfo(body); break;
    case SCR_SET_ADVANCED: advanced(body); break;
    case SCR_THEMES: themes(body); break;
    default: break;
    }
}
