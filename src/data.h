// Market, news and weather data as last received. Empty until the first fetch.
// Written and read only on the UI thread.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <time.h>

constexpr int WATCH_MAX = 12; // assets followed at once
constexpr int NEWS_COUNT = 7;
constexpr int FORECAST_COUNT = 5;
constexpr int SPARK_POINTS = 24;
constexpr int HISTORY_POINTS = 80;

// News categories.
enum Topic { TOPIC_FINANCE, TOPIC_POLITICS, TOPIC_TECH, TOPIC_SPORTS, TOPIC_FUN, TOPIC_COUNT };

// An asset as picked on the phone and saved.
struct Asset {
    char symbol[16]; // at the quote provider
    char name[40];
};

struct Stock {
    char symbol[16], name[40];
    char ticker[16]; // the short form shown
    uint8_t decimals;
    bool money; // false for index points
    // Live values; prices of money are in BRL.
    bool valid;
    float price, change, open, high, low; // change: percent today
    float spark[SPARK_POINTS];            // today
    uint8_t sparkCount;
};

struct History {
    int stock, period; // period: 1D 5D 1M 1A
    int count;
    float values[HISTORY_POINTS];
};

struct News {
    char time[6], source[16];
    char title[128];
    char summary[360];
    char url[160]; // may be empty
    time_t when;
    uint8_t topic;
};

struct Forecast {
    int8_t weekday; // 0 is Sunday
    int16_t code;   // WMO weather code
    int8_t max, min;
};

struct Weather {
    bool valid;
    int16_t code;
    int8_t temp, max, min, feels;
    uint8_t humidity, rain;
    Forecast days[FORECAST_COUNT];
    int32_t offset; // the city's, in seconds east of UTC
};

struct Rates {
    float usd, eur; // in BRL; 0 while unknown
};

// WATCH_MAX entries, the first stockCount followed. Allocated by the first
// setAssets(): the heap is tiny until the system has started.
extern Stock *STOCKS;
extern int stockCount;
extern uint32_t stockRevision; // changes with the list

// Suggestions, in the order the old fixed list had them: the first seven are the default.
constexpr int POPULAR_COUNT = 15;
extern const Asset POPULAR[POPULAR_COUNT];

// Replaces the followed assets, skipping repeated and malformed ones. Those
// that stay keep their values. Returns how many were taken.
int setAssets(const Asset *list, int count);
int getAssets(Asset *out); // WATCH_MAX entries
void tickerFor(const char *symbol, char *out, size_t size);
extern News *const NEWS; // NEWS_COUNT entries, on the heap: static RAM is short
extern int newsCount;
extern Weather WEATHER;
extern Rates RATES;
extern History HISTORY;

// The selected categories as a mask; never empty.
inline int topicMask(int saved) {
    const int mask = saved & ((1 << TOPIC_COUNT) - 1);
    return mask ? mask : 1 << TOPIC_FINANCE;
}
const char *topicName(int topic, int lang);

// Text and icon for a WMO weather code. lang: 0 pt, 1 en, 2 es.
const char *weatherText(int code, int lang);
const char *weatherIcon(int code);
bool weatherIsWet(int code);
