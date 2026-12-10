// Parsers for what the data sources send. No hardware code, so tests run them.
// Everything here comes from outside and is treated as untrusted.
#pragma once
#include <stddef.h>
#include <ArduinoJson.h>
#include "data.h"

// One chart response of the quote provider.
struct Quote {
    float price, previous, open, high, low;
    int count;
    float values[HISTORY_POINTS];
};
// Fields of the response worth keeping; the rest is skipped while reading.
void quoteFilter(JsonDocument &filter);
bool parseQuote(JsonVariantConst response, Quote &out);
// Thins a series to at most `max` points, keeping the first and last.
int thin(const float *in, int count, float *out, int max);

bool parsePlace(JsonVariantConst response, float &lat, float &lon);
bool parseWeather(JsonVariantConst response, Weather &out);

// Copies feed text as plain text the fonts can draw: no tags or entities,
// cut with an ellipsis if it does not fit.
void plainText(const char *in, size_t length, char *out, size_t size);
// Seconds since 1970 from an RSS or ISO date; 0 if not understood.
// A date without a zone is taken as Brasília time.
time_t parseDate(const char *text);
// Reads one <item> (it may be cut off after the fields needed).
bool parseItem(const char *item, const char *source, News &out);
// Puts a story into a newest-first list of at most NEWS_COUNT.
void addNews(News *list, int &count, const News &story);

// Splits a feed that arrives in pieces into items, keeping the start of each.
class ItemReader {
public:
    static constexpr size_t SIZE = 6144;
    // True when a byte completes an item, which is then in item().
    bool feed(char c);
    const char *item() const { return buffer; }
    void reset() { length = 0, matched = 0, inside = false; }

private:
    char buffer[SIZE + 1];
    size_t length = 0, matched = 0;
    bool inside = false;
};
