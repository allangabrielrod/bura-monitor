#include "data.h"
#include "ui/icons.h"

#define EMPTY false, 0, 0, 0, 0, 0, {}, 0
Stock STOCKS[STOCK_COUNT] = {
    {"PETR4", "Petrobras PN", "PETR4.SA", 2, true, EMPTY},
    {"VALE3", "Vale ON", "VALE3.SA", 2, true, EMPTY},
    {"ITUB4", "Itaú Unibanco PN", "ITUB4.SA", 2, true, EMPTY},
    {"IBOV", "Ibovespa", "%5EBVSP", 0, false, EMPTY},
    {"BBAS3", "Banco do Brasil ON", "BBAS3.SA", 2, true, EMPTY},
    {"WEGE3", "WEG ON", "WEGE3.SA", 2, true, EMPTY},
    {"USD", "US Dollar", "BRL=X", 2, true, EMPTY},
    {"BTC", "Bitcoin", "BTC-USD", 0, true, EMPTY}, // quoted in dollars, converted
    {"MGLU3", "Magazine Luiza ON", "MGLU3.SA", 2, true, EMPTY},
    {"ABEV3", "Ambev ON", "ABEV3.SA", 2, true, EMPTY},
};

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
