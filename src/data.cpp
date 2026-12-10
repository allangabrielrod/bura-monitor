#include "data.h"
#include "ui/icons.h"

const Stock STOCKS[STOCK_COUNT] = {
    {"PETR4", "Petrobras PN", 38.42f, 1.24f, 2, true},
    {"VALE3", "Vale ON", 61.05f, -0.87f, 2, true},
    {"ITUB4", "Itaú Unibanco PN", 35.90f, 0.32f, 2, true},
    {"IBOV", "Ibovespa", 128455, 0.58f, 0, false},
    {"BBAS3", "Banco do Brasil ON", 27.64f, -1.10f, 2, true},
    {"WEGE3", "WEG ON", 52.18f, 2.05f, 2, true},
    {"USD", "Dólar comercial", 5.42f, -0.21f, 2, true},
    {"BTC", "Bitcoin", 358200, 1.80f, 0, true},
    {"MGLU3", "Magazine Luiza ON", 9.87f, -2.30f, 2, true},
    {"ABEV3", "Ambev ON", 11.42f, 0.15f, 2, true},
};

#define URL "https://www.infomoney.com.br/mercados/"
const News NEWS[NEWS_COUNT] = {
    {"14:20", "InfoMoney", "Ibovespa sobe puxado por Petrobras e bancos",
     "O índice avança 0,58% no meio da tarde, perto dos 128 mil pontos. Petrobras sobe com a alta do petróleo no exterior, e os grandes bancos acompanham depois de resultados acima do esperado.", URL},
    {"13:55", "Valor", "Dólar recua para R$ 5,42 com entrada de capital estrangeiro",
     "A moeda americana cai 0,21% frente ao real. Operadores citam o fluxo de investidores estrangeiros para a bolsa e a expectativa de juros estáveis no Brasil.", URL},
    {"13:10", "Exame", "Vale anuncia novo programa de recompra de ações",
     "A mineradora poderá recomprar até 150 milhões de ações nos próximos 18 meses. As ações recuam 0,87% num dia de queda do minério de ferro na China.", URL},
    {"12:40", "Estadão", "Mercado espera manutenção da Selic na última reunião do ano",
     "A maioria dos economistas consultados prevê juros parados na decisão da próxima semana. O foco está no comunicado e em sinais sobre o primeiro semestre.", URL},
    {"11:58", "InfoMoney", "WEG amplia fábrica e eleva projeção de receita para 2027",
     "A fabricante de motores vai investir na ampliação da unidade de Jaraguá do Sul. As ações sobem 2,05% e lideram os ganhos do índice.", URL},
    {"11:15", "Reuters", "Petróleo Brent opera em alta no exterior",
     "O barril sobe mais de 1% com sinais de oferta menor. A alta ajuda as petroleiras listadas na bolsa brasileira.", URL},
    {"10:30", "Folha", "Varejo tem melhor novembro desde 2021, aponta pesquisa",
     "As vendas do comércio cresceram puxadas pela Black Friday e pelo crédito mais barato. Varejistas de eletrônicos tiveram o melhor desempenho.", URL},
};

const Forecast FORECAST[FORECAST_COUNT] = {
    {{"Sáb", "Sat", "Sáb"}, ICON_SUN, false, 31, 20},
    {{"Dom", "Sun", "Dom"}, ICON_CLOUD_RAIN, true, 24, 18},
    {{"Seg", "Mon", "Lun"}, ICON_CLOUD_SUN, false, 26, 18},
    {{"Ter", "Tue", "Mar"}, ICON_CLOUD_SUN, false, 28, 19},
    {{"Qua", "Wed", "Mié"}, ICON_CLOUD_DRIZZLE, true, 25, 19},
};

const Weather WEATHER = {{"Parcialmente nublado", "Partly cloudy", "Parcialmente nublado"}, 27, 30, 19, 29, 68, 40};
