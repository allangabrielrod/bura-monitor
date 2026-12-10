// ESP32-2432S028R wiring: ST7789 panel on HSPI, XPT2046 touch on its own pins.
#pragma once
#define LGFX_USE_V1
#include <LovyanGFX.hpp>

class CydDisplay : public lgfx::LGFX_Device {
    lgfx::Panel_ST7789 panel;
    lgfx::Bus_SPI bus;
    lgfx::Light_PWM light;
    lgfx::Touch_XPT2046 touch;

  public:
    CydDisplay() {
        auto b = bus.config();
        b.spi_host = SPI2_HOST;
        b.freq_write = 40000000;
        b.freq_read = 16000000;
        b.pin_sclk = 14;
        b.pin_mosi = 13;
        b.pin_miso = 12;
        b.pin_dc = 2;
        b.spi_3wire = false; // the panel answers on MISO
        bus.config(b);
        panel.setBus(&bus);

        auto p = panel.config();
        p.pin_cs = 15;
        p.pin_rst = -1;
        p.pin_busy = -1;
        p.panel_width = 240;
        p.panel_height = 320;
        p.invert = false;    // true if colours come out as a negative
        p.rgb_order = false; // true if red and blue are swapped
        p.bus_shared = false;
        panel.config(p);

        auto l = light.config();
        l.pin_bl = 21;
        l.freq = 12000;
        l.pwm_channel = 7;
        light.config(l);
        panel.setLight(&light);

        // Starting values only: the on-screen calibration in main.cpp replaces them.
        auto t = touch.config();
        t.x_min = 300;
        t.x_max = 3900;
        t.y_min = 200;
        t.y_max = 3700;
        t.offset_rotation = 2;
        t.spi_host = SPI3_HOST;
        t.freq = 1000000;
        t.pin_sclk = 25;
        t.pin_mosi = 32;
        t.pin_miso = 39;
        t.pin_cs = 33;
        t.pin_int = 36;
        t.bus_shared = false;
        touch.config(t);
        panel.setTouch(&touch);

        setPanel(&panel);
    }
};
