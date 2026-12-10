// Market, news and weather data as last received. Empty until the first fetch.
// Written and read only on the UI thread.
#pragma once
#include <stdint.h>
#include <time.h>

constexpr int STOCK_COUNT = 10;
constexpr int NEWS_COUNT = 7;
constexpr int FORECAST_COUNT = 5;
constexpr int SPARK_POINTS = 24;
constexpr int HISTORY_POINTS = 80;

// News categories.
enum Topic { TOPIC_FINANCE, TOPIC_POLITICS, TOPIC_TECH, TOPIC_SPORTS, TOPIC_FUN, TOPIC_COUNT };

// Stocks with a fixed role, by position in STOCKS.
constexpr int STOCK_USD = 6, STOCK_BTC = 7;

struct Stock {
    const char *ticker, *name;
    const char *symbol; // at the quote provider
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

extern Stock STOCKS[STOCK_COUNT];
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
