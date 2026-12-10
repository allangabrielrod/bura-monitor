#include "feed.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- quotes ----

void quoteFilter(JsonDocument &filter) {
    JsonObject result = filter["chart"]["result"][0].to<JsonObject>();
    for (const char *key : {"regularMarketPrice", "chartPreviousClose", "regularMarketDayHigh", "regularMarketDayLow", "currency"})
        result["meta"][key] = true;
    result["indicators"]["quote"][0]["open"] = true;
    result["indicators"]["quote"][0]["close"] = true;
}

int thin(const float *in, int count, float *out, int max) {
    if (count <= max) {
        memmove(out, in, count * sizeof *in);
        return count;
    }
    for (int i = 0; i < max; i++) out[i] = in[(long)i * (count - 1) / (max - 1)];
    return max;
}

bool parseQuote(JsonVariantConst response, Quote &out) {
    JsonVariantConst result = response["chart"]["result"][0];
    JsonVariantConst meta = result["meta"];
    out.price = meta["regularMarketPrice"] | 0.0f;
    if (!(out.price > 0)) return false;
    out.previous = meta["chartPreviousClose"] | 0.0f;
    snprintf(out.currency, sizeof out.currency, "%s", meta["currency"] | "");
    out.high = meta["regularMarketDayHigh"] | out.price;
    out.low = meta["regularMarketDayLow"] | out.price;

    JsonVariantConst quote = result["indicators"]["quote"][0];
    out.open = 0;
    for (JsonVariantConst v : quote["open"].as<JsonArrayConst>())
        if (v.is<float>()) {
            out.open = v.as<float>();
            break;
        }
    // Gaps come as null. Thin on the fly: a long range has more points than we keep.
    JsonArrayConst close = quote["close"].as<JsonArrayConst>();
    int total = 0;
    for (JsonVariantConst v : close)
        if (v.is<float>()) total++;
    const int wanted = total < HISTORY_POINTS ? total : HISTORY_POINTS;
    int seen = 0;
    out.count = 0;
    for (JsonVariantConst v : close) {
        if (!v.is<float>()) continue;
        if (out.count < wanted && seen == (wanted > 1 ? (long)out.count * (total - 1) / (wanted - 1) : 0))
            out.values[out.count++] = v.as<float>();
        seen++;
    }
    return true;
}

int parseAssets(JsonVariantConst response, FoundAsset *out) {
    int n = 0;
    for (JsonVariantConst q : response["quotes"].as<JsonArrayConst>()) {
        if (n == FOUND_COUNT) break;
        const char *symbol = q["symbol"] | "", *type = q["quoteType"] | "";
        FoundAsset &f = out[n];
        // Futures and options expire: nothing to leave on a desk.
        if (!*symbol || strlen(symbol) >= sizeof f.symbol || !strcmp(type, "FUTURE") || !strcmp(type, "OPTION")) continue;
        snprintf(f.symbol, sizeof f.symbol, "%s", symbol);
        const char *name = q["shortname"] | "";
        if (!*name) name = q["longname"] | symbol;
        plainText(name, strlen(name), f.name, sizeof f.name);
        const char *kind = q["typeDisp"] | "", *exchange = q["exchDisp"] | "";
        char info[64];
        snprintf(info, sizeof info, "%s%s%s", kind, *kind && *exchange ? " · " : "", exchange);
        plainText(info, strlen(info), f.info, sizeof f.info);
        n++;
    }
    return n;
}

// ---- weather ----

int parsePlaces(JsonVariantConst response, Found *out) {
    int n = 0;
    for (JsonVariantConst place : response["results"].as<JsonArrayConst>()) {
        if (n == FOUND_COUNT) break;
        if (!place["latitude"].is<float>() || !place["longitude"].is<float>()) continue;
        Found &f = out[n];
        const char *name = place["name"] | "";
        plainText(name, strlen(name), f.name, sizeof f.name);
        if (!f.name[0]) continue;
        const char *state = place["admin1"] | "", *country = place["country"] | "";
        char region[96];
        snprintf(region, sizeof region, "%s%s%s", state, *state && *country ? ", " : "", country);
        plainText(region, strlen(region), f.region, sizeof f.region);
        f.lat = place["latitude"];
        f.lon = place["longitude"];
        n++;
    }
    return n;
}

void zoneName(int32_t offset, char *out, size_t size) {
    // POSIX counts westwards, so the sign flips: UTC-3 is "<-03>3".
    const int minutes = (offset < 0 ? -offset : offset) / 60, h = minutes / 60, m = minutes % 60;
    snprintf(out, size, "<%c%02d%02d>%s%d:%02d", offset < 0 ? '-' : '+', h, m, offset > 0 ? "-" : "", h, m);
}

static int small(JsonVariantConst v) {
    const float f = v | 0.0f;
    return f > 127 ? 127 : f < -128 ? -128 : (int)lroundf(f);
}

// Days since 1970-01-01 of a calendar date.
static long daysFromCivil(int y, int m, int d) {
    y -= m <= 2;
    const long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (long)doe - 719468;
}

bool parseWeather(JsonVariantConst response, Weather &out) {
    JsonVariantConst now = response["current"], days = response["daily"];
    if (!now["temperature_2m"].is<float>() || days["time"].size() < FORECAST_COUNT + 1) return false;
    out = {};
    out.valid = true;
    out.offset = response["utc_offset_seconds"] | 0;
    out.temp = small(now["temperature_2m"]);
    out.feels = small(now["apparent_temperature"]);
    out.humidity = small(now["relative_humidity_2m"]);
    out.code = now["weather_code"] | 0;
    out.max = small(days["temperature_2m_max"][0]);
    out.min = small(days["temperature_2m_min"][0]);
    out.rain = small(days["precipitation_probability_max"][0]);
    for (int i = 0; i < FORECAST_COUNT; i++) {
        int y, m, d;
        const char *date = days["time"][i + 1] | "";
        if (sscanf(date, "%d-%d-%d", &y, &m, &d) != 3) return false;
        Forecast &f = out.days[i];
        f.weekday = (int8_t)((daysFromCivil(y, m, d) + 4) % 7);
        f.code = days["weather_code"][i + 1] | 0;
        f.max = small(days["temperature_2m_max"][i + 1]);
        f.min = small(days["temperature_2m_min"][i + 1]);
    }
    return true;
}

// ---- text ----

static void put(uint32_t cp, char *out, size_t &n, size_t size) {
    char bytes[3];
    size_t count = 0;
    if (cp < 0x80) bytes[count++] = (char)cp;
    else if (cp < 0x800) {
        bytes[count++] = (char)(0xC0 | (cp >> 6));
        bytes[count++] = (char)(0x80 | (cp & 0x3F));
    } else {
        bytes[count++] = (char)(0xE0 | (cp >> 12));
        bytes[count++] = (char)(0x80 | ((cp >> 6) & 0x3F));
        bytes[count++] = (char)(0x80 | (cp & 0x3F));
    }
    if (n + count < size) {
        memcpy(out + n, bytes, count);
        n += count;
    } else n = size; // full
}

// One UTF-8 character or &entity; starting at p; advances p.
static uint32_t next(const char *&p, const char *end) {
    const unsigned char c = (unsigned char)*p;
    if (c == '&') {
        const char *semi = (const char *)memchr(p, ';', end - p < 10 ? end - p : 10);
        if (semi) {
            const char *name = p + 1;
            const size_t len = semi - name;
            uint32_t cp = 0;
            if (len > 1 && name[0] == '#')
                cp = (name[1] == 'x' || name[1] == 'X') ? strtoul(name + 2, nullptr, 16) : strtoul(name + 1, nullptr, 10);
            else {
                static const struct { const char *n; uint32_t cp; } NAMED[] = {
                    {"amp", '&'}, {"lt", '<'}, {"gt", '>'}, {"quot", '"'}, {"apos", '\''}, {"nbsp", ' '}};
                for (const auto &e : NAMED)
                    if (strlen(e.n) == len && !memcmp(e.n, name, len)) cp = e.cp;
            }
            if (cp) {
                p = semi + 1;
                return cp;
            }
        }
    }
    int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
    uint32_t cp = extra ? c & (0x3F >> extra) : c;
    p++;
    while (extra-- && p < end && ((unsigned char)*p & 0xC0) == 0x80) cp = (cp << 6) | (*p++ & 0x3F);
    return cp;
}

// Maps a character onto the font's range; 0 drops it.
static uint32_t drawable(uint32_t cp) {
    if (cp == '\n' || cp == '\r' || cp == '\t' || cp == 0xA0 || cp == 0x2009 || cp == 0x202F) return ' ';
    if (cp >= 0x2018 && cp <= 0x201B) return '\'';
    if (cp >= 0x201C && cp <= 0x201F) return '"';
    if (cp == 0x2010 || cp == 0x2011) return '-';
    if ((cp >= 0x20 && cp <= 0x7E) || (cp > 0xA0 && cp <= 0xFF && cp != 0xAD)) return cp;
    if (cp == 0x2013 || cp == 0x2014 || cp == 0x2022 || cp == 0x2026 || cp == 0x20AC || cp == 0x2212) return cp;
    if (cp >= 0x100 && cp <= 0x17F) {
        // Latin Extended-A, in order from U+0100.
        static const char PLAIN[] = "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiIiJjKkkLlLlLlLlLl"
                                    "NnNnNnnNnOoOoOoOoRrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";
        return PLAIN[cp - 0x100];
    }
    if (cp == 0x218 || cp == 0x219) return cp == 0x218 ? 'S' : 's';
    if (cp == 0x21A || cp == 0x21B) return cp == 0x21A ? 'T' : 't';
    return 0;
}

void plainText(const char *in, size_t length, char *out, size_t size) {
    // Descriptions carry HTML, either inside CDATA or escaped. So: drop CDATA
    // markers, undo one level of escaping if the markup was escaped, then
    // remove tags and decode what is left.
    const char *end = in + length;
    size_t n = 0;
    bool tag = false, space = false, escapedTag = false;
    for (const char *p = in; p < end && n < size;) {
        if (end - p >= 9 && !memcmp(p, "<![CDATA[", 9)) {
            p += 9;
            continue;
        }
        if (end - p >= 3 && !memcmp(p, "]]>", 3)) {
            p += 3;
            continue;
        }
        if (*p == '<') {
            tag = true;
            p++;
            continue;
        }
        if (end - p >= 4 && !memcmp(p, "&lt;", 4) && (p[4] == '/' || (p[4] >= 'a' && p[4] <= 'z'))) {
            escapedTag = true;
            p += 4;
            continue;
        }
        if ((tag && *p == '>') || (escapedTag && end - p >= 4 && !memcmp(p, "&gt;", 4))) {
            p += *p == '>' ? 1 : 4;
            tag = escapedTag = false;
            space = true;
            continue;
        }
        if (tag || escapedTag) {
            p++;
            continue;
        }
        uint32_t cp = next(p, end);
        // "&amp;#x2019;" is an entity escaped twice.
        if (cp == '&' && p < end && *p == '#') {
            const char *semi = (const char *)memchr(p, ';', end - p < 9 ? end - p : 9);
            if (semi) {
                cp = (p[1] == 'x' || p[1] == 'X') ? strtoul(p + 2, nullptr, 16) : strtoul(p + 1, nullptr, 10);
                p = semi + 1;
            }
        }
        cp = drawable(cp);
        if (!cp) continue;
        if (cp == ' ') {
            space = true;
            continue;
        }
        if (space && n) put(' ', out, n, size);
        space = false;
        if (n < size) put(cp, out, n, size);
    }
    if (n < size) {
        out[n] = 0;
        return;
    }
    // Did not fit: back up to a character boundary and mark the cut.
    n = size - 4;
    while (n && ((unsigned char)out[n] & 0xC0) == 0x80) n--;
    memcpy(out + n, "\xE2\x80\xA6", 4);
}

// ---- news ----

time_t parseDate(const char *text) {
    int y, mo, d, h, mi, s = 0, zone = -300; // Brasília, in hhmm
    char month[4] = "";
    if (sscanf(text, "%d-%d-%dT%d:%d:%d", &y, &mo, &d, &h, &mi, &s) < 5) {
        const char *comma = strchr(text, ',');
        const char *p = comma ? comma + 1 : text;
        char z[8] = "";
        if (sscanf(p, "%d %3s %d %d:%d:%d %7s", &d, month, &y, &h, &mi, &s, z) < 6) return 0;
        const char *at = strstr("JanFebMarAprMayJunJulAugSepOctNovDec", month);
        if (!at || strlen(month) != 3) return 0;
        mo = (int)(at - strstr("JanFebMarAprMayJunJulAugSepOctNovDec", "Jan")) / 3 + 1;
        zone = (z[0] == '+' || z[0] == '-') ? atoi(z) : 0; // GMT, UTC
        static const struct { const char *name; int zone; } US[] = {
            {"EST", -500}, {"EDT", -400}, {"CST", -600}, {"CDT", -500}, {"PST", -800}, {"PDT", -700}};
        for (const auto &u : US)
            if (!strcmp(z, u.name)) zone = u.zone;
    }
    if (mo < 1 || mo > 12 || y < 2000 || y > 2100) return 0;
    const int offset = (zone / 100) * 3600 + (zone % 100) * 60;
    return (time_t)(daysFromCivil(y, mo, d) * 86400L + h * 3600 + mi * 60 + s - offset);
}

// Contents of <tag ...>…</tag>; up to the end if the item was cut off.
static const char *field(const char *item, const char *tag, size_t &length) {
    char open[16], close[16];
    snprintf(open, sizeof open, "<%s", tag);
    snprintf(close, sizeof close, "</%s>", tag);
    for (const char *p = strstr(item, open); p; p = strstr(p + 1, open)) {
        const char after = p[strlen(open)];
        if (after != '>' && after != ' ') continue;
        const char *start = strchr(p, '>');
        if (!start) break;
        start++;
        const char *end = strstr(start, close);
        length = end ? (size_t)(end - start) : strlen(start);
        return start;
    }
    length = 0;
    return nullptr;
}

// A web address without tracking parameters, short enough for a small QR code.
static void address(const char *in, size_t length, char *out, size_t size) {
    while (length && (unsigned char)*in <= ' ') in++, length--;
    if (length >= 9 && !memcmp(in, "<![CDATA[", 9)) in += 9, length -= 9;
    size_t n = 0;
    while (n < length && n + 1 < size && (unsigned char)in[n] > ' ' && !strchr("?#<]", in[n])) out[n] = in[n], n++;
    const bool cut = n + 1 == size && n < length && !strchr("?#<] \r\n\t", in[n]);
    out[n] = 0;
    if (cut || (strncmp(out, "https://", 8) && strncmp(out, "http://", 7))) out[0] = 0;
}

bool parseItem(const char *item, const char *source, News &out) {
    size_t length;
    const char *text = field(item, "title", length);
    if (!text) return false;
    out = {};
    plainText(text, length, out.title, sizeof out.title);
    if (!out.title[0]) return false;
    snprintf(out.source, sizeof out.source, "%s", source);
    if ((text = field(item, "description", length))) plainText(text, length, out.summary, sizeof out.summary);
    if ((text = field(item, "link", length))) address(text, length, out.url, sizeof out.url);
    if ((text = field(item, "pubDate", length))) {
        char date[48] = "";
        plainText(text, length, date, sizeof date);
        out.when = parseDate(date);
    }
    return true;
}

void addNews(News *list, int &count, const News &story) {
    int at = 0;
    while (at < count && list[at].when >= story.when) at++;
    if (at >= NEWS_COUNT) return;
    if (count < NEWS_COUNT) count++;
    for (int i = count - 1; i > at; i--) list[i] = list[i - 1];
    list[at] = story;
}

void interleave(News *list, const News *stories, int count, int slot, int topics) {
    for (int i = 0; i < count && i * topics + slot < NEWS_COUNT; i++) list[i * topics + slot] = stories[i];
}

int compact(News *list) {
    int n = 0;
    for (int i = 0; i < NEWS_COUNT; i++)
        if (list[i].title[0]) {
            if (i != n) list[n] = list[i];
            n++;
        }
    return n;
}

bool ItemReader::feed(char c) {
    static const char OPEN[] = "<item", CLOSE[] = "</item>";
    const char *const mark = inside ? CLOSE : OPEN;
    const size_t full = inside ? sizeof CLOSE - 1 : sizeof OPEN - 1;
    if (inside) {
        if (length < HEAD) buffer[length++] = c;
        else tail[dropped++ % TAIL] = c;
    }
    if (matched == sizeof OPEN - 1 && !inside) {
        // "<item>" or "<item ...>", not "<items>".
        matched = 0;
        if (c == '>' || c == ' ' || c == '\n') {
            inside = true;
            length = dropped = 0;
            return false;
        }
    }
    matched = c == mark[matched] ? matched + 1 : c == mark[0] ? 1 : 0;
    if (!inside || matched < full) return false;
    const size_t kept = dropped < TAIL ? dropped : TAIL;
    for (size_t i = dropped - kept; i < dropped; i++) buffer[length++] = tail[i % TAIL];
    buffer[length] = 0;
    inside = false;
    matched = 0;
    return true;
}
