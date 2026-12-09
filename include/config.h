// MyAstroDisplay - build-time constants.
#pragma once

// Firmware version, published in ota.json and sent as X-MyAstroDisplay-Firmware.
#define MAD_FIRMWARE_VERSION "0.0.1"

// The MyAstroBoard API version this firmware speaks (/api/myastrodisplay/v1/).
// An OTA update is installed only when the server lists it in /info "api_versions".
#define MAD_API_VERSION 1

// The board, sent in pair/start and shown in My screens.
#define MAD_HARDWARE "waveshare-esp32-s3-touch-lcd-1.54"
