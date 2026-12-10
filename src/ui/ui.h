// Public interface of the UI.
#pragma once

enum Screen {
    SCR_BOOT,
    SCR_SETUP_LANG, SCR_SETUP_JOIN, SCR_SETUP_PHONE, SCR_SETUP_CONNECTING, SCR_SETUP_ERROR, SCR_SETUP_DONE,
    SCR_OFFLINE,
    SCR_DASHBOARD, SCR_STOCKS, SCR_DETAIL, SCR_NEWS, SCR_NEWS_DETAIL, SCR_WEATHER,
    SCR_SETTINGS, SCR_SET_DISPLAY, SCR_SET_REGION, SCR_SET_DATA, SCR_SET_CONNECTION, SCR_SET_SYSTEM,
    SCR_SET_ADVANCED, SCR_THEMES,
    SCR_COUNT
};

void uiBegin();
void uiShow(Screen s); // safe to call from event callbacks
Screen uiScreen();
void uiSetOnline(bool online);
enum { DATA_QUOTES = 1, DATA_WEATHER = 2, DATA_NEWS = 4 };
void uiDataChanged(int what);          // updates the screen if it shows any of that
bool uiDetail(int *stock, int *period); // true while a stock chart is shown
void uiSetReconfiguring(bool on);    // setup was reopened on a configured device
void uiSetPortalStep(int step);      // 0 wifi, 1 stocks, 2 city, 3 preferences
void uiSetBootProgress(int stage);   // 0 Wi-Fi, 1 clock, 2 weather, 3 quotes and news
