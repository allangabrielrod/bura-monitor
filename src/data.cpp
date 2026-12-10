#include "data.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "ui/icons.h"

Stock *STOCKS = nullptr;
int stockCount = 0;
uint32_t stockRevision = 0;

const Asset POPULAR[POPULAR_COUNT] = {
    {"PETR4.SA", "Petrobras PN"},   {"VALE3.SA", "Vale ON"},       {"ITUB4.SA", "Itaú Unibanco PN"},
    {"^BVSP", "Ibovespa"},          {"BBAS3.SA", "Banco do Brasil ON"}, {"WEGE3.SA", "WEG ON"},
    {"BRL=X", "US Dollar"},         {"BTC-USD", "Bitcoin"},        {"MGLU3.SA", "Magazine Luiza ON"},
    {"ABEV3.SA", "Ambev ON"},       {"EURBRL=X", "Euro"},          {"ETH-USD", "Ethereum"},
    {"^GSPC", "S&P 500"},           {"AAPL", "Apple"},             {"MSFT", "Microsoft"},
};

// It goes into a web address, so only what symbols are made of.
static bool validSymbol(const char *s) {
    size_t n = 0;
    for (; n < sizeof Asset::symbol && s[n]; n++)
        if (!isalnum((unsigned char)s[n]) && !strchr(".^=-&", s[n])) return false;
    return n && n < sizeof Asset::symbol;
}

void tickerFor(const char *symbol, char *out, size_t size) {
    if (!strcmp(symbol, "^BVSP")) symbol = "IBOV";
    if (!strcmp(symbol, "BRL=X")) symbol = "USD";
    if (*symbol == '^') symbol++;
    size_t n = strlen(symbol);
    static const char *const SUFFIXES[] = {"BRL=X", "=X", ".SA", "-USD", "-BRL"};
    for (const char *suffix : SUFFIXES) {
        const size_t k = strlen(suffix);
        if (n > k && !strcmp(symbol + n - k, suffix)) {
            n -= k;
            break;
        }
    }
    snprintf(out, size, "%.*s", (int)n, symbol);
}

int setAssets(const Asset *list, int count) {
    if (!STOCKS) STOCKS = new Stock[WATCH_MAX]();
    Stock *next = new Stock[WATCH_MAX]();
    int n = 0;
    for (int i = 0; i < count && n < WATCH_MAX; i++) {
        const Asset &a = list[i];
        if (!validSymbol(a.symbol)) continue;
        bool repeated = false;
        for (int k = 0; k < n; k++) repeated |= !strcmp(next[k].symbol, a.symbol);
        if (repeated) continue;
        Stock &s = next[n++];
        for (int k = 0; k < stockCount; k++)
            if (!strcmp(STOCKS[k].symbol, a.symbol)) s = STOCKS[k];
        snprintf(s.symbol, sizeof s.symbol, "%s", a.symbol);
        snprintf(s.name, sizeof s.name, "%.*s", (int)sizeof a.name - 1, a.name);
        tickerFor(s.symbol, s.ticker, sizeof s.ticker);
        s.money = s.symbol[0] != '^';
    }
    if (n) { // never left with nothing to show
        memcpy(STOCKS, next, WATCH_MAX * sizeof *next);
        stockCount = n;
        stockRevision++;
    }
    delete[] next;
    return n;
}

int getAssets(Asset *out) {
    for (int i = 0; i < stockCount; i++) {
        memcpy(out[i].symbol, STOCKS[i].symbol, sizeof out[i].symbol);
        memcpy(out[i].name, STOCKS[i].name, sizeof out[i].name);
    }
    return stockCount;
}

News *const NEWS = new News[NEWS_COUNT]();
int newsCount = 0;
Weather WEATHER;
Rates RATES;
History HISTORY = {-1, 0, 0, {}};

const char *topicName(int topic, int lang) {
    static const char *const NAMES[TOPIC_COUNT][3] = {{"Finanças", "Finance", "Finanzas"},
                                                      {"Política", "Politics", "Política"},
                                                      {"Tecnologia", "Technology", "Tecnología"},
                                                      {"Esportes", "Sports", "Deportes"},
                                                      {"Entretenimento", "Entertainment", "Entretenimiento"}};
    return NAMES[topic % TOPIC_COUNT][lang % 3];
}

static int weatherGroup(int code) {
    if (code <= 1) return 0;                                    // clear
    if (code == 2) return 1;                                    // partly cloudy
    if (code == 3) return 2;                                    // overcast
    if (code <= 48) return 3;                                   // fog
    if (code <= 57) return 4;                                   // drizzle
    if (code <= 67) return 5;                                   // rain
    if (code <= 77) return 6;                                   // snow
    if (code <= 82) return 7;                                   // showers
    if (code <= 86) return 6;
    return 8; // thunderstorm
}

const char *weatherText(int code, int lang) {
    static const char *const TEXT[9][3] = {
        {"Céu limpo", "Clear", "Despejado"},
        {"Parcialmente nublado", "Partly cloudy", "Parcialmente nublado"},
        {"Nublado", "Overcast", "Nublado"},
        {"Neblina", "Fog", "Niebla"},
        {"Garoa", "Drizzle", "Llovizna"},
        {"Chuva", "Rain", "Lluvia"},
        {"Neve", "Snow", "Nieve"},
        {"Pancadas de chuva", "Showers", "Chubascos"},
        {"Trovoadas", "Thunderstorm", "Tormenta"},
    };
    return TEXT[weatherGroup(code)][lang % 3];
}

const char *weatherIcon(int code) {
    static const char *const ICONS[9] = {ICON_SUN,        ICON_CLOUD_SUN,    ICON_CLOUD_SUN,
                                         ICON_CLOUD_SUN,  ICON_CLOUD_DRIZZLE, ICON_CLOUD_RAIN,
                                         ICON_CLOUD_RAIN, ICON_CLOUD_RAIN,    ICON_CLOUD_RAIN};
    return ICONS[weatherGroup(code)];
}

bool weatherIsWet(int code) { return weatherGroup(code) >= 4; }
