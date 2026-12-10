// Host tests for the UI: formatting rules, stock selection, and every screen
// built headless with fake platform data.  Run with: pio test -e native
#include <lvgl.h>
#include <string.h>
#include <unity.h>
#include "app.h"
#include "data.h"
#include "feed.h"
#include "../../tools/sim/sample.h"
#include "ui/screens.h"

Settings settings;
Place place;

static int saves = 0;

namespace plat {
void save() { saves++; }
void applyBrightness() {}
void applyRotation() {}
void restart() {}
void factoryReset() {}
void startSetup() {}
void cancelSetup() {}
void finishSetup() { uiShow(SCR_DASHBOARD); }
void retryConnect() {}
NetInfo net() { return {"Bura-4F2A", "coruja42", "192.168.0.42", -58}; }
SysInfo sys() { return {47, 178, 320, 18, 90000}; }
} // namespace plat

static uint32_t ticks = 0;
static lv_display_t *display;

static void run(int ms) {
    for (int i = 0; i < ms; i += 10) {
        ticks += 10;
        lv_timer_handler();
    }
}

static void show(Screen s) {
    uiShow(s);
    run(50);
    lv_refr_now(display);
}

static size_t heapUsed() {
    lv_mem_monitor_t m;
    lv_mem_monitor(&m);
    return m.total_size - m.free_size;
}

void setUp() {
    settings = Settings();
    loadSample();
    saves = 0;
    lv_display_set_resolution(display, 320, 240);
}

void tearDown() {}

// ---- formatting ----

static void assertNumber(int lang, float value, int decimals, const char *expected) {
    settings.lang = lang;
    char out[24];
    formatNumber(out, sizeof out, value, decimals);
    TEST_ASSERT_EQUAL_STRING(expected, out);
}

static void test_numbers_follow_the_language() {
    assertNumber(0, 128455, 0, "128.455");
    assertNumber(1, 128455, 0, "128,455");
    assertNumber(0, 1234.5f, 2, "1.234,50");
    assertNumber(2, 1234, 0, "1234"); // Spanish groups from five digits on
    assertNumber(2, 12345, 0, "12.345");
    assertNumber(0, -0.87f, 2, "-0,87");
}

static void test_percent_is_signed() {
    char out[24];
    settings.lang = 0;
    formatPercent(out, sizeof out, 1.24f);
    TEST_ASSERT_EQUAL_STRING("+1,24%", out);
    formatPercent(out, sizeof out, -0.87f);
    TEST_ASSERT_EQUAL_STRING("\xE2\x88\x92" "0,87%", out);
}

static void test_number_does_not_overflow_its_buffer() {
    char out[6] = {};
    formatNumber(out, 4, 128455, 0);
    TEST_ASSERT_EQUAL_STRING("128", out);
    TEST_ASSERT_EQUAL_CHAR(0, out[4]);
}

static void test_english_is_the_default_language() {
    TEST_ASSERT_EQUAL_STRING("English", tr().name);
    TEST_ASSERT_EQUAL_STRING("Night", themeName(theme()));
    show(SCR_SETUP_LANG);
    lv_obj_t *list = lv_obj_get_child(lv_obj_get_child(lv_obj_get_child(lv_screen_active(), 0), 0), -1);
    TEST_ASSERT_EQUAL_STRING("English", lv_label_get_text(lv_obj_get_child(lv_obj_get_child(list, 0), 0)));
}

// ---- stocks ----

static void test_followed_assets_replace_the_list() {
    const Asset list[] = {{"AAPL", "Apple"}, {"VALE3.SA", "Vale"}, {"AAPL", "again"}, {"a/b?c", "bad"}, {"", "none"},
                          {"7203.T", "Toyota"}};
    TEST_ASSERT_EQUAL_INT(3, setAssets(list, 6));
    TEST_ASSERT_EQUAL_INT(3, followedCount());
    TEST_ASSERT_EQUAL_STRING("VALE3", STOCKS[1].ticker);
    TEST_ASSERT_TRUE(STOCKS[1].valid); // it was followed before: values stay
    TEST_ASSERT_FALSE(STOCKS[0].valid);
    TEST_ASSERT_EQUAL_STRING("7203.T", STOCKS[2].ticker);
    TEST_ASSERT_EQUAL_INT(0, setAssets(list + 3, 2)); // nothing usable: keep what there is
    TEST_ASSERT_EQUAL_INT(3, followedCount());
}

static void test_tickers_are_short() {
    static const char *const CASES[][2] = {{"^BVSP", "IBOV"}, {"BRL=X", "USD"},    {"EURBRL=X", "EUR"}, {"BTC-USD", "BTC"},
                                           {"PETR4.SA", "PETR4"}, {"^GSPC", "GSPC"}, {"SHOP.TO", "SHOP.TO"}};
    for (const auto &c : CASES) {
        char out[16];
        tickerFor(c[0], out, sizeof out);
        TEST_ASSERT_EQUAL_STRING(c[1], out);
    }
}

static void test_searched_assets_skip_what_expires() {
    JsonDocument doc;
    deserializeJson(doc, R"({"quotes":[{"symbol":"AAPL","shortname":"Apple Inc.","quoteType":"EQUITY","typeDisp":"Equity","exchDisp":"NASDAQ"},
        {"symbol":"SAAPL=F","quoteType":"FUTURE"},{"symbol":"MUCH-TOO-LONG-SYMBOL","quoteType":"EQUITY"}]})");
    FoundAsset found[FOUND_COUNT];
    TEST_ASSERT_EQUAL_INT(1, parseAssets(doc.as<JsonVariantConst>(), found));
    TEST_ASSERT_EQUAL_STRING("Apple Inc.", found[0].name);
    TEST_ASSERT_EQUAL_STRING("Equity \xC2\xB7 NASDAQ", found[0].info);
}

static void test_twelve_assets_fit_the_device_heap() {
    setAssets(POPULAR, WATCH_MAX);
    TEST_ASSERT_EQUAL_INT(WATCH_MAX, followedCount());
    for (int i = 0; i < stockCount; i++) STOCKS[i] = STOCKS[0];
    for (int s : {SCR_DASHBOARD, SCR_STOCKS}) {
        show((Screen)s);
        TEST_ASSERT_LESS_THAN(48 * 1024, heapUsed());
    }
}

static void test_currency_converts_money_but_not_index_points() {
    settings.currency = 1;
    TEST_ASSERT_EQUAL_STRING("US$", currencySymbol());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, STOCKS[0].price / 5.42f, inCurrency(0, STOCKS[0].price));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, STOCKS[3].price, inCurrency(3, STOCKS[3].price)); // IBOV
}

static void test_unknown_values_show_a_dash() {
    RATES = {};
    settings.currency = 2;
    char out[24];
    formatNumber(out, sizeof out, inCurrency(0, 10), 2);
    TEST_ASSERT_EQUAL_STRING("\xE2\x80\x94", out);
}

static void test_screens_work_before_any_data_arrives() {
    for (int i = 0; i < stockCount; i++) STOCKS[i].valid = false, STOCKS[i].sparkCount = 0;
    newsCount = 0;
    WEATHER.valid = false;
    RATES = {};
    HISTORY.stock = -1;
    for (int s = SCR_DASHBOARD; s <= SCR_WEATHER; s++) {
        show((Screen)s);
        TEST_ASSERT_EQUAL_INT(s, uiScreen());
    }
}

static void test_long_news_keeps_the_qr_code_whole() {
    memset(NEWS[0].title, 'W', sizeof NEWS[0].title - 1);
    for (size_t i = 0; i + 1 < sizeof NEWS[0].summary; i++) NEWS[0].summary[i] = i % 6 == 5 ? ' ' : 'w';
    for (int portrait = 0; portrait < 2; portrait++) {
        lv_display_set_resolution(display, portrait ? 240 : 320, portrait ? 320 : 240);
        show(SCR_NEWS_DETAIL);
        lv_obj_t *body = lv_obj_get_child(lv_obj_get_child(lv_screen_active(), 0), -1);
        lv_obj_t *rest = lv_obj_get_child(body, -1), *side = lv_obj_get_child(rest, -1);
        lv_obj_t *code = lv_obj_get_child(side, 0);
        lv_area_t a;
        lv_obj_get_coords(code, &a);
        TEST_ASSERT_EQUAL_INT(76, lv_area_get_height(&a));
        TEST_ASSERT_LESS_THAN(lv_display_get_vertical_resolution(display), a.y2);
        lv_area_t r;
        lv_obj_get_coords(rest, &r);
        TEST_ASSERT_LESS_OR_EQUAL(r.y2, a.y2);
    }
}

// ---- sources ----

static void test_quote_skips_gaps() {
    JsonDocument doc;
    deserializeJson(doc, R"({"chart":{"result":[{"meta":{"regularMarketPrice":11,"chartPreviousClose":10},
        "indicators":{"quote":[{"open":[null,10.5],"close":[10,null,10.5,11]}]}}]}})");
    static Quote q;
    TEST_ASSERT_TRUE(parseQuote(doc.as<JsonVariantConst>(), q));
    TEST_ASSERT_EQUAL_INT(3, q.count);
    TEST_ASSERT_EQUAL_FLOAT(10.5f, q.open);
    TEST_ASSERT_EQUAL_FLOAT(11, q.high); // falls back to the price
    deserializeJson(doc, R"({"chart":{"result":null}})");
    TEST_ASSERT_FALSE(parseQuote(doc.as<JsonVariantConst>(), q));
}

static void test_weather_reads_the_next_days() {
    JsonDocument doc;
    deserializeJson(doc, R"({"current":{"temperature_2m":26.6,"weather_code":2},
        "daily":{"time":["2026-12-10","2026-12-11","2026-12-12","2026-12-13","2026-12-14","2026-12-15"],
        "temperature_2m_max":[30,31,32,33,34,35],"temperature_2m_min":[1,2,3,4,5,6],"weather_code":[0,61,0,0,0,0]}})");
    Weather w;
    TEST_ASSERT_TRUE(parseWeather(doc.as<JsonVariantConst>(), w));
    TEST_ASSERT_EQUAL_INT(27, w.temp);
    TEST_ASSERT_EQUAL_INT(5, w.days[0].weekday); // Friday
    TEST_ASSERT_TRUE(weatherIsWet(w.days[0].code));
}

static void test_cities_from_anywhere_are_listed() {
    JsonDocument doc;
    // Polish and Romanian letters are not in the fonts.
    deserializeJson(doc, "{\"results\":[{\"name\":\"\xC5\x81\xC3\xB3\x64\xC5\xBA\",\"country\":\"Poland\",\"latitude\":51.7,\"longitude\":19.5},"
                         "{\"name\":\"Bom Jesus\",\"admin1\":\"Piau\xC3\xAD\",\"country\":\"Brasil\",\"latitude\":-9.1,\"longitude\":-44.4}]}");
    Found found[FOUND_COUNT];
    TEST_ASSERT_EQUAL_INT(2, parsePlaces(doc.as<JsonVariantConst>(), found));
    TEST_ASSERT_EQUAL_STRING("L\xC3\xB3\x64z", found[0].name);
    TEST_ASSERT_EQUAL_STRING("Poland", found[0].region);
    TEST_ASSERT_EQUAL_STRING("Piau\xC3\xAD, Brasil", found[1].region);
}

static void test_clock_follows_the_city() {
    char zone[24];
    zoneName(-3 * 3600, zone, sizeof zone);
    TEST_ASSERT_EQUAL_STRING("<-0300>3:00", zone);
    zoneName(5 * 3600 + 45 * 60, zone, sizeof zone); // Kathmandu
    setenv("TZ", zone, 1);
    tzset();
    const time_t noon = 1781265600; // 2026-06-12 12:00 UTC
    struct tm t;
    localtime_r(&noon, &t);
    TEST_ASSERT_EQUAL_INT(17, t.tm_hour);
    TEST_ASSERT_EQUAL_INT(45, t.tm_min);
    unsetenv("TZ");
    tzset();
}

static void test_feed_text_becomes_plain() {
    char out[64];
    const char *html = "<![CDATA[<p>Time&#x2019;s &amp; \xE2\x80\x9Cnews\xE2\x80\x9D</p>\n \xF0\x9F\x98\x80]]>";
    plainText(html, strlen(html), out, sizeof out);
    TEST_ASSERT_EQUAL_STRING("Time's & \"news\"", out);
    const char *escaped = "&lt;p&gt;Caf\xC3\xA9&lt;/p&gt;";
    plainText(escaped, strlen(escaped), out, sizeof out);
    TEST_ASSERT_EQUAL_STRING("Caf\xC3\xA9", out);
    char small[8];
    plainText("abcdefghij", 10, small, sizeof small);
    TEST_ASSERT_EQUAL_STRING("abcd\xE2\x80\xA6", small);
}

static void test_dates_in_both_formats() {
    TEST_ASSERT_EQUAL_INT64(0, parseDate("soon"));
    const time_t utc = parseDate("Thu, 10 Dec 2026 19:30:00 GMT");
    TEST_ASSERT_EQUAL_INT64(utc, parseDate("Thu, 10 Dec 2026 16:30:00 -0300"));
    TEST_ASSERT_EQUAL_INT64(utc, parseDate("2026-12-10T16:30:00"));
}

static void test_feed_items_are_split_and_sorted() {
    const char *xml = "<rss><items/><item><title>Old</title><link>https://a.example/x?utm=1</link>"
                      "<pubDate>Thu, 10 Dec 2026 10:00:00 GMT</pubDate></item>"
                      "<item rdf:about=\"b\"><title><![CDATA[New]]></title><link>javascript:alert(1)</link>"
                      "<pubDate>Thu, 10 Dec 2026 11:00:00 GMT</pubDate></item></rss>";
    static ItemReader reader;
    static News list[NEWS_COUNT], story;
    int count = 0;
    reader.reset();
    for (const char *p = xml; *p; p++)
        if (reader.feed(*p) && parseItem(reader.item(), "Test", story)) addNews(list, count, story);
    TEST_ASSERT_EQUAL_INT(2, count);
    TEST_ASSERT_EQUAL_STRING("New", list[0].title);
    TEST_ASSERT_EQUAL_STRING("", list[0].url); // only web addresses become QR codes
    TEST_ASSERT_EQUAL_STRING("https://a.example/x", list[1].url);
}

static void test_long_items_keep_their_end() {
    static ItemReader reader;
    static News story;
    reader.reset();
    auto send = [](const char *text) {
        bool done = false;
        for (; *text; text++) done = reader.feed(*text) || done;
        return done;
    };
    send("<item><title>Long</title><description>");
    for (int i = 0; i < 2000; i++) send("words ");
    TEST_ASSERT_TRUE(send("</description><pubDate>Thu, 10 Dec 2026 11:00:00 EST</pubDate></item>"));
    TEST_ASSERT_TRUE(parseItem(reader.item(), "Test", story));
    TEST_ASSERT_EQUAL_INT64(parseDate("Thu, 10 Dec 2026 16:00:00 GMT"), story.when);
}

static void test_categories_take_turns() {
    static News list[NEWS_COUNT], sports[NEWS_COUNT], politics[NEWS_COUNT];
    for (News &n : sports) snprintf(n.title, sizeof n.title, "sport");
    snprintf(politics[0].title, sizeof politics[0].title, "vote");
    interleave(list, politics, 1, 0, 2); // only one story
    interleave(list, sports, NEWS_COUNT, 1, 2);
    TEST_ASSERT_EQUAL_INT(4, compact(list));
    TEST_ASSERT_EQUAL_STRING("vote", list[0].title);
    TEST_ASSERT_EQUAL_STRING("sport", list[1].title);
}

static void test_some_category_is_always_selected() {
    TEST_ASSERT_EQUAL_INT(1 << TOPIC_FINANCE, topicMask(0));
    TEST_ASSERT_EQUAL_INT(0b10010, topicMask(0xF2));
}

// ---- screens ----

// Builds every screen in both orientations. The limit is the device's LVGL
// heap; a 64-bit host needs more than the ESP32, so passing here is on the
// safe side.
static void test_every_screen_fits_the_device_heap() {
    for (int run_ = 0; run_ < 6; run_++) {
        const int portrait = run_ % 2;
        settings.lang = run_ / 2;
        lv_display_set_resolution(display, portrait ? 240 : 320, portrait ? 320 : 240);
        for (int s = 0; s < SCR_COUNT; s++) {
            show((Screen)s);
            TEST_ASSERT_EQUAL_INT(s, uiScreen());
            TEST_ASSERT_GREATER_THAN(0, lv_obj_get_child_count(lv_screen_active()));
            TEST_ASSERT_LESS_THAN(48 * 1024, heapUsed());
        }
    }
}

static void test_boot_screen_shows_every_loading_step() {
    for (int stage = 0; stage <= 3; stage++) {
        uiSetBootProgress(stage);
        show(SCR_BOOT);
        lv_obj_t *split = lv_obj_get_child(lv_obj_get_child(lv_screen_active(), 0), 0);
        lv_obj_t *steps = lv_obj_get_child(lv_obj_get_child(split, -1), 2);
        TEST_ASSERT_EQUAL_INT(stage + 1, lv_obj_get_child_count(steps));
    }
}

static void test_changing_screens_does_not_leak() {
    auto cycle = [] {
        for (int s = 0; s < SCR_COUNT; s++) show((Screen)s);
        show(SCR_DASHBOARD);
    };
    cycle();
    const size_t before = heapUsed();
    for (int i = 0; i < 5; i++) cycle();
    // Allow for allocator fragmentation, far less than one screen.
    TEST_ASSERT_LESS_THAN(before + 1024, heapUsed());
}

static void test_top_bar_tabs_navigate() {
    static const Screen TARGET[5] = {SCR_DASHBOARD, SCR_STOCKS, SCR_NEWS, SCR_WEATHER, SCR_SETTINGS};
    show(SCR_DASHBOARD);
    for (int i = 4; i >= 0; i--) {
        lv_obj_t *bar = lv_obj_get_child(lv_obj_get_child(lv_screen_active(), 0), 0);
        lv_obj_t *tabs = lv_obj_get_child(bar, -1);
        lv_obj_send_event(lv_obj_get_child(tabs, i), LV_EVENT_CLICKED, nullptr);
        run(50);
        TEST_ASSERT_EQUAL_INT(TARGET[i], uiScreen());
    }
}

static void test_home_headline_cycles_and_opens_the_story_shown() {
    ui.headline = 0;
    show(SCR_DASHBOARD);
    run(60000);
    TEST_ASSERT_NOT_EQUAL(0, ui.headline);
    lv_obj_t *body = lv_obj_get_child(lv_obj_get_child(lv_screen_active(), 0), -1);
    const int shown = ui.headline;
    lv_obj_send_event(lv_obj_get_child(body, -1), LV_EVENT_CLICKED, nullptr);
    run(50);
    TEST_ASSERT_EQUAL_INT(SCR_NEWS_DETAIL, uiScreen());
    TEST_ASSERT_EQUAL_INT(shown, ui.news);
}

static void test_new_quotes_do_not_restart_the_headline() {
    show(SCR_DASHBOARD);
    lv_obj_t *body = lv_obj_get_child(lv_obj_get_child(lv_screen_active(), 0), -1);
    lv_obj_t *row = lv_obj_get_child(body, -1), *title = lv_obj_get_child(row, -1);
    uiDataChanged(DATA_QUOTES | DATA_NEWS); // same stories
    run(50);
    TEST_ASSERT_EQUAL_PTR(title, lv_obj_get_child(row, -1));
    snprintf(NEWS[ui.headline].title, sizeof NEWS[0].title, "Another story");
    uiDataChanged(DATA_NEWS);
    run(50);
    TEST_ASSERT_EQUAL_STRING("Another story", lv_label_get_text(lv_obj_get_child(row, -1)));
}

static void test_quotes_leave_an_open_story_alone() {
    show(SCR_NEWS_DETAIL);
    lv_obj_t *root = lv_obj_get_child(lv_screen_active(), 0);
    uiDataChanged(DATA_QUOTES | DATA_WEATHER);
    run(50);
    TEST_ASSERT_EQUAL_PTR(root, lv_obj_get_child(lv_screen_active(), 0));
}

static void test_losing_the_network_shows_the_offline_screen() {
    show(SCR_STOCKS);
    uiSetOnline(false);
    run(50);
    TEST_ASSERT_EQUAL_INT(SCR_OFFLINE, uiScreen());
    uiSetOnline(true);
    run(50);
    TEST_ASSERT_EQUAL_INT(SCR_DASHBOARD, uiScreen());
}

int main() {
    lv_init();
    lv_tick_set_cb([]() -> uint32_t { return ticks; });
    display = lv_display_create(320, 240);
    static uint8_t buffer[320 * 24 * 2];
    lv_display_set_buffers(display, buffer, nullptr, sizeof buffer, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display, [](lv_display_t *d, const lv_area_t *, uint8_t *) { lv_display_flush_ready(d); });
    uiBegin();

    UNITY_BEGIN();
    RUN_TEST(test_numbers_follow_the_language);
    RUN_TEST(test_percent_is_signed);
    RUN_TEST(test_number_does_not_overflow_its_buffer);
    RUN_TEST(test_english_is_the_default_language);
    RUN_TEST(test_followed_assets_replace_the_list);
    RUN_TEST(test_tickers_are_short);
    RUN_TEST(test_searched_assets_skip_what_expires);
    RUN_TEST(test_twelve_assets_fit_the_device_heap);
    RUN_TEST(test_currency_converts_money_but_not_index_points);
    RUN_TEST(test_unknown_values_show_a_dash);
    RUN_TEST(test_screens_work_before_any_data_arrives);
    RUN_TEST(test_quote_skips_gaps);
    RUN_TEST(test_weather_reads_the_next_days);
    RUN_TEST(test_cities_from_anywhere_are_listed);
    RUN_TEST(test_clock_follows_the_city);
    RUN_TEST(test_feed_text_becomes_plain);
    RUN_TEST(test_dates_in_both_formats);
    RUN_TEST(test_feed_items_are_split_and_sorted);
    RUN_TEST(test_long_items_keep_their_end);
    RUN_TEST(test_categories_take_turns);
    RUN_TEST(test_some_category_is_always_selected);
    RUN_TEST(test_long_news_keeps_the_qr_code_whole);
    RUN_TEST(test_every_screen_fits_the_device_heap);
    RUN_TEST(test_boot_screen_shows_every_loading_step);
    RUN_TEST(test_changing_screens_does_not_leak);
    RUN_TEST(test_top_bar_tabs_navigate);
    RUN_TEST(test_home_headline_cycles_and_opens_the_story_shown);
    RUN_TEST(test_new_quotes_do_not_restart_the_headline);
    RUN_TEST(test_quotes_leave_an_open_story_alone);
    RUN_TEST(test_losing_the_network_shows_the_offline_screen);
    return UNITY_END();
}
