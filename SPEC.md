# Bura Monitor specification

This describes what the firmware does today. Gaps are listed under [Not implemented](#not-implemented).

## Product

A desk display for stocks, news and weather, set up from a phone and used by touch. The mascot is a burrowing owl (*buraqueira*).

**Hardware:** ESP32-2432S028R, 2.8" 320×240 resistive touch screen, powered over USB.

## First use

1. Calibrate touch by tapping the four corners.
2. Choose a language: English (default), Português or Español.
3. The device opens the network `Bura-XXXX`, with a new password each time, and shows a QR code to join it.
4. A captive portal (`192.168.4.1`) asks, in order, for home Wi-Fi, stocks, city, and preferences (currency, refresh interval, theme, news categories). The device joins that Wi-Fi right after the first step, so a wrong password shows up at once, and searches cities for the phone: any city in the world, listed with state and country. Stocks are searched the same way.
5. The device connects within 20 seconds, or shows an error with *Try Again* and *Show Code*.
6. A summary screen restarts the device, on a tap or after a minute, and it loads the data and opens the dashboard. The setup network closes about 8 seconds after connecting.

## Later boots

The boot screen shows progress while Wi-Fi connects, the clock syncs over NTP and the first quotes, weather and news arrive. The interface opens only when all of them are there, also after first-time setup; a failed request is retried every 5 seconds. The boot screen shows the device address, so the city can be corrected from a phone. If Wi-Fi does not connect within 20 seconds, the offline screen offers to retry or to view saved data. The device retries every 30 seconds.

## Screens

A top bar with the owl, the time (except on the dashboard) and five tabs:

| Tab | Contents |
|---|---|
| Dashboard | Large clock, date, temperature, price tiles that rotate every 4 seconds, headlines that take turns and open on touch |
| Stocks | Followed stocks with sparklines; each opens a chart (1D, 5D, 1M, 1A) with open, high and low |
| News | Headlines; each opens a summary with a QR code to the article, with previous and next |
| Weather | Current conditions and a five-day forecast |
| Settings | Six areas, below |

| Settings area | Contents |
|---|---|
| Display | Brightness (10–100%), portrait, theme |
| Language & money | Language, currency (BRL, USD, EUR) |
| Data | Refresh interval (1, 5, 15, 30 min), number of stocks, city |
| Connection | Address and QR code of the phone page, signal, reopen setup |
| System | Temperature, memory and processor load with history, uptime |
| Advanced | Restart, or erase everything after confirmation |

Reopening setup keeps the settings, and *Cancel* restarts the device with what it had. A request that has not returned after five minutes also restarts it.

## Appearance

- Nine themes: Night (default), High contrast, Amber, Light, Cyan, Phosphor, Graphite & lime, Navy & coral, Paper.
- Plus Jakarta Sans and Lucide icons.
- The owl blinks, looks around and has a price spike running along its perch, in the top bar and on the boot, language and connecting screens.
- Every screen works in landscape and portrait.

## Data

All over HTTPS with certificate checks, without accounts or keys.

| Data | Source | Refreshed |
|---|---|---|
| Quotes, charts, USD and EUR rates | Yahoo Finance (unofficial) | At the chosen interval; charts when opened |
| Weather, time zone and city search | Open-Meteo | Every 30 min |
| News | RSS feeds for each category and language, listed in `src/net/fetch.cpp` | Every 15 min |

- News categories: Finance (default), Politics, Technology, Sports and Entertainment, chosen on the phone page.
- News is seven stories: the categories take turns, newest first, with at most four from each source.
- The clock shows the time of the chosen city, with the offset reported by the weather service, daylight saving included.
- Changing the language or city refetches at once. A failed request is retried after a minute.
- Values not yet received show as a dash, and screens say they are loading.

## Phone page on the home network

Once connected, the device serves the same page at its own address to edit stocks, city and preferences. Wi-Fi is changed only through setup.

| Route | Purpose |
|---|---|
| `GET /` | The page |
| `GET /config` | Current choices, suggested assets and themes |
| `GET /scan` | Nearby networks (setup only) |
| `GET /step` | Moves the progress shown on the device (setup only) |
| `POST /join`, `GET /join` | Tries the chosen network and reports the result (setup only) |
| `GET /cities?q=` | City search, asked by the device on the page's behalf |
| `GET /assets?q=` | Asset search, the same way |
| `POST /save` | Applies the choices; requires the `X-Bura` header |

## Storage and security

- Settings, including the Wi-Fi password, are kept unencrypted in the ESP32's flash.
- The phone page has **no password**: anyone on the same network can change stocks, city and preferences. The `X-Bura` header only stops other websites from submitting the form.
- *Erase everything* clears settings and touch calibration.

## Limits

- Between 1 and 12 followed assets: stocks, indices, funds, currencies and crypto that Yahoo Finance lists. Futures and options are left out.
- Prices are converted to the chosen currency; indices stay in points. An asset that cannot be quoted shows a dash.
- Data is kept in memory only, so after a restart without internet there is nothing to show.

## Not implemented

- Firmware updates over the air.
