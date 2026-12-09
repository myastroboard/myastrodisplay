// MyAstroDisplay - the firmware's only logging entry point (CLAUDE.md, relaxation of section 4).
//
// Wraps ESP_LOG*, so the level is set at build time (CORE_DEBUG_LEVEL) and the output carries the
// tag and a timestamp. Never Serial.print for diagnostics. Never log the device token, the pairing
// secret, the Wi-Fi password or a Cloudflare service token.
#pragma once

#include <esp_log.h>

#define MAD_LOGE(tag, fmt, ...) ESP_LOGE(tag, fmt, ##__VA_ARGS__)
#define MAD_LOGW(tag, fmt, ...) ESP_LOGW(tag, fmt, ##__VA_ARGS__)
#define MAD_LOGI(tag, fmt, ...) ESP_LOGI(tag, fmt, ##__VA_ARGS__)
#define MAD_LOGD(tag, fmt, ...) ESP_LOGD(tag, fmt, ##__VA_ARGS__)
