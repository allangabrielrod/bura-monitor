#include "data.h"
#include "ui/icons.h"

const Stock STOCKS[STOCK_COUNT] = {
    {"PETR4", "Petrobras PN", 38.42f, 1.24f, 2, true},
    {"VALE3", "Vale ON", 61.05f, -0.87f, 2, true},
    {"ITUB4", "Itaú Unibanco PN", 35.90f, 0.32f, 2, true},
    {"IBOV", "Ibovespa", 128455, 0.58f, 0, false},
    {"BBAS3", "Banco do Brasil ON", 27.64f, -1.10f, 2, true},
    {"WEGE3", "WEG ON", 52.18f, 2.05f, 2, true},
    {"USD", "US Dollar", 5.42f, -0.21f, 2, true},
    {"BTC", "Bitcoin", 358200, 1.80f, 0, true},
    {"MGLU3", "Magazine Luiza ON", 9.87f, -2.30f, 2, true},
    {"ABEV3", "Ambev ON", 11.42f, 0.15f, 2, true},
};

#define URL "https://www.infomoney.com.br/mercados/"
const News NEWS[NEWS_COUNT] = {
    {"14:20", "InfoMoney", "Ibovespa climbs, led by Petrobras and banks",
     "The index is up 0.58% in mid-afternoon, close to 128 thousand points. Petrobras rises with oil prices abroad, and the large banks follow after better-than-expected results.", URL},
    {"13:55", "Valor", "Dollar slips to R$ 5.42 as foreign capital flows in",
     "The US currency is down 0.21% against the real. Traders point to foreign money moving into stocks and expectations of stable interest rates in Brazil.", URL},
    {"13:10", "Exame", "Vale announces a new share buyback program",
     "The miner may buy back up to 150 million shares over the next 18 months. The stock is down 0.87% on a day of falling iron ore prices in China.", URL},
    {"12:40", "Estadão", "Market expects the Selic rate to hold at the year's last meeting",
     "Most economists surveyed expect rates to stay put at next week's decision. The focus is on the statement and any signals about the first half.", URL},
    {"11:58", "InfoMoney", "WEG expands plant and raises its 2027 revenue forecast",
     "The motor maker will invest in expanding its Jaraguá do Sul unit. The shares are up 2.05% and lead the gains on the index.", URL},
    {"11:15", "Reuters", "Brent crude trades higher abroad",
     "The barrel is up more than 1% on signs of tighter supply. The rise helps the oil companies listed in Brazil.", URL},
    {"10:30", "Folha", "Retail has its best November since 2021, survey says",
     "Store sales grew on Black Friday and cheaper credit. Electronics retailers did best.", URL},
};

const Forecast FORECAST[FORECAST_COUNT] = {
    {{"Sáb", "Sat", "Sáb"}, ICON_SUN, false, 31, 20},
    {{"Dom", "Sun", "Dom"}, ICON_CLOUD_RAIN, true, 24, 18},
    {{"Seg", "Mon", "Lun"}, ICON_CLOUD_SUN, false, 26, 18},
    {{"Ter", "Tue", "Mar"}, ICON_CLOUD_SUN, false, 28, 19},
    {{"Qua", "Wed", "Mié"}, ICON_CLOUD_DRIZZLE, true, 25, 19},
};

const Weather WEATHER = {{"Parcialmente nublado", "Partly cloudy", "Parcialmente nublado"}, 27, 30, 19, 29, 68, 40};
