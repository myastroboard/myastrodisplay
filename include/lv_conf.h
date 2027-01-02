// MyAstroDisplay - LVGL 9 configuration. Only the settings that differ from LVGL's defaults
// (lv_conf_internal.h fills in the rest).
#ifndef LV_CONF_H
#define LV_CONF_H  // LVGL checks this macro to confirm the file was included.

#define LV_COLOR_FORMAT_DEFAULT LV_COLOR_FORMAT_RGB565

// LVGL's own allocator, on one pool. On the board the pool sits in PSRAM: with the standard
// malloc, every block under 4 KB (most widgets, styles, label texts) went to internal RAM, and the
// screens left too small a block there for a TLS handshake (HTTPS server, update check).
#define LV_USE_STDLIB_MALLOC LV_STDLIB_BUILTIN
#ifdef ESP_PLATFORM
#define LV_MEM_SIZE (1024U * 1024U)
#define LV_MEM_POOL_INCLUDE <esp_heap_caps.h>
#define LV_MEM_POOL_ALLOC(size) heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)
#else
// The README screenshots: their PNG encoder takes its memory from the same pool.
#define LV_MEM_SIZE (4U * 1024U * 1024U)
#endif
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
