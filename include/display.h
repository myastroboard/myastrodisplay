// MyAstroDisplay - the ST7789 panel behind an LVGL display.
#pragma once

#include <cstdint>

namespace mad {

// Brings up the SPI bus, the panel and the backlight, and registers the LVGL display.
// lv_init() must have run. Returns false when the panel could not be initialized.
bool display_init();

// Backlight level, 0 (off) to 100.
void display_set_brightness(uint8_t percent);

// Backlight off and panel in sleep mode, before the chip sleeps. A reboot wakes it up.
void display_sleep();

}  // namespace mad
