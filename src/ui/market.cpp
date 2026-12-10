// Dashboard, stocks, news and weather.
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "../data.h"
#include "screens.h"

static int width() { return (int)lv_display_get_horizontal_resolution(nullptr) - 16; }

static uint32_t changeColor(int s) {
    return !STOCKS[s].valid ? theme().t4 : STOCKS[s].change >= 0 ? theme().up : theme().down;
}

static const char *const NONE = "\xE2\x80\x94";

static void changeText(char *out, size_t n, int s) {
    if (STOCKS[s].valid) formatPercent(out, n, STOCKS[s].change);
    else snprintf(out, n, "%s", NONE);
}

// Centered note for a screen whose data has not arrived.
static void waiting(lv_obj_t *parent, const char *text) {
    lv_obj_t *c = column(parent);
    lv_obj_set_width(c, lv_pct(100));
    grow(c);
    center(c);
    label(c, text, &font_500_12, theme().t3);
}

static void priceText(char *out, size_t n, int s, bool withUnit) {
    char num[20];
    const float value = STOCKS[s].valid ? inCurrency(s, STOCKS[s].price) : NAN;
    formatNumber(num, sizeof num, value, STOCKS[s].decimals);
    if (!withUnit || isnan(value)) snprintf(out, n, "%s", num);
    else if (STOCKS[s].money) snprintf(out, n, "%s %s", currencySymbol(), num);
    else snprintf(out, n, "%s pts", num);
}

static void divider(lv_obj_t *o, lv_border_side_t side) {
    lv_obj_set_style_border_color(o, col(theme().line), 0);
    lv_obj_set_style_border_width(o, 1, 0);
    lv_obj_set_style_border_side(o, side, 0);
}

static void scrolls(lv_obj_t *o) {
    lv_obj_add_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_scroll_dir(o, LV_DIR_VER);
}

static const char *loadingNews() { return tx("Loading news…", "Carregando notícias…", "Cargando noticias…"); }

// ---- dashboard ----

static lv_obj_t *bigClock, *bigDate, *tiles, *headline, *skyIcon, *skyTemp;
static char headlineShown[sizeof News::title];
static int headlineLeft; // seconds until the next story

static void dateText(char *out, size_t n) {
    static const char *const DAYS[3][7] = {
        {"domingo", "segunda", "terça", "quarta", "quinta", "sexta", "sábado"},
        {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"},
        {"domingo", "lunes", "martes", "miércoles", "jueves", "viernes", "sábado"}};
    static const char *const MONTHS[3][12] = {
        {"janeiro", "fevereiro", "março", "abril", "maio", "junho", "julho", "agosto", "setembro", "outubro", "novembro", "dezembro"},
        {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"},
        {"enero", "febrero", "marzo", "abril", "mayo", "junio", "julio", "agosto", "septiembre", "octubre", "noviembre", "diciembre"}};
    const time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    const int l = settings.lang % 3;
    if (l == 1) snprintf(out, n, "%s, %s %d", DAYS[l][t.tm_wday], MONTHS[l][t.tm_mon], t.tm_mday);
    else snprintf(out, n, "%s, %d de %s", DAYS[l][t.tm_wday], t.tm_mday, MONTHS[l][t.tm_mon]);
}

static void updateClock() {
    const time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    char text[48];
    snprintf(text, sizeof text, "%d:%02d", t.tm_hour, t.tm_min);
    lv_label_set_text(bigClock, text);
    dateText(text, sizeof text);
    lv_label_set_text(bigDate, text);
}

static void openStock(lv_event_t *e) {
    ui.stock = tapArg(e);
    ui.period = 0;
    uiShow(SCR_DETAIL);
}

static void fillTiles() {
    const Theme &T = theme();
    lv_obj_clean(tiles);
    const int per = portrait() ? 2 : 3, total = followedCount();
    const int shown = total < per ? total : per;
    for (int k = 0; k < shown; k++) {
        const int s = followed((ui.tileOffset + k) % total);
        lv_obj_t *t = card(tiles);
        lv_obj_set_height(t, 40);
        grow(t);
        lv_obj_set_style_pad_hor(t, 8, 0);
        lv_obj_set_style_pad_row(t, 2, 0);
        lv_obj_set_flex_align(t, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_t *head = row(t);
        lv_obj_set_width(head, lv_pct(100));
        lv_obj_set_flex_align(head, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
        label(head, STOCKS[s].ticker, &font_700_10, T.t3);
        char text[24];
        changeText(text, sizeof text, s);
        label(head, text, &font_700_10, changeColor(s));
        priceText(text, sizeof text, s, false);
        label(t, text, &font_700_12, T.t1);
        onTap(t, openStock, s);
    }
}

// One story at a time. A long title stays until it has scrolled all the way.
static void fillHeadline() {
    const Theme &T = theme();
    lv_obj_clean(headline);
    if (ui.headline >= newsCount) ui.headline = 0;
    const char *text = newsCount ? NEWS[ui.headline].title : loadingNews();
    snprintf(headlineShown, sizeof headlineShown, "%s", newsCount ? text : "");
    if (newsCount) label(headline, NEWS[ui.headline].time, &font_700_10, T.acc);
    grow(marquee(headline, text, &font_500_12, T.t1));
    lv_point_t size;
    lv_text_get_size(&size, text, &font_500_12, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_EXPAND);
    const bool scrolls = size.x > width() - 46; // beside the time
    headlineLeft = scrolls ? size.x / 20 + 4 : 8; // pause, full turn, margin
}

static void fillWeather() {
    char temp[8];
    snprintf(temp, sizeof temp, "%d°", WEATHER.temp);
    lv_label_set_text(skyIcon, WEATHER.valid ? weatherIcon(WEATHER.code) : ICON_CLOUD_SUN);
    lv_label_set_text(skyTemp, WEATHER.valid ? temp : NONE);
}

static void dashboardData() {
    fillTiles();
    fillWeather();
    // Leave a headline that did not change where it is in its scroll.
    if (strcmp(headlineShown, newsCount && ui.headline < newsCount ? NEWS[ui.headline].title : "")) fillHeadline();
}

static void dashboardSecond() {
    updateClock();
    if (newsCount > 1 && --headlineLeft <= 0) {
        ui.headline = (ui.headline + 1) % newsCount;
        fillHeadline();
    }
    static int seconds = 0;
    if (++seconds % 4 || followedCount() == 0) return;
    ui.tileOffset = (ui.tileOffset + (portrait() ? 2 : 3)) % followedCount();
    fillTiles();
}

static void dashboard(lv_obj_t *body) {
    const Theme &T = theme();
    lv_obj_set_style_pad_row(body, 8, 0);
    lv_obj_t *top = column(body, 4);
    lv_obj_set_width(top, lv_pct(100));
    grow(top);
    center(top);
    bigClock = label(top, "", &font_800_48, T.t1);
    lv_obj_t *info = row(top, 8);
    bigDate = label(info, "", &font_500_12, T.t3);
    dot(info, 1, 12, T.line2);
    lv_obj_t *w = row(info, 4);
    skyIcon = label(w, "", &icons_14, T.acc);
    skyTemp = label(w, "", &font_700_12, T.t1);
    fillWeather();
    onTap(info, goEvent, SCR_WEATHER);
    lv_obj_set_ext_click_area(info, 8);
    updateClock();

    tiles = box(body, LV_FLEX_FLOW_ROW, 6);
    lv_obj_set_width(tiles, lv_pct(100));
    fillTiles();

    headline = row(body, 8);
    lv_obj_set_size(headline, lv_pct(100), 28);
    lv_obj_set_style_pad_hor(headline, 4, 0);
    divider(headline, LV_BORDER_SIDE_TOP);
    fillHeadline();
    onTap(headline, [](lv_event_t *) {
        if (!newsCount) return uiShow(SCR_NEWS);
        ui.news = ui.headline;
        uiShow(SCR_NEWS_DETAIL);
    });
    onSecond = dashboardSecond;
    onData = dashboardData;
}

// ---- stocks ----

static void stocks(lv_obj_t *body) {
    const Theme &T = theme();
    lv_obj_t *list = column(body);
    lv_obj_set_width(list, lv_pct(100));
    grow(list);
    scrolls(list);
    ui.list = list;
    for (int n = 0; n < followedCount(); n++) {
        const int s = followed(n);
        lv_obj_t *r = row(list, 8);
        lv_obj_set_size(r, lv_pct(100), 30);
        lv_obj_set_style_pad_hor(r, 4, 0);
        divider(r, LV_BORDER_SIDE_BOTTOM);
        lv_obj_t *name = column(r);
        lv_obj_set_style_pad_row(name, -3, 0); // two lines inside a 30 px row
        grow(name);
        label(name, STOCKS[s].ticker, &font_700_14, T.t1);
        clampLabel(name, STOCKS[s].name, &font_500_10, T.t4, 1);

        lv_obj_t *spark = chart(r, changeColor(s), 2, false);
        lv_obj_set_size(spark, 44, 16);
        chartSet(spark, STOCKS[s].spark, STOCKS[s].sparkCount);

        lv_obj_t *price = column(r);
        lv_obj_set_width(price, 62);
        lv_obj_set_style_pad_row(price, -2, 0);
        lv_obj_set_flex_align(price, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
        char text[24];
        priceText(text, sizeof text, s, false);
        label(price, text, &font_700_12, T.t1);
        changeText(text, sizeof text, s);
        label(price, text, &font_700_10, changeColor(s));
        onTap(r, openStock, s);
        lv_obj_add_flag(r, LV_OBJ_FLAG_SCROLL_CHAIN_VER);
    }
}

static void detail(lv_obj_t *body) {
    const Theme &T = theme();
    if (ui.stock >= stockCount) ui.stock = 0; // the list changed from the phone
    const int s = ui.stock;
    lv_obj_t *head = row(body, 6);
    lv_obj_set_width(head, lv_pct(100));
    iconButton(head, ICON_ARROW_LEFT, 28, goEvent, SCR_STOCKS);
    lv_obj_t *name = column(head);
    grow(name);
    label(name, STOCKS[s].ticker, &font_800_14, T.t1);
    clampLabel(name, STOCKS[s].name, &font_500_10, T.t4, 1);
    lv_obj_t *price = column(head);
    lv_obj_set_flex_align(price, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    char text[32], change[24];
    priceText(text, sizeof text, s, true);
    label(price, text, &font_800_16, T.t1);
    changeText(change, sizeof change, s);
    snprintf(text, sizeof text, "%s %s", change, tx("today", "hoje", "hoy"));
    label(price, text, &font_700_10, changeColor(s));

    lv_obj_t *panel = card(body);
    lv_obj_set_width(panel, lv_pct(100));
    grow(panel);
    lv_obj_set_style_pad_all(panel, 6, 0);
    lv_obj_set_style_pad_row(panel, 4, 0);
    lv_obj_t *periods = row(panel, 4);
    lv_obj_set_width(periods, lv_pct(100));
    static const char *const PERIODS[4] = {"1D", "5D", "1M", "1A"};
    for (int i = 0; i < 4; i++) {
        const bool on = i == ui.period;
        lv_obj_t *p = row(periods);
        center(p);
        surface(p, on ? T.acc : T.card, on ? T.acc : T.line2, LV_RADIUS_CIRCLE);
        lv_obj_set_height(p, 22);
        grow(p);
        label(p, PERIODS[i], &font_700_10, on ? T.onacc : T.t2);
        onTap(p, [](lv_event_t *e) {
            ui.period = tapArg(e);
            uiShow(SCR_DETAIL);
        }, i);
        lv_obj_set_ext_click_area(p, 4);
    }
    // Today's line is already here from the list; longer ranges arrive on demand.
    const float *series = nullptr;
    int count = 0;
    if (HISTORY.stock == s && HISTORY.period == ui.period) series = HISTORY.values, count = HISTORY.count;
    else if (ui.period == 0) series = STOCKS[s].spark, count = STOCKS[s].sparkCount;
    float converted[HISTORY_POINTS];
    for (int i = 0; i < count; i++) converted[i] = inCurrency(s, series[i]);
    if (count < 2 || isnan(converted[0])) waiting(panel, tx("Loading chart…", "Carregando gráfico…", "Cargando gráfico…"));
    else {
        lv_obj_t *c = chart(panel, changeColor(s), 2, true);
        lv_obj_set_width(c, lv_pct(100));
        grow(c);
        chartSet(c, converted, count);
    }

    const float raw[3] = {STOCKS[s].open, STOCKS[s].high, STOCKS[s].low};
    static const char *const STATS[3][3] = {{"Abertura", "Máxima", "Mínima"}, {"Open", "High", "Low"}, {"Apertura", "Máxima", "Mínima"}};
    lv_obj_t *stats = row(body, 6);
    lv_obj_set_width(stats, lv_pct(100));
    for (int i = 0; i < 3; i++) {
        lv_obj_t *st = card(stats);
        grow(st);
        lv_obj_set_style_pad_hor(st, 6, 0);
        lv_obj_set_style_pad_ver(st, 4, 0);
        label(st, STATS[settings.lang % 3][i], &font_500_10, T.t4);
        formatNumber(text, sizeof text, STOCKS[s].valid ? inCurrency(s, raw[i]) : NAN, STOCKS[s].decimals);
        label(st, text, &font_700_12, T.t1);
    }
}

// ---- news ----

static void news(lv_obj_t *body) {
    const Theme &T = theme();
    lv_obj_t *list = column(body);
    lv_obj_set_width(list, lv_pct(100));
    grow(list);
    scrolls(list);
    ui.list = list;
    if (!newsCount) waiting(list, loadingNews());
    for (int i = 0; i < newsCount; i++) {
        lv_obj_t *r = row(list, 8);
        lv_obj_set_width(r, lv_pct(100));
        lv_obj_set_style_pad_hor(r, 2, 0);
        lv_obj_set_style_pad_ver(r, 5, 0);
        divider(r, LV_BORDER_SIDE_BOTTOM);
        lv_obj_t *time = label(r, NEWS[i].time, &font_700_10, T.acc);
        lv_obj_set_width(time, 30);
        lv_obj_set_height(time, 2 * lv_font_get_line_height(&font_500_12));
        lv_obj_t *title = clampLabel(r, NEWS[i].title, &font_500_12, T.t1, 2);
        lv_obj_set_height(title, 2 * lv_font_get_line_height(&font_500_12));
        grow(title);
        label(r, ICON_CHEVRON_RIGHT, &icons_12, T.t4);
        onTap(r, [](lv_event_t *e) {
            ui.news = tapArg(e);
            uiShow(SCR_NEWS_DETAIL);
        }, i);
        lv_obj_add_flag(r, LV_OBJ_FLAG_SCROLL_CHAIN_VER);
    }
}

static void stepNews(lv_event_t *e) {
    if (newsCount) ui.news = (ui.news + tapArg(e) + newsCount) % newsCount;
    uiShow(SCR_NEWS_DETAIL);
}

static void newsDetail(lv_obj_t *body) {
    const Theme &T = theme();
    if (ui.news >= newsCount) ui.news = 0;
    const News &n = NEWS[ui.news];
    lv_obj_t *head = row(body, 6);
    lv_obj_set_width(head, lv_pct(100));
    iconButton(head, ICON_ARROW_LEFT, 28, goEvent, SCR_NEWS);
    grow(box(head, LV_FLEX_FLOW_ROW));
    iconButton(head, ICON_CHEVRON_LEFT, 28, stepNews, -1);
    char text[64];
    snprintf(text, sizeof text, "%d/%d", newsCount ? ui.news + 1 : 0, newsCount);
    label(head, text, &font_700_10, T.t3);
    iconButton(head, ICON_CHEVRON_RIGHT, 28, stepNews, 1);
    if (!newsCount) return waiting(body, loadingNews());

    lv_obj_t *band = column(body, 2);
    lv_obj_set_width(band, lv_pct(100));
    surface(band, T.acc, T.acc);
    lv_obj_set_style_pad_hor(band, 8, 0);
    lv_obj_set_style_pad_ver(band, 6, 0);
    snprintf(text, sizeof text, "%s · %s · %s", n.time, n.source, topicName(n.topic, settings.lang));
    label(band, text, &font_700_10, T.onacc);
    marquee(band, n.title, &font_800_14, T.onacc);

    lv_obj_t *rest = box(body, LV_FLEX_FLOW_ROW, 8);
    lv_obj_set_width(rest, lv_pct(100));
    grow(rest);
    lv_obj_t *summary = label(rest, n.summary, &font_500_12, T.t2);
    lv_label_set_long_mode(summary, LV_LABEL_LONG_DOT);
    grow(summary);
    // Trim the summary to the whole lines that fit, ending in "...".
    auto trim = [&] {
        lv_obj_update_layout(rest);
        const int line = lv_font_get_line_height(&font_500_12), room = lv_obj_get_height(rest);
        lv_obj_set_height(summary, room / line * line);
    };
    if (!n.url[0]) return trim();
    lv_obj_t *side = column(rest, 4);
    lv_obj_set_width(side, 76);
    lv_obj_set_flex_align(side, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    qrCode(side, n.url, 76); // long addresses need the pixels
    if (portrait()) { // no room for the caption under the code in landscape
        lv_obj_t *hint = wrapLabel(side, tr().readPhone, &font_500_10, T.t4, 76);
        lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);
    }
    trim();
}

// ---- weather ----

static void weather(lv_obj_t *body) {
    const Theme &T = theme();
    const int l = settings.lang % 3;
    if (!WEATHER.valid) return waiting(body, tx("Loading weather…", "Carregando o tempo…", "Cargando el tiempo…"));
    lv_obj_t *top = box(body, LV_FLEX_FLOW_ROW_WRAP, 6);
    lv_obj_set_width(top, lv_pct(100));
    const int half = portrait() ? width() : (width() - 6) / 2;

    lv_obj_t *now = card(top);
    lv_obj_set_width(now, half);
    lv_obj_set_style_pad_all(now, portrait() ? 6 : 8, 0);
    lv_obj_set_style_pad_row(now, 2, 0);
    lv_obj_t *city = row(now, 4);
    label(city, ICON_MAP_PIN, &icons_10, T.t3);
    label(city, settings.city, &font_700_10, T.t3);
    lv_obj_t *big = row(now, 8);
    label(big, weatherIcon(WEATHER.code), &icons_32, T.acc);
    char text[32];
    snprintf(text, sizeof text, "%d°", WEATHER.temp);
    label(big, text, &font_800_32, T.t1);
    label(now, weatherText(WEATHER.code, l), &font_500_12, T.t2);

    lv_obj_t *more = card(top);
    lv_obj_set_width(more, half);
    lv_obj_set_style_pad_hor(more, 8, 0);
    lv_obj_set_style_pad_ver(more, 6, 0);
    lv_obj_set_height(more, portrait() ? 74 : 88);
    lv_obj_set_flex_align(more, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    static const char *const KEYS[3][4] = {{"Máx / mín", "Sensação", "Umidade", "Chuva"},
                                           {"High / low", "Feels like", "Humidity", "Rain"},
                                           {"Máx / mín", "Sensación", "Humedad", "Lluvia"}};
    char v[4][16];
    snprintf(v[0], 16, "%d° / %d°", WEATHER.max, WEATHER.min);
    snprintf(v[1], 16, "%d°", WEATHER.feels);
    snprintf(v[2], 16, "%d%%", WEATHER.humidity);
    snprintf(v[3], 16, "%d%%", WEATHER.rain);
    for (int i = 0; i < 4; i++) {
        lv_obj_t *r = row(more);
        lv_obj_set_width(r, lv_pct(100));
        lv_obj_set_flex_align(r, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        label(r, KEYS[l][i], &font_500_10, T.t4);
        label(r, v[i], &font_700_12, i == 3 ? T.info : T.t1);
    }

    lv_obj_t *days = box(body, LV_FLEX_FLOW_ROW, 4);
    lv_obj_set_width(days, lv_pct(100));
    grow(days);
    lv_obj_set_style_max_height(days, 96, 0);
    static const char *const DAYS[3][7] = {{"Dom", "Seg", "Ter", "Qua", "Qui", "Sex", "Sáb"},
                                            {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"},
                                            {"Dom", "Lun", "Mar", "Mié", "Jue", "Vie", "Sáb"}};
    for (const Forecast &f : WEATHER.days) {
        lv_obj_t *d = card(days);
        lv_obj_set_height(d, lv_pct(100));
        grow(d);
        center(d);
        label(d, DAYS[l][f.weekday % 7], &font_700_10, T.t3);
        label(d, weatherIcon(f.code), &icons_16, weatherIsWet(f.code) ? T.info : T.acc);
        snprintf(text, sizeof text, "%d°", f.max);
        label(d, text, &font_700_12, T.t1);
        snprintf(text, sizeof text, "%d°", f.min);
        label(d, text, &font_500_10, T.t4);
    }
}

void buildSettings(lv_obj_t *body);

void buildContent(lv_obj_t *body) {
    switch (ui.screen) {
    case SCR_DASHBOARD: dashboard(body); break;
    case SCR_STOCKS: stocks(body); break;
    case SCR_DETAIL: detail(body); break;
    case SCR_NEWS: news(body); break;
    case SCR_NEWS_DETAIL: newsDetail(body); break;
    case SCR_WEATHER: weather(body); break;
    default: buildSettings(body); break;
    }
}
