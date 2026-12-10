// Internal: screen builders and the state they share.
#pragma once
#include "kit.h"

struct UiState {
    Screen screen = SCR_BOOT;
    bool online = true;
    bool reconf = false;
    bool confirmReset = false;
    int portalStep = 0;
    int bootStage = 0;
    int stock = 0;  // STOCKS index shown in detail
    int period = 0; // 1D 5D 1M 1A
    int news = 0;
    int tileOffset = 0;
    int headline = 0; // NEWS index on the dashboard
    lv_obj_t *list = nullptr; // scrollable list, whose position redraws keep
};
extern UiState ui;

// Per-second hook for the current screen (cleared on every rebuild).
extern void (*onSecond)();
// Updates the current screen in place when data arrives; without it, rebuilt.
extern void (*onData)();

void buildSetup(lv_obj_t *root);   // setup, boot and offline screens (full height)
void buildContent(lv_obj_t *body); // screens that sit under the top bar
void goEvent(lv_event_t *e);       // tap handler: show the screen passed as arg
void changed();                    // save settings and rebuild

// Number of followed stocks and the STOCKS index of the n-th one.
int followedCount();
int followed(int n);
// A BRL amount of that stock in the chosen currency; NAN without a rate.
float inCurrency(int stock, float value);
const char *currencySymbol();
