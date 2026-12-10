// Market, news and weather data.
// These are the design's sample values: no live data source is wired up yet.
#pragma once
#include <stdint.h>

struct Stock {
    const char *ticker, *name;
    float price, change; // change: percent today
    uint8_t decimals;
    bool money; // false for index points
};

struct News {
    const char *time, *source, *title, *summary, *url;
};

struct Forecast {
    const char *day[3]; // pt, en, es
    const char *icon;
    bool rain;
    int8_t max, min;
};

struct Weather {
    const char *condition[3];
    int8_t temp, max, min, feels;
    uint8_t humidity, rain;
};

constexpr int STOCK_COUNT = 10;
constexpr int NEWS_COUNT = 7;
constexpr int FORECAST_COUNT = 5;

extern const Stock STOCKS[STOCK_COUNT];
extern const News NEWS[NEWS_COUNT];
extern const Forecast FORECAST[FORECAST_COUNT];
extern const Weather WEATHER;
