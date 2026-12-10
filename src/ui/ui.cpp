// Screen routing and the top bar with its icon tabs.
#include <math.h>
#include <stdio.h>
#include <time.h>
#include "../data.h"
#include "screens.h"

UiState ui;
void (*onSecond)() = nullptr;
void (*onData)() = nullptr;

static lv_obj_t *clockLabel = nullptr;
static bool pending = false;

int followedCount() {
    int n = 0;
    for (int i = 0; i < STOCK_COUNT; i++) n += (settings.stocks >> i) & 1;
    return n;
}

int followed(int n) {
    for (int i = 0; i < STOCK_COUNT; i++)
        if ((settings.stocks >> i) & 1 && n-- == 0) return i;
    return 0;
}

float inCurrency(int stock, float value) {
    if (!STOCKS[stock].money || !(settings.currency % 3)) return value;
    const float rate = settings.currency % 3 == 1 ? RATES.usd : RATES.eur;
    return rate > 0 ? value / rate : NAN;
}

const char *currencySymbol() {
    static const char *const SYM[3] = {"R$", "US$", "€"};
    return SYM[settings.currency % 3];
}

static void clockText(char *out, size_t n) {
    const time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    snprintf(out, n, "%d:%02d", t.tm_hour, t.tm_min);
}

void goEvent(lv_event_t *e) { uiShow((Screen)tapArg(e)); }

void changed() {
    plat::save();
    uiShow(ui.screen);
}

static int tabOf(Screen s) {
    switch (s) {
    case SCR_DASHBOARD: return 0;
    case SCR_STOCKS:
    case SCR_DETAIL: return 1;
    case SCR_NEWS:
    case SCR_NEWS_DETAIL: return 2;
    case SCR_WEATHER: return 3;
    default: return 4;
    }
}

static void topBar(lv_obj_t *root) {
    const Theme &T = theme();
    lv_obj_t *bar = row(root, 6);
    lv_obj_set_size(bar, lv_pct(100), 26);
    lv_obj_set_style_bg_color(bar, col(T.bar), 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(bar, col(T.line), 0);
    lv_obj_set_style_border_width(bar, 1, 0);
    lv_obj_set_style_border_side(bar, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_pad_left(bar, 8, 0);

    owl(bar, 1, true);
    // The dashboard already shows a large clock.
    if (ui.screen != SCR_DASHBOARD) {
        char now[8];
        clockText(now, sizeof now);
        clockLabel = label(bar, now, &font_700_12, T.t1);
    }
    grow(box(bar, LV_FLEX_FLOW_ROW));
    if (!ui.online) label(bar, ICON_WIFI_OFF, &icons_12, T.down);

    static const char *const ICONS[5] = {ICON_LAYOUT_GRID, ICON_TRENDING_UP, ICON_NEWSPAPER, ICON_CLOUD_SUN,
                                         ICON_SETTINGS};
    static const Screen TARGET[5] = {SCR_DASHBOARD, SCR_STOCKS, SCR_NEWS, SCR_WEATHER, SCR_SETTINGS};
    lv_obj_t *tabs = row(bar);
    lv_obj_set_height(tabs, lv_pct(100));
    for (int i = 0; i < 5; i++) {
        const bool on = i == tabOf(ui.screen);
        lv_obj_t *tab = row(tabs);
        center(tab);
        lv_obj_set_size(tab, 30, lv_pct(100));
        lv_obj_set_style_bg_color(tab, col(on ? T.sel : T.bar), 0);
        lv_obj_set_style_bg_opa(tab, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(tab, col(on ? T.acc : T.bar), 0);
        lv_obj_set_style_border_width(tab, 2, 0);
        lv_obj_set_style_border_side(tab, LV_BORDER_SIDE_BOTTOM, 0);
        label(tab, ICONS[i], &icons_14, on ? T.acc : T.t4);
        onTap(tab, goEvent, TARGET[i]);
        lv_obj_set_ext_click_area(tab, 6);
    }
}

static void rebuild(void *) {
    pending = false;
    onSecond = nullptr;
    onData = nullptr;
    clockLabel = nullptr;
    const Theme &T = theme();
    lv_obj_t *scr = lv_screen_active();
    static Screen drawn = SCR_BOOT;
    const int scroll = ui.list && drawn == ui.screen ? lv_obj_get_scroll_y(ui.list) : 0;
    drawn = ui.screen;
    ui.list = nullptr;
    lv_obj_clean(scr);
    lv_obj_remove_style_all(scr);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(scr, col(T.bg), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(scr, col(T.t1), 0);

    lv_obj_t *root = column(scr);
    lv_obj_set_size(root, lv_pct(100), lv_pct(100));

    if (ui.screen < SCR_DASHBOARD) {
        buildSetup(root);
        return;
    }
    topBar(root);
    lv_obj_t *body = column(root, 6);
    lv_obj_set_width(body, lv_pct(100));
    grow(body);
    lv_obj_set_style_pad_all(body, 8, 0);
    buildContent(body);
    if (ui.list && scroll > 0) {
        lv_obj_update_layout(scr);
        lv_obj_scroll_to_y(ui.list, scroll, LV_ANIM_OFF);
    }
}

void uiShow(Screen s) {
    if (s != SCR_SET_ADVANCED) ui.confirmReset = false;
    ui.screen = s;
    // Deferred: the object that raised the current event may be deleted.
    if (!pending) {
        pending = true;
        lv_async_call(rebuild, nullptr);
    }
}

Screen uiScreen() { return ui.screen; }

void uiSetOnline(bool online) {
    if (online == ui.online) return;
    ui.online = online;
    if (ui.screen >= SCR_DASHBOARD) uiShow(online ? ui.screen : SCR_OFFLINE);
    else if (online && ui.screen == SCR_OFFLINE) uiShow(SCR_DASHBOARD);
}

void uiDataChanged(int what) {
    int shown = 0;
    switch (ui.screen) {
    case SCR_DASHBOARD: shown = DATA_QUOTES | DATA_WEATHER | DATA_NEWS; break;
    case SCR_STOCKS:
    case SCR_DETAIL: shown = DATA_QUOTES; break;
    case SCR_NEWS:
    case SCR_NEWS_DETAIL: shown = DATA_NEWS; break;
    case SCR_WEATHER: shown = DATA_WEATHER; break;
    default: break;
    }
    // A rebuild restarts scrolling text and can swallow a tap: only when needed.
    if (!(what & shown) || pending) return;
    if (onData) onData();
    else uiShow(ui.screen);
}

bool uiDetail(int *stock, int *period) {
    *stock = ui.stock;
    *period = ui.period;
    return ui.screen == SCR_DETAIL;
}

void uiSetReconfiguring(bool on) { ui.reconf = on; }

void uiSetPortalStep(int step) {
    if (step == ui.portalStep) return;
    ui.portalStep = step;
    if (ui.screen == SCR_SETUP_PHONE) uiShow(ui.screen);
}

void uiSetBootProgress(int stage) {
    ui.bootStage = stage;
    if (ui.screen == SCR_BOOT) uiShow(ui.screen);
}

void uiBegin() {
    lv_timer_create(
        [](lv_timer_t *) {
            if (clockLabel) {
                char now[8];
                clockText(now, sizeof now);
                lv_label_set_text(clockLabel, now);
            }
            if (onSecond) onSecond();
        },
        1000, nullptr);
}
