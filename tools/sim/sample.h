// Made-up data for the host renderer and tests. The device never shows it.
#pragma once
#include <math.h>
#include <stdio.h>
#include "../../src/data.h"

inline void loadSample() {
    static const float PRICE[10] = {38.42f, 61.05f, 35.90f, 128455, 27.64f, 52.18f, 5.42f, 358200, 9.87f, 11.42f};
    static const float CHANGE[10] = {1.24f, -0.87f, 0.32f, 0.58f, -1.10f, 2.05f, -0.21f, 1.80f, -2.30f, 0.15f};
    RATES = {5.42f, 5.90f};
    stockCount = 0; // drop earlier values
    setAssets(POPULAR, 7);
    for (int i = 0; i < stockCount; i++) {
        Stock &s = STOCKS[i];
        s.decimals = !s.money || PRICE[i] >= 1000 ? 0 : 2;
        s.valid = true;
        s.price = PRICE[i];
        s.change = CHANGE[i];
        s.open = s.price / (1 + s.change / 100);
        s.high = s.price * 1.006f;
        s.low = s.open * 0.994f;
        s.sparkCount = SPARK_POINTS;
        for (int k = 0; k < SPARK_POINTS; k++)
            s.spark[k] = s.open + (s.price - s.open) * k / (SPARK_POINTS - 1) + s.price * 0.003f * sinf(k * 1.7f + i);
    }
    HISTORY = {-1, 0, 0, {}};

    static const char *const TITLES[NEWS_COUNT] = {
        "Ibovespa climbs to a record high, led by Petrobras and the large banks after results", "Dollar slips as foreign capital flows in",
        "Vale announces a new share buyback program", "Market expects rates to hold at the last meeting",
        "WEG expands plant and raises its revenue forecast", "Brent crude trades higher abroad",
        "Retail has its best November since 2021"};
    newsCount = NEWS_COUNT;
    for (int i = 0; i < NEWS_COUNT; i++) {
        News &n = NEWS[i];
        n = {};
        snprintf(n.time, sizeof n.time, "%d:20", 14 - i / 2);
        snprintf(n.source, sizeof n.source, "Sample");
        snprintf(n.title, sizeof n.title, "%s", TITLES[i]);
        snprintf(n.summary, sizeof n.summary,
                 "The index is up in mid-afternoon. Petrobras rises with oil prices abroad, and the large banks "
                 "follow after better-than-expected results. Traders point to foreign money moving into stocks and to "
                 "expectations of stable interest rates in Brazil over the first half of next year.");
        snprintf(n.url, sizeof n.url, "https://www.example.com/markets/a-fairly-long-article-address-%d", i);
    }
    WEATHER = {true, 2, 27, 30, 19, 29, 68, 40,
               {{6, 0, 31, 20}, {0, 63, 24, 18}, {1, 2, 26, 18}, {2, 2, 28, 19}, {3, 53, 25, 19}}};
}
