// One request runs at a time: the UI thread fills a Job, the task fills its
// result, and ownership passes back and forth through two queues. Only the UI
// thread touches the data the screens read.
#include "fetch.h"
#include <Arduino.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <WiFi.h>
#include <memory>
#include <time.h>
#include "../app.h"
#include "../data.h"
#include "../feed.h"
#include "../ui/ui.h"

namespace {

enum Kind { RATES_JOB, QUOTE_JOB, HISTORY_JOB, WEATHER_JOB, NEWS_JOB, SEARCH_JOB, ASSET_JOB };

struct Job {
    // Request
    Kind kind;
    int stock, period, lang, topics;
    char symbol[16];
    char city[40]; // or what is being searched
    float lat, lon;
    bool known; // lat and lon are the city's
    // Result
    bool ok;
    Quote quote;
    float usd, eur;
    Weather weather;
    News *news; // allocated while a news job runs
    int newsCount;
    Found found[FOUND_COUNT];
    FoundAsset assets[FOUND_COUNT];
    int foundCount;
};

struct Source {
    const char *name, *url;
};
// Per language and category; a missing entry has no name.
const Source SOURCES[3][TOPIC_COUNT][3] = {
    {
        {{"InfoMoney", "https://www.infomoney.com.br/feed/"},
         {"Money Times", "https://www.moneytimes.com.br/feed/"},
         {"Exame", "https://exame.com/feed/"}},
        {{"Agência Brasil", "https://agenciabrasil.ebc.com.br/rss/politica/feed.xml"},
         {"G1", "https://g1.globo.com/rss/g1/politica/"}},
        {{"Tecnoblog", "https://tecnoblog.net/feed/"},
         {"Canaltech", "https://canaltech.com.br/rss/"}},
        {{"ge", "https://ge.globo.com/rss/ge/"},
         {"Gazeta", "https://www.gazetaesportiva.com/feed/"}},
        {{"Agência Brasil", "https://agenciabrasil.ebc.com.br/rss/cultura/feed.xml"}},
    },
    {
        {{"BBC", "https://feeds.bbci.co.uk/news/business/rss.xml"},
         {"CNBC", "https://www.cnbc.com/id/10001147/device/rss/rss.html"},
         {"MarketWatch", "https://feeds.content.dowjones.io/public/rss/mw_topstories"}},
        {{"BBC", "https://feeds.bbci.co.uk/news/politics/rss.xml"},
         {"NPR", "https://feeds.npr.org/1014/rss.xml"}},
        {{"BBC", "https://feeds.bbci.co.uk/news/technology/rss.xml"},
         {"Ars Technica", "https://feeds.arstechnica.com/arstechnica/index"}},
        {{"BBC", "https://feeds.bbci.co.uk/sport/rss.xml"},
         {"ESPN", "https://www.espn.com/espn/rss/news"}},
        {{"BBC", "https://feeds.bbci.co.uk/news/entertainment_and_arts/rss.xml"},
         {"Variety", "https://variety.com/feed/"}},
    },
    {
        {{"Cinco Días", "https://feeds.elpais.com/mrss-s/pages/ep/site/cincodias.elpais.com/portada"},
         {"El País", "https://feeds.elpais.com/mrss-s/pages/ep/site/elpais.com/section/economia/portada"},
         {"BBC Mundo", "https://feeds.bbci.co.uk/mundo/rss.xml"}},
        {{"El País", "https://feeds.elpais.com/mrss-s/pages/ep/site/elpais.com/section/espana/portada"},
         {"El Mundo", "https://e00-elmundo.uecdn.es/elmundo/rss/espana.xml"}},
        {{"El País", "https://feeds.elpais.com/mrss-s/pages/ep/site/elpais.com/section/tecnologia/portada"},
         {"Xataka", "https://www.xataka.com/feedburner.xml"}},
        {{"Marca", "https://e00-marca.uecdn.es/rss/portada.xml"},
         {"El País", "https://feeds.elpais.com/mrss-s/pages/ep/site/elpais.com/section/deportes/portada"}},
        {{"El País", "https://feeds.elpais.com/mrss-s/pages/ep/site/elpais.com/section/cultura/portada"},
         {"El Mundo", "https://e00-elmundo.uecdn.es/elmundo/rss/cultura.xml"}},
    },
};
constexpr int PER_SOURCE = 4;
constexpr uint32_t TIMEOUT = 10000, RETRY = 60000, NEWS_EVERY = 15 * 60000, WEATHER_EVERY = 30 * 60000;
constexpr uint32_t HISTORY_EVERY = 5 * 60000;

Job *job; // on the heap
QueueHandle_t requests, results;

// ---- task side ----

// Opens a verified HTTPS connection and hands the body to `read`.
template <typename Read> bool get(const char *url, Read read) {
    NetworkClientSecure client;
    client.useBuiltinCACertBundle();
    HTTPClient http;
    http.setReuse(false);
    http.setUserAgent("bura-monitor");
    http.setConnectTimeout(TIMEOUT);
    http.setTimeout(TIMEOUT);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    if (!http.begin(client, url)) return false;
    const int status = http.GET();
    const bool ok = status == HTTP_CODE_OK && read(http);
    if (!ok) { // enough to tell a network fault from a lack of memory
        char tls[64] = "";
        client.lastError(tls, sizeof tls);
        Serial.printf("fetch failed (%d): %.90s | wifi %d, %d dBm, free %u, largest %u, tls: %s\n", status, url,
                      WiFi.status(), WiFi.RSSI(), ESP.getFreeHeap(), ESP.getMaxAllocHeap(), tls);
    }
    http.end();
    return ok;
}

bool getJson(const char *url, JsonDocument &doc, JsonDocument *filter = nullptr) {
    return get(url, [&](HTTPClient &http) {
        // The responses are a few KB: take the whole body, then parse it.
        const String body = http.getString();
        const auto error = filter ? deserializeJson(doc, body, DeserializationOption::Filter(*filter))
                                  : deserializeJson(doc, body);
        if (error) Serial.printf("bad JSON: %s after %u bytes\n", error.c_str(), body.length());
        return !error;
    });
}

// Percent-encodes what was typed or saved.
String encoded(const char *text) {
    String out;
    for (const char *p = text; *p; p++) {
        char esc[4] = {*p};
        if (!isalnum((unsigned char)*p) && !strchr(".-_=", *p)) snprintf(esc, sizeof esc, "%%%02X", (unsigned char)*p);
        out += esc;
    }
    return out;
}

bool getQuote(const char *symbol, int period, Quote &out) {
    static const char *const RANGE[4] = {"range=1d&interval=15m", "range=5d&interval=60m", "range=1mo&interval=1d",
                                         "range=1y&interval=1wk"};
    char url[160];
    snprintf(url, sizeof url, "https://query1.finance.yahoo.com/v8/finance/chart/%s?%s", encoded(symbol).c_str(), RANGE[period]);
    JsonDocument doc, filter;
    quoteFilter(filter);
    return getJson(url, doc, &filter) && parseQuote(doc.as<JsonVariantConst>(), out);
}

// What one unit of a currency is worth in BRL; 0 if it cannot be known now.
float inBrl(const char *currency) {
    static struct { char code[4]; float rate; uint32_t at; } cache[6];
    static int oldest = 0;
    char code[4];
    snprintf(code, sizeof code, "%s", currency);
    float unit = 1;
    // Some exchanges quote in hundredths.
    if (!strcmp(code, "GBp")) strcpy(code, "GBP"), unit = 0.01f;
    if (!strcmp(code, "ZAc")) strcpy(code, "ZAR"), unit = 0.01f;
    if (!strcmp(code, "ILA")) strcpy(code, "ILS"), unit = 0.01f;
    if (!*code || !strcmp(code, "BRL")) return unit;
    for (auto &c : cache)
        if (!strcmp(c.code, code) && millis() - c.at < 10 * 60000) return c.rate * unit;
    char symbol[16];
    snprintf(symbol, sizeof symbol, "%sBRL=X", code);
    std::unique_ptr<Quote> q(new (std::nothrow) Quote);
    if (!q || !getQuote(symbol, 0, *q)) return 0;
    auto &c = cache[oldest++ % 6];
    strcpy(c.code, code);
    c.rate = q->price;
    c.at = millis();
    return q->price * unit;
}

// A quote with its prices in BRL; index points stay as they are.
bool getAsset(const char *symbol, int period, Quote &q) {
    if (!getQuote(symbol, period, q)) return false;
    if (symbol[0] == '^') return true;
    const float k = inBrl(q.currency);
    if (!(k > 0)) return false;
    q.price *= k, q.previous *= k, q.open *= k, q.high *= k, q.low *= k;
    for (int i = 0; i < q.count; i++) q.values[i] *= k;
    return true;
}

// Cities with that name, the biggest first. -1 if the request failed.
int searchCities(const char *query, int lang, Found *out) {
    static const char *const LANG[3] = {"pt", "en", "es"};
    String url = "https://geocoding-api.open-meteo.com/v1/search?count=10&language=";
    url += LANG[lang % 3];
    url += "&name=" + encoded(query);
    JsonDocument doc;
    return getJson(url.c_str(), doc) ? parsePlaces(doc.as<JsonVariantConst>(), out) : -1;
}

int searchAssets(const char *query, FoundAsset *out) {
    const String url = "https://query1.finance.yahoo.com/v1/finance/search?quotesCount=14&newsCount=0&listsCount=0&q=" + encoded(query);
    JsonDocument doc, filter;
    JsonObject item = filter["quotes"][0].to<JsonObject>();
    for (const char *key : {"symbol", "shortname", "longname", "quoteType", "typeDisp", "exchDisp"}) item[key] = true;
    return getJson(url.c_str(), doc, &filter) ? parseAssets(doc.as<JsonVariantConst>(), out) : -1;
}

bool getWeather(const Job &job, Weather &out) {
    float lat = job.lat, lon = job.lon;
    if (!job.known) { // set up before cities were picked from a search
        std::unique_ptr<Found[]> found(new (std::nothrow) Found[FOUND_COUNT]);
        if (!found || searchCities(job.city, 1, found.get()) < 1) return false;
        lat = found[0].lat, lon = found[0].lon;
    }
    char url[420];
    snprintf(url, sizeof url,
             "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f&timezone=auto&forecast_days=%d"
             "&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code"
             "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max",
             (double)lat, (double)lon, FORECAST_COUNT + 1);
    JsonDocument doc;
    return getJson(url, doc) && parseWeather(doc.as<JsonVariantConst>(), out);
}

// Takes the body of a feed as the library writes it, already unchunked, and
// refuses the rest once enough stories are in, which ends the download.
class FeedSink : public Stream {
public:
    FeedSink(ItemReader &reader, News &story, News *list, int &count, const char *source, int topic, int limit)
        : reader(reader), story(story), list(list), count(count), source(source), topic(topic), limit(limit) {}
    int taken = 0;

    size_t write(const uint8_t *data, size_t length) override {
        size_t i = 0;
        while (i < length && taken < limit)
            if (reader.feed((char)data[i++]) && parseItem(reader.item(), source, story)) {
                story.topic = topic;
                addNews(list, count, story);
                taken++;
            }
        return i;
    }
    size_t write(uint8_t byte) override { return write(&byte, 1); }
    int available() override { return 0; }
    int read() override { return -1; }
    int peek() override { return -1; }

private:
    ItemReader &reader;
    News &story, *list;
    int &count;
    const char *source;
    const int topic, limit;
};

void getNews(Job &j) {
    std::unique_ptr<ItemReader> reader(new (std::nothrow) ItemReader);
    std::unique_ptr<News> story(new (std::nothrow) News);
    std::unique_ptr<News[]> stories(new (std::nothrow) News[NEWS_COUNT]);
    j.newsCount = 0;
    if (!reader || !story || !stories) return;
    const int topics = __builtin_popcount(j.topics);
    for (int topic = 0, slot = 0; topic < TOPIC_COUNT; topic++) {
        if (!((j.topics >> topic) & 1)) continue;
        const Source *sources = SOURCES[j.lang][topic];
        const int limit = sources[1].name ? PER_SOURCE : NEWS_COUNT; // a lone feed may fill the list
        int found = 0;
        for (const Source &source : SOURCES[j.lang][topic]) {
            if (!source.name) break;
            get(source.url, [&](HTTPClient &http) {
                reader->reset();
                FeedSink sink(*reader, *story, stories.get(), found, source.name, topic, limit);
                // Stopping early counts as a write error, so go by what arrived.
                http.writeToStream(&sink);
                return sink.taken > 0;
            });
        }
        interleave(j.news, stories.get(), found, slot++, topics);
    }
    j.newsCount = compact(j.news);
}

void task(void *) {
    for (;;) {
        Job *j;
        xQueueReceive(requests, &j, portMAX_DELAY);
        switch (j->kind) {
        case RATES_JOB: {
            static Quote q;
            j->ok = getQuote("BRL=X", 0, q);
            j->usd = j->ok ? q.price : 0;
            j->ok = j->ok && getQuote("EURBRL=X", 0, q);
            j->eur = j->ok ? q.price : 0;
            break;
        }
        case QUOTE_JOB: j->ok = getAsset(j->symbol, 0, j->quote); break;
        case HISTORY_JOB: j->ok = getAsset(j->symbol, j->period, j->quote); break;
        case ASSET_JOB:
            j->foundCount = searchAssets(j->city, j->assets);
            j->ok = j->foundCount >= 0;
            break;
        case WEATHER_JOB: j->ok = getWeather(*j, j->weather); break;
        case SEARCH_JOB:
            j->foundCount = searchCities(j->city, j->lang, j->found);
            j->ok = j->foundCount >= 0;
            break;
        case NEWS_JOB:
            getNews(*j);
            j->ok = j->newsCount > 0;
            break;
        }
        Serial.printf("fetch %d %s, free heap %u\n", (int)j->kind, j->ok ? "ok" : "failed", (unsigned)ESP.getFreeHeap());
        xQueueSend(results, &j, portMAX_DELAY);
    }
}

// ---- UI side ----

void applyZone() {
    char zone[24];
    zoneName(place.offset, zone, sizeof zone);
    setenv("TZ", zone, 1);
    tzset();
}

// When something is next due, in millis(); 0 means now.
struct Due {
    uint32_t at = 0;
    bool now() const { return !at || (int32_t)(millis() - at) >= 0; }
    void in(uint32_t ms) { at = (millis() + ms) | 1; }
};

bool busy = false;
uint32_t sentAt = 0;
constexpr uint32_t STUCK = 5 * 60000; // far longer than the slowest round of feeds
Due ratesDue, quoteDue[WATCH_MAX], newsDue, weatherDue, historyDue;
int dirty = 0; // DATA_ bits not yet on screen
int historyStock = -1, historyPeriod = -1;
uint8_t failures[WATCH_MAX]; // in a row, for each followed asset
uint32_t revision = 0;       // of the followed list
// What the data on screen was fetched for.
int lang = -1, topics = -1;
char city[40] = "";
float lat = 0, lon = 0;
String wanted, answered, answer; // city search

uint32_t interval() {
    static const uint32_t MINUTES[4] = {1, 5, 15, 30};
    return MINUTES[settings.interval % 4] * 60000;
}

void applyQuote(int s, const Quote &q) {
    Stock &stock = STOCKS[s];
    stock.valid = true;
    stock.price = q.price;
    stock.decimals = !stock.money || q.price >= 1000 ? 0 : q.price < 1 ? 4 : 2;
    stock.change = q.previous > 0 ? (q.price / q.previous - 1) * 100 : 0;
    stock.open = q.open > 0 ? q.open : q.price;
    stock.high = q.high;
    stock.low = q.low;
    stock.sparkCount = thin(q.values, q.count, stock.spark, SPARK_POINTS);
}

int missing() {
    bool quotes = RATES.usd > 0 && RATES.eur > 0;
    // One asset the provider cannot quote must not hold up the rest.
    for (int i = 0; i < stockCount; i++) quotes = quotes && (STOCKS[i].valid || failures[i] >= 3);
    return !WEATHER.valid ? 0 : !quotes || !newsCount ? 1 : 2;
}

uint32_t retry() { return missing() < 2 ? 5000 : RETRY; }

// True if the screens have something new to show.
bool apply() {
    Job &j = *job;
    switch (j.kind) {
    case RATES_JOB:
        if (j.ok) RATES = {j.usd, j.eur};
        ratesDue.in(j.ok ? interval() : retry());
        return j.ok;
    case QUOTE_JOB:
        if (j.stock >= stockCount || strcmp(j.symbol, STOCKS[j.stock].symbol)) return false; // no longer followed there
        if (j.ok) applyQuote(j.stock, j.quote);
        failures[j.stock] = j.ok ? 0 : failures[j.stock] < 3 ? failures[j.stock] + 1 : 3;
        quoteDue[j.stock].in(j.ok ? interval() : retry());
        return j.ok;
    case HISTORY_JOB: {
        historyDue.in(j.ok ? HISTORY_EVERY : retry());
        if (!j.ok || j.stock >= stockCount || strcmp(j.symbol, STOCKS[j.stock].symbol)) return false;
        HISTORY.stock = j.stock;
        HISTORY.period = j.period;
        HISTORY.count = j.quote.count;
        for (int i = 0; i < j.quote.count; i++) HISTORY.values[i] = j.quote.values[i];
        return true;
    }
    case WEATHER_JOB:
        weatherDue.in(j.ok ? WEATHER_EVERY : retry());
        if (j.ok) {
            WEATHER = j.weather;
            if (place.offset != j.weather.offset) { // another city, or daylight saving
                place.offset = j.weather.offset;
                plat::save();
                applyZone();
                newsDue.at = 0; // their times were written in the old zone
            }
        }
        return j.ok;
    case ASSET_JOB: {
        JsonDocument doc;
        JsonArray list = doc["list"].to<JsonArray>();
        for (int i = 0; i < j.foundCount; i++) {
            const FoundAsset &a = j.assets[i];
            char ticker[16];
            tickerFor(a.symbol, ticker, sizeof ticker);
            JsonArray o = list.add<JsonArray>();
            o.add(a.symbol), o.add(a.name), o.add(ticker), o.add(a.info);
        }
        if (!j.ok) doc["error"] = true;
        answer = "";
        serializeJson(doc, answer);
        answered = String("a") + j.city;
        return false;
    }
    case SEARCH_JOB: {
        JsonDocument doc;
        JsonArray list = doc["list"].to<JsonArray>();
        for (int i = 0; i < j.foundCount; i++) {
            JsonObject o = list.add<JsonObject>();
            o["name"] = j.found[i].name;
            o["region"] = j.found[i].region;
            o["lat"] = j.found[i].lat;
            o["lon"] = j.found[i].lon;
        }
        if (!j.ok) doc["error"] = true;
        answer = "";
        serializeJson(doc, answer);
        answered = String("c") + j.city;
        return false;
    }
    case NEWS_JOB:
        newsDue.in(j.ok ? NEWS_EVERY : retry());
        if (!j.ok || j.lang != lang || j.topics != topics) {
            delete[] j.news;
            return false;
        }
        newsCount = j.newsCount;
        for (int i = 0; i < newsCount; i++) {
            NEWS[i] = j.news[i];
            struct tm t;
            localtime_r(&NEWS[i].when, &t);
            if (NEWS[i].when) snprintf(NEWS[i].time, sizeof NEWS[i].time, "%d:%02d", t.tm_hour, t.tm_min);
        }
        delete[] j.news;
        return true;
    }
    return false;
}

void send(Kind kind) {
    sentAt = millis();
    job->kind = kind;
    Job *j = job;
    busy = xQueueSend(requests, &j, 0) == pdTRUE;
}

// Sends whatever is due, if anything.
void request(bool data) {
    // Someone is typing: first in line, and also during setup.
    // Certificates cannot be checked before the clock is set.
    if (time(nullptr) < 1700000000) return;
    if (wanted.length() && wanted != answered) {
        strlcpy(job->city, wanted.c_str() + 1, sizeof job->city); // after the kind
        job->lang = settings.lang % 3;
        return send(wanted[0] == 'a' ? ASSET_JOB : SEARCH_JOB);
    }
    if (!data) return;

    int stock, period;
    if (uiDetail(&stock, &period)) {
        if (stock != historyStock || period != historyPeriod) {
            historyStock = stock;
            historyPeriod = period;
            historyDue.at = 0;
        }
        if (historyDue.now()) {
            job->stock = stock;
            strlcpy(job->symbol, STOCKS[stock].symbol, sizeof job->symbol);
            job->period = period;
            return send(HISTORY_JOB);
        }
    }
    if (weatherDue.now()) {
        strlcpy(job->city, city, sizeof job->city);
        job->lat = place.lat, job->lon = place.lon, job->known = place.known;
        return send(WEATHER_JOB);
    }
    if (ratesDue.now()) return send(RATES_JOB);
    for (int s = 0; s < stockCount; s++)
        if (quoteDue[s].now()) {
            job->stock = s;
            strlcpy(job->symbol, STOCKS[s].symbol, sizeof job->symbol);
            return send(QUOTE_JOB);
        }
    if (newsDue.now()) {
        job->lang = lang % 3;
        job->topics = topics;
        job->news = new (std::nothrow) News[NEWS_COUNT]();
        if (!job->news) return newsDue.in(retry());
        return send(NEWS_JOB);
    }
}

} // namespace

namespace fetch {

int loaded() { return missing(); }

bool search(bool assets, const char *query, String &json) {
    const String key = String(assets ? "a" : "c") + query;
    if (answered == key) {
        json = answer;
        if (answer.indexOf("\"error\"") >= 0) answered = wanted = ""; // ask again next time
        return true;
    }
    wanted = key;
    return false;
}

void begin() {
    job = new Job();
    requests = xQueueCreate(1, sizeof(Job *));
    results = xQueueCreate(1, sizeof(Job *));
    // TLS needs a deep stack. Core 0, away from the UI loop.
    xTaskCreatePinnedToCore(task, "fetch", 12288, nullptr, 1, nullptr, 0);
}

void loop(bool online, bool data) {
    // A connection that never returns would stop all updates for good.
    if (busy && millis() - sentAt > STUCK) {
        Serial.println("fetch stuck, restarting");
        ESP.restart();
    }
    static const int SHOWS[] = {DATA_QUOTES, DATA_QUOTES, DATA_QUOTES, DATA_WEATHER, DATA_NEWS, 0, 0}; // by Kind
    static uint32_t drawn = 0;
    bool urgent = false; // someone is waiting for it
    Job *done;
    if (busy && xQueueReceive(results, &done, 0) == pdTRUE) {
        busy = false;
        const Kind kind = done->kind;
        if (apply()) dirty |= SHOWS[kind];
        urgent = kind == HISTORY_JOB;
    }

    // A changed setting makes its data stale at once.
    if (lang != settings.lang || topics != topicMask(settings.topics)) {
        lang = settings.lang;
        topics = topicMask(settings.topics);
        newsCount = 0;
        newsDue.at = 0;
        dirty |= DATA_NEWS;
    }
    if (revision != stockRevision) {
        revision = stockRevision;
        for (int i = 0; i < WATCH_MAX; i++) quoteDue[i].at = 0, failures[i] = 0;
        historyStock = HISTORY.stock = -1;
        dirty |= DATA_QUOTES;
    }
    if (strcmp(city, settings.city) || lat != place.lat || lon != place.lon) {
        strlcpy(city, settings.city, sizeof city);
        lat = place.lat, lon = place.lon;
        WEATHER.valid = false;
        weatherDue.at = 0;
        dirty |= DATA_WEATHER;
    }

    if (!busy && online) request(data);

    // One redraw for a whole round of requests, not one for each.
    if (dirty && (!busy || urgent || millis() - drawn > 10000)) {
        uiDataChanged(dirty);
        dirty = 0;
        drawn = millis();
    }
}

} // namespace fetch
