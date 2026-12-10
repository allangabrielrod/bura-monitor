<p align="center">
  <picture>
    <source media="(prefers-color-scheme: light)" srcset="docs/logo-light.svg">
    <img src="docs/logo.svg" alt="Bura Monitor: a pixel-art burrowing owl blinking on a quote line" width="520">
  </picture>
</p>

# Bura Monitor

[![CI](https://github.com/allangabrielrod/bura-monitor/actions/workflows/ci.yml/badge.svg)](https://github.com/allangabrielrod/bura-monitor/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-F59E0B.svg)](LICENSE)

A desk display for stocks, news and weather on an ESP32 "Cheap Yellow Display" (320×240 touch). The *buraqueira* (burrowing owl) keeps watch from the status bar.

Quotes come from Yahoo Finance, weather from [Open-Meteo](https://open-meteo.com/) and headlines from public RSS feeds. No account or API key is needed.

> **Quotes may be delayed and are not for trading decisions.** The Yahoo endpoint is unofficial and could stop working without notice.

[Features](#features) · [Hardware](#hardware) · [Install PlatformIO](#install-platformio) · [Flash](#build-and-flash) · [First use](#first-use) · [Development](#development)

## Features

- Dashboard with a large clock and rotating price tiles
- Stock list with sparklines, and a chart for each stock
- News with a summary and a QR code to read it on your phone
- Weather with a five-day forecast
- Setup from your phone: Wi-Fi, stocks, city and preferences
- Nine themes, three currencies, landscape or portrait
- System page with temperature, memory and processor load

## Hardware

An ESP32-2432S028R board with its 2.8" resistive touch screen and a USB cable. The firmware is built with [PlatformIO](https://platformio.org/), using LovyanGFX for the panel and touch and LVGL 9 for the UI.

Boards sold under this name come with different display controllers. The firmware is set up for the **ST7789**. If yours has an **ILI9341** and the screen looks wrong, change `Panel_ST7789` to `Panel_ILI9341` in `src/hw/display.h`. The same file has `invert` (colours look like a negative) and `rgb_order` (red and blue swapped).

## Install PlatformIO

You need one of the two: the VS Code extension or the command line.

### VS Code extension

The extension includes PlatformIO Core, so there is nothing else to install.

1. Install [VS Code](https://code.visualstudio.com/) and [Git](https://git-scm.com/). On Linux, also install Python's `venv` module (`sudo apt install python3-venv` on Debian and Ubuntu).
2. Open this folder. Accept the recommended extension, or search for **PlatformIO IDE** (`platformio.platformio-ide`) in the Extensions view.
3. Wait for it to finish setting up, then use the buttons in the status bar:

| Action | macOS | Windows and Linux |
|---|---|---|
| Build | `Cmd+Shift+B` | `Ctrl+Alt+B` |
| Upload | `Ctrl+Alt+U` | `Ctrl+Alt+U` |
| Serial monitor | `Ctrl+Alt+S` | `Ctrl+Alt+S` |

On Linux, also set up [serial port access](#linux).

### Command line

<details>
<summary><b>macOS</b></summary>

With [Homebrew](https://brew.sh/):

```sh
brew install platformio
```

Or with the official installer, which needs Python 3.9 or newer:

```sh
curl -fsSL -o get-platformio.py https://raw.githubusercontent.com/platformio/platformio-core-installer/master/get-platformio.py
python3 get-platformio.py
```

The installer does not add `pio` to your `PATH`. To do that:

```sh
mkdir -p ~/.local/bin
ln -s ~/.platformio/penv/bin/pio ~/.local/bin/pio
echo 'export PATH=$PATH:$HOME/.local/bin' >> ~/.zprofile
```

</details>

<a id="linux"></a>
<details>
<summary><b>Linux</b></summary>

Needs Python 3.9 or newer with the `venv` module. Do not use `sudo` for the installer.

```sh
sudo apt install python3-venv curl     # Debian and Ubuntu
curl -fsSL -o get-platformio.py https://raw.githubusercontent.com/platformio/platformio-core-installer/master/get-platformio.py
python3 get-platformio.py

mkdir -p ~/.local/bin
ln -s ~/.platformio/penv/bin/pio ~/.local/bin/pio
echo 'export PATH=$PATH:$HOME/.local/bin' >> ~/.profile
```

Give your user access to the serial port (also needed with the VS Code extension):

```sh
curl -fsSL https://raw.githubusercontent.com/platformio/platformio-core/develop/platformio/assets/system/99-platformio-udev.rules | sudo tee /etc/udev/rules.d/99-platformio-udev.rules
sudo udevadm control --reload-rules
sudo udevadm trigger
sudo usermod -a -G dialout $USER       # the group is "uucp" on Arch
```

Then sign out, sign back in and reconnect the board.

</details>

<a id="windows"></a>
<details>
<summary><b>Windows</b></summary>

1. Install [Python](https://www.python.org/downloads/) 3.9 or newer.
2. Save [get-platformio.py](https://raw.githubusercontent.com/platformio/platformio-core-installer/master/get-platformio.py), then run this in its folder:

   ```powershell
   python get-platformio.py
   ```

3. Add `%USERPROFILE%\.platformio\penv\Scripts\` to your user `Path` variable (search the Start menu for "environment variables"), then open a new terminal.

</details>

<br>

Check the installation with `pio --version`. See the [official instructions](https://docs.piolabs.com/get-started/install/installer-script) if something differs.

## Build and flash

Connect the board with a USB data cable, then:

```sh
pio run -t upload      # build and flash
pio device monitor     # serial log
```

Close the serial monitor before flashing again, or the port will be busy. If no port appears, try another cable, or install the driver for the board's USB-serial chip (often a CH340).

## First use

1. **Calibrate the touch panel:** tap each marked corner. This is asked once and saved.
2. **Pick a language:** English (the default), Português or Español.
3. **Connect your phone:** scan the QR code to join the device's own network. The setup page should open by itself; if not, visit `192.168.4.1`.
4. **Finish on the phone:** choose your Wi-Fi network, stocks, city and preferences.

Afterwards, the settings page is available on your home network at the address shown under *Settings → Connection*. It has no password, so anyone on that network can change the stocks, city and preferences (not the Wi-Fi credentials).

*Settings → Advanced → Erase all and start over* erases the settings and the touch calibration.

## Development

Screens can be rendered on your computer, without a board. This needs a C and C++ compiler, and the libraries downloaded by an earlier `pio run`.

```sh
tools/sim/run.sh /tmp/sim                         # every screen, as PPM
python3 tools/sim/ppm2png.py /tmp/sim /tmp/png    # convert to PNG
```

The logo is generated from the owl pixels in `src/ui/owl.cpp` by `tools/gen_logo.js`.

Tests run the UI code headless on your computer: number formats, stock selection, navigation, and that every screen builds within the device's memory.

```sh
pio test -e native
```

CI runs on pull requests and on pushes to `master`. The tests run first; if they pass, it builds the firmware and renders the screens. Both the binaries and the screens are attached to the run.

| Path | Contents |
|---|---|
| `src/ui/` | Screens, themes and building blocks. No hardware code, so it also runs in the renderer. |
| `src/hw/display.h` | Pin map, panel and touch settings. |
| `src/net/` | Wi-Fi, captive portal and the phone setup page. |
| `src/data.cpp` | The market, news and weather data last received. |
| `src/feed.cpp` | Parsers for the data sources, covered by the host tests. |
| `src/fonts/` | Generated by `tools/gen_fonts.py`. |

## Not done yet

- The list of stocks to choose from is fixed.
- The time zone is fixed to Brasília.

## License

MIT, see [LICENSE](LICENSE). Fonts, icons and libraries keep their own licenses: see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
