#include "net.h"
#include "fetch.h"
#include <Arduino.h>
#include <DNSServer.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_random.h>
#include <time.h>
#include "../app.h"
#include "../data.h"
#include "../feed.h"
#include "../ui/kit.h"
#include "portal.h"

constexpr uint32_t CONNECT_TIMEOUT = 20000, RETRY_EVERY = 30000, AP_LINGER = 8000;
constexpr uint32_t SUMMARY_LINGER = 60000; // then it restarts by itself

enum class State { Idle, Booting, Run, Join, Connecting, Failed };

static State state = State::Idle;
static uint32_t since = 0, lastRetry = 0, closeApAt = 0;
static DNSServer dns;
static WebServer server(80);
static bool serving = false, apOpen = false, clockStarted = false;
static bool filled = false; // all the data has arrived at least once
// The setup network does not give all its memory back, and HTTPS needs it:
// setup ends in a restart.
static bool restartDue = false;
static int stage = -1;      // boot progress on screen
static String joinSsid; // network the phone asked to try, during setup
static uint32_t joinStart = 0;
static NetInfo info = {"", "", "", 0};

static void enter(State s) {
    state = s;
    since = millis();
}

static void startClock() {
    if (clockStarted) return;
    // The zone of the chosen city; the weather service keeps it up to date.
    char zone[24];
    zoneName(place.offset, zone, sizeof zone);
    configTzTime(zone, "pool.ntp.org", "time.google.com");
    clockStarted = true;
}

static bool clockSet() { return time(nullptr) > 1700000000; }

static void connect() {
    WiFi.begin(settings.ssid, settings.pass);
    lastRetry = millis();
}

// ---- web ----

static String quoted(const char *s) {
    String out = "\"";
    for (; *s; s++) {
        const unsigned char c = *s;
        if (c == '"' || c == '\\') out += '\\';
        if (c < 0x20) {
            char esc[8];
            snprintf(esc, sizeof esc, "\\u%04x", c);
            out += esc;
        } else out += (char)c;
    }
    return out + "\"";
}

static void sendConfig() {
    String j = "{\"setup\":";
    j += apOpen ? "true" : "false";
    j += ",\"city\":" + quoted(settings.city);
    j += ",\"lang\":" + String(settings.lang);
    if (place.known) {
        j += ",\"lat\":" + String(place.lat, 4);
        j += ",\"lon\":" + String(place.lon, 4);
    }
    auto asset = [&j](const char *symbol, const char *name) {
        char ticker[16];
        tickerFor(symbol, ticker, sizeof ticker);
        j += "[" + quoted(symbol) + "," + quoted(name) + "," + quoted(ticker) + "]";
    };
    j += ",\"assets\":[";
    for (int i = 0; i < stockCount; i++) {
        if (i) j += ',';
        asset(STOCKS[i].symbol, STOCKS[i].name);
    }
    j += "],\"popular\":[";
    for (int i = 0; i < POPULAR_COUNT; i++) {
        if (i) j += ',';
        asset(POPULAR[i].symbol, POPULAR[i].name);
    }
    j += "]";
    j += ",\"cur\":" + String(settings.currency);
    j += ",\"iv\":" + String(settings.interval);
    j += ",\"theme\":" + String(settings.theme);
    j += ",\"nt\":" + String(topicMask(settings.topics));
    j += ",\"topics\":[";
    for (int i = 0; i < TOPIC_COUNT; i++) {
        if (i) j += ',';
        j += quoted(topicName(i, settings.lang));
    }
    j += "]";
    j += ",\"themes\":[";
    for (int i = 0; i < THEME_COUNT; i++) {
        const Theme &t = THEMES[i];
        char colors[80];
        snprintf(colors, sizeof colors, ",\"#%06x\",\"#%06x\",\"#%06x\",\"#%06x\",\"#%06x\"]", (unsigned)t.bg,
                 (unsigned)t.card, (unsigned)t.acc, (unsigned)t.up, (unsigned)t.down);
        if (i) j += ',';
        j += "[" + quoted(themeName(t)) + colors;
    }
    j += "]}";
    server.send(200, "application/json", j);
}

static void sendNetworks() {
    const int n = WiFi.scanComplete();
    if (n < 0) {
        if (n == WIFI_SCAN_FAILED) WiFi.scanNetworks(true);
        server.send(200, "application/json", "{\"pending\":true}");
        return;
    }
    String j = "{\"list\":[";
    bool first = true;
    for (int i = 0; i < n; i++) {
        const String name = WiFi.SSID(i);
        bool seen = name.isEmpty();
        for (int k = 0; k < i && !seen; k++) seen = WiFi.SSID(k) == name;
        if (seen) continue;
        if (!first) j += ',';
        first = false;
        j += "{\"name\":" + quoted(name.c_str()) + ",\"open\":";
        j += WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "true}" : "false}";
    }
    j += "]}";
    server.send(200, "application/json", j);
}

// During setup the phone asks to join first, so that cities can be searched
// and a wrong password shows up at once. Nothing is saved yet.
static void join() {
    if (!apOpen || !server.hasHeader("X-Bura")) {
        server.send(403);
        return;
    }
    const String ssid = server.arg("ssid"), pass = server.arg("pass");
    if (ssid.isEmpty() || ssid.length() >= sizeof settings.ssid || pass.length() >= sizeof settings.pass) {
        server.send(400);
        return;
    }
    WiFi.disconnect();
    WiFi.begin(ssid.c_str(), pass.c_str());
    joinSsid = ssid;
    joinStart = millis();
    server.send(204);
}

static void joinStatus() {
    const char *result = "connecting";
    const uint32_t waited = millis() - joinStart;
    if (WiFi.status() == WL_CONNECTED && waited > 1500 && WiFi.SSID() == joinSsid) {
        startClock(); // certificates need the time
        if (clockSet()) result = "ok";
    } else if (waited > CONNECT_TIMEOUT) {
        WiFi.disconnect();
        result = "failed";
    }
    server.send(200, "application/json", String("{\"state\":\"") + result + "\"}");
}

static long bounded(const char *name, long fallback, long max) {
    if (!server.hasArg(name)) return fallback;
    const long v = server.arg(name).toInt();
    return v < 0 || v > max ? fallback : v;
}

// One "symbol<tab>name" line for each asset the phone sent.
static void saveAssets(const String &text) {
    Asset list[WATCH_MAX] = {};
    int n = 0, at = 0;
    while (at < (int)text.length() && n < WATCH_MAX) {
        int end = text.indexOf('\n', at);
        if (end < 0) end = text.length();
        const int tab = text.indexOf('\t', at);
        if (tab > at && tab < end && tab - at < (int)sizeof list[n].symbol) {
            strlcpy(list[n].symbol, text.substring(at, tab).c_str(), sizeof list[n].symbol);
            const String name = text.substring(tab + 1, end);
            plainText(name.c_str(), name.length(), list[n].name, sizeof list[n].name);
            n++;
        }
        at = end + 1;
    }
    setAssets(list, n);
}

static void save() {
    // A header that other sites cannot add without CORS, which is never granted.
    if (!server.hasHeader("X-Bura")) {
        server.send(403);
        return;
    }
    if (apOpen) {
        const String ssid = server.arg("ssid"), pass = server.arg("pass");
        if (ssid.isEmpty() || ssid.length() >= sizeof settings.ssid || pass.length() >= sizeof settings.pass) {
            server.send(400);
            return;
        }
        strlcpy(settings.ssid, ssid.c_str(), sizeof settings.ssid);
        strlcpy(settings.pass, pass.c_str(), sizeof settings.pass);
    }
    if (server.hasArg("assets")) saveAssets(server.arg("assets"));
    // A city picked from the search comes with its coordinates.
    const String city = server.arg("city");
    if (!city.isEmpty() && server.hasArg("lat") && server.hasArg("lon")) {
        const float lat = server.arg("lat").toFloat(), lon = server.arg("lon").toFloat();
        if (lat >= -90 && lat <= 90 && lon >= -180 && lon <= 180) {
            plainText(city.c_str(), city.length(), settings.city, sizeof settings.city);
            place.lat = lat, place.lon = lon, place.known = true;
        }
    }
    settings.currency = bounded("cur", settings.currency, 2);
    settings.interval = bounded("iv", settings.interval, 3);
    settings.theme = bounded("theme", settings.theme, THEME_COUNT - 1);
    const long picked = bounded("nt", settings.topics, (1 << TOPIC_COUNT) - 1);
    if (picked) settings.topics = picked;
    server.send(204);

    if (apOpen) {
        closeApAt = 0;
        WiFi.disconnect();
        connect();
        enter(State::Connecting);
        uiShow(SCR_SETUP_CONNECTING);
    } else {
        plat::save();
        uiShow(uiScreen());
    }
}

static void serve() {
    if (serving) return;
    static bool routed = false;
    if (!routed) {
        routed = true;
        static const char *headers[] = {"X-Bura"};
        server.collectHeaders(headers, 1);
        server.on("/", HTTP_GET, [] {
            if (apOpen && (state == State::Join || state == State::Failed)) {
                uiSetPortalStep(0);
                uiShow(SCR_SETUP_PHONE);
            }
            server.send_P(200, "text/html; charset=utf-8", PORTAL_HTML);
        });
        server.on("/config", HTTP_GET, sendConfig);
        server.on("/scan", HTTP_GET, [] {
            if (apOpen) sendNetworks();
            else server.send(404);
        });
        server.on("/step", HTTP_GET, [] {
            if (apOpen) uiSetPortalStep(bounded("n", 0, 3));
            server.send(204);
        });
        server.on("/save", HTTP_POST, save);
        server.on("/join", HTTP_POST, join);
        server.on("/join", HTTP_GET, joinStatus);
        for (const char *path : {"/cities", "/assets"})
            server.on(path, HTTP_GET, [] {
                const String query = server.arg("q");
                if (!server.hasHeader("X-Bura") || query.isEmpty() || query.length() >= sizeof settings.city - 1) {
                    server.send(400);
                    return;
                }
                String json;
                const bool done = fetch::search(server.uri() == "/assets", query.c_str(), json);
                server.send(200, "application/json", done ? json : String("{\"pending\":true}"));
            });
        server.onNotFound([] {
            // Captive portal: phones probe random URLs to detect one.
            if (!apOpen) {
                server.send(404);
                return;
            }
            server.sendHeader("Location", "http://192.168.4.1/");
            server.send(302);
        });
    }
    server.begin();
    serving = true;
}

// ---- access point ----

static void openAp() {
    uint8_t mac[6];
    WiFi.macAddress(mac);
    snprintf(info.apSsid, sizeof info.apSsid, "Bura-%02X%02X", mac[4], mac[5]);
    // New password every time the setup network opens; it is shown on screen.
    snprintf(info.apPass, sizeof info.apPass, "coruja%04u", (unsigned)(esp_random() % 10000));
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(info.apSsid, info.apPass);
    dns.start(53, "*", WiFi.softAPIP());
    WiFi.scanNetworks(true);
    apOpen = true;
    closeApAt = 0;
    serve();
}

static void closeAp() {
    if (!apOpen) return;
    dns.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    apOpen = false;
    closeApAt = 0;
}

namespace plat {

NetInfo net() {
    strlcpy(info.ip, WiFi.localIP().toString().c_str(), sizeof info.ip);
    info.rssi = WiFi.RSSI();
    return info;
}

void startSetup() {
    WiFi.setAutoReconnect(false);
    WiFi.disconnect();
    openAp();
    uiSetPortalStep(0);
    enter(State::Join);
    uiShow(SCR_SETUP_JOIN);
}

// Neither of these has anything to save: Settings were stored on connecting,
// and what a cancelled setup changed was never stored.
void cancelSetup() { ESP.restart(); }

void finishSetup() { ESP.restart(); }

void retryConnect() {
    WiFi.disconnect();
    connect();
    if (state == State::Failed) {
        enter(State::Connecting);
        uiShow(SCR_SETUP_CONNECTING);
    }
}

} // namespace plat

namespace net {

void begin() {
    fetch::begin();
    WiFi.persistent(false); // credentials live in Settings
    WiFi.mode(WIFI_STA);
    if (!settings.configured) {
        uiShow(SCR_SETUP_LANG);
        return;
    }
    connect();
    enter(State::Booting);
    uiShow(SCR_BOOT);
}

void loop() {
    if (apOpen) dns.processNextRequest();
    if (serving) server.handleClient();
    if (closeApAt && millis() > closeApAt) closeAp();

    const bool up = WiFi.status() == WL_CONNECTED;
    fetch::loop(up, !restartDue && (state == State::Run || state == State::Booting));
    const uint32_t waited = millis() - since;
    switch (state) {
    case State::Booting:
        if (up) {
            startClock();
            serve();
            const int now = clockSet() ? 2 + min(fetch::loaded(), 1) : 1;
            if (now != stage) uiSetBootProgress(stage = now);
            // The interface only opens once everything it shows is here.
            if (clockSet() && fetch::loaded() == 2) {
                Serial.printf("boot: loaded after %u s\n", (unsigned)(waited / 1000));
                filled = true;
                Serial.printf("page: http://%s/\n", WiFi.localIP().toString().c_str());
                enter(State::Run);
                uiShow(SCR_DASHBOARD);
            }
        } else if (waited > CONNECT_TIMEOUT) {
            enter(State::Run);
            uiSetOnline(false);
            uiShow(SCR_OFFLINE);
        }
        break;
    case State::Run:
        if (restartDue) {
            if (waited > SUMMARY_LINGER) ESP.restart();
            break;
        }
        // Coming from the setup summary or from the offline screen: load first.
        filled = filled || fetch::loaded() == 2;
        if (!filled && up && (uiScreen() >= SCR_DASHBOARD || uiScreen() == SCR_OFFLINE)) {
            uiSetOnline(true);
            stage = -1;
            enter(State::Booting);
            uiShow(SCR_BOOT);
            break;
        }
        uiSetOnline(up);
        if (up) {
            startClock();
            serve();
        } else if (millis() - lastRetry > RETRY_EVERY) {
            WiFi.disconnect();
            connect();
        }
        break;
    case State::Connecting:
        if (up && waited > 1500 && WiFi.SSID() == settings.ssid) {
            settings.configured = true;
            restartDue = true;
            plat::save();
            Serial.printf("page: http://%s/\n", WiFi.localIP().toString().c_str());
            plat::applyBrightness();
            WiFi.setAutoReconnect(true);
            startClock();
            uiSetOnline(true);
            uiSetReconfiguring(false);
            // Give the phone time to read the answer before the network goes away.
            closeApAt = millis() + AP_LINGER;
            enter(State::Run);
            uiShow(SCR_SETUP_DONE);
        } else if (waited > CONNECT_TIMEOUT) {
            WiFi.disconnect();
            enter(State::Failed);
            uiShow(SCR_SETUP_ERROR);
        }
        break;
    default:
        break;
    }
}

} // namespace net
