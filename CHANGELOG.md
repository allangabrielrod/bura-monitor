# Changelog

Notable changes to Bura Monitor. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

### Added

- Firmware for the ESP32-2432S028R: dashboard, stocks with charts, news with QR links, weather and settings.
- Setup from a phone through a captive portal, and a settings page on the home network.
- On-screen touch calibration at first boot.
- Nine themes, three currencies, landscape and portrait.
- English (default), Portuguese and Spanish.
- Host renderer and UI tests.
- CI that runs the tests, then builds the firmware and renders the screens.
- MIT license and third-party notices.
- README with an animated logo and install instructions, plus `SPEC.md` and `CLAUDE.md`.
- Animated owl in the top bar.
- Live quotes, charts and exchange rates from Yahoo Finance, weather from Open-Meteo and news from RSS feeds, replacing the sample data.
- News categories, chosen on the phone page.
- The dashboard headline cycles through the news and opens the story shown.
- Long headlines scroll on the dashboard and news screen, and long summaries are trimmed so the QR code stays whole.
- The boot screen loads quotes, weather and news before opening the dashboard.
- The loading icon on the boot and connecting screens turns.
- Any city in the world can be picked on the phone, from a search that shows state and country. The clock follows its time zone.
- First-time setup joins your Wi-Fi after the first step, so a wrong password shows up right away.
- Follow any stock, index, fund, currency or crypto: the phone page searches Yahoo Finance through the device. Prices are converted to your currency.
- The device restarts when setup ends, so that downloads do not fail for lack of memory and leave it on the boot screen.
