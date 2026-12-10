// MyAstroDisplay - LVGL 9 configuration. Only the settings that differ from LVGL's defaults
// (lv_conf_internal.h fills in the rest).
#ifndef LV_CONF_H
#define LV_CONF_H  // LVGL checks this macro to confirm the file was included.

#define LV_COLOR_FORMAT_DEFAULT LV_COLOR_FORMAT_RGB565

// Standard library malloc: large blocks go to PSRAM, no fixed LVGL pool to size.
#define LV_USE_STDLIB_MALLOC LV_STDLIB_CLIB
#define LV_USE_STDLIB_STRING LV_STDLIB_CLIB
#define LV_USE_STDLIB_SPRINTF LV_STDLIB_CLIB

// One thread drives LVGL (the Arduino loop).
#define LV_USE_OS LV_OS_NONE

// Built-in fonts are ASCII only; the firmware uses its own Latin-1 fonts (include/fonts.h).
#define LV_FONT_MONTSERRAT_14 0
#define LV_FONT_CUSTOM_DECLARE LV_FONT_DECLARE(mad_font_14)
#define LV_FONT_DEFAULT &mad_font_14

#define LV_USE_LOG 0

// The captive portal's "join this Wi-Fi" code.
#define LV_USE_QRCODE 1

#endif  // LV_CONF_H
