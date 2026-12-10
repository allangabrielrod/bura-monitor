# CLAUDE.md

Bura Monitor: a stocks, news and weather display for the ESP32-2432S028R ("Cheap Yellow Display"), built with PlatformIO, Arduino, LVGL 9.2 and LovyanGFX. What the product does is in [SPEC.md](SPEC.md); setup for people is in [README.md](README.md).

## Commands

`pio` may not be on `PATH`; it is then at `~/.platformio/penv/bin/pio`.

```sh
pio run                      # build the firmware (the default environment)
pio run -t upload            # flash the board
pio test -e native           # UI tests on the host
tools/sim/run.sh <dir> [0|1|2]   # render every screen to <dir> (0 pt, 1 en, 2 es)
python3 tools/sim/ppm2png.py <dir> <outdir>
```

Run `pio test -e native` and `pio run` before calling a change done. For anything visual, render the screens and look at them, in landscape and portrait (`l-*` and `p-*`).

A serial monitor holds the port and makes uploads fail.

## Layout

| Path | Contents |
|---|---|
| `src/ui/` | LVGL screens and widgets. No Arduino code: it also builds on the host |
| `src/app.h` | `Settings`, and the `plat::` functions the UI needs from the platform |
| `src/main.cpp`, `src/hw/` | Display, touch, storage |
| `src/net/` | Wi-Fi, captive portal, phone page (`portal.h`) |
| `src/data.cpp` | Data last received; read and written on the UI thread only |
| `src/feed.cpp` | Portable parsers for quotes, weather and RSS, tested on the host |
| `src/net/fetch.cpp` | Background task that downloads over HTTPS, and the refresh schedule |
| `tools/sim/sample.h` | Made-up data for the renderer and tests only |
| `test/test_ui/`, `tools/sim/` | Host tests and renderer, each with its own `plat::` stubs |

## Rules

- **Keep `src/ui/` portable.** Reach hardware only through `plat::`. A new `plat::` function needs an implementation in `src/main.cpp` or `src/net/net.cpp`, and stubs in both `test/test_ui/test_main.cpp` and `tools/sim/sim.cpp`.
- **Memory is tight.** LVGL has a 48 KB heap on the board; the tests fail if a screen exceeds it. Static RAM is nearly full, so put large buffers on the heap. HTTPS needs tens of KB free, so only one request runs at a time.
- **Screens must work with no data.** Everything is empty until the first fetch.
- **Every visible string has three languages.** English is the default. On the device use `tx(en, pt, es)`, or the tables in `kit.cpp`. On the phone page the English string is the key in `STRINGS`. Language index: 0 Portuguese, 1 English, 2 Spanish.
- **`Settings` is saved as one binary blob.** If its layout changes, bump the key (`settings1`) in `src/main.cpp`; users then redo setup.
- **Add user-visible changes to [CHANGELOG.md](CHANGELOG.md)** under *Unreleased*.
- **Fonts and icons are generated.** Do not edit `src/fonts/` or `src/ui/icons.h`; use `tools/gen_fonts.py`. Text fonts cover Latin-1 and a few symbols, and the 48 px font only digits and `:`.
- **The logo is generated** from the owl in `src/ui/owl.cpp` by `tools/gen_logo.js`.
- **Switch screens with `uiShow()`**, which rebuilds on the next LVGL tick, so it is safe in event callbacks.
- **Treat network names, form values and other outside input as untrusted.** Escape what goes into JSON, bound what comes from `/save`, and use `textContent` on the phone page.

## Hardware notes

- The panel driver is `Panel_ST7789`. Some boards sold under the same name use ILI9341 (see `src/hw/display.h`).
- Touch is calibrated on first boot and stored apart from the settings.
- `espressif32` is pinned to 9.0.0 in `platformio.ini`.
- `tools/skip_lvgl_asm.py` keeps LVGL's ARM assembly out of the ESP32 build.
