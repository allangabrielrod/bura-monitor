// State shared by the UI and the platform (device firmware or host simulator).
#pragma once
#include <stdint.h>

struct Settings {
    uint8_t lang = 1;        // 0 pt-BR, 1 en-US (default), 2 es-ES
    uint8_t currency = 0;    // 0 BRL, 1 USD, 2 EUR
    uint8_t interval = 1;    // index into {1, 5, 15, 30} minutes
    uint8_t theme = 0;       // index into THEMES
    uint8_t brightness = 70; // percent, 10..100
    bool portrait = false;
    bool configured = false;
    uint8_t topics = 1; // news categories, bit i = Topic i; 0 (older saves) means finance
    uint16_t stocks = 0x007F; // from the fixed list of earlier versions: bit i = POPULAR[i]
    char city[40] = "São Paulo";
    char ssid[33] = "";
    char pass[65] = "";
};

struct NetInfo {
    char apSsid[20];
    char apPass[16];
    char ip[16];
    int rssi;
};

struct SysInfo {
    float tempC;
    int memUsedKb, memTotalKb;
    int cpuPct;
    uint32_t uptimeS;
};

// Saved as a blob: a size change would discard what users have stored.
static_assert(sizeof(Settings) == 148, "bump the storage key in main.cpp");

extern Settings settings;

// Where settings.city is. Saved apart, so that Settings keeps its size.
struct Place {
    float lat = 0, lon = 0;
    int32_t offset = -3 * 3600; // seconds east of UTC, from the weather service
    bool known = false;         // coordinates picked on the phone
};
extern Place place;

// Implemented by the platform.
namespace plat {
void save();
void applyBrightness();
void applyRotation();
void restart();
void factoryReset();
void startSetup();  // open the access point and captive portal
void cancelSetup(); // drop them and go back to the saved network
// Leaves the setup summary: to the dashboard, by way of the boot screen while
// data is still missing.
void finishSetup();
void retryConnect();
NetInfo net();
SysInfo sys();
} // namespace plat
