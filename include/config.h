// MyAstroDisplay - build-time constants.
#pragma once

// Firmware version, published in ota.json and sent as X-MyAstroDisplay-Firmware. A release build
// sets it from the tag (vX.Y.Z, .github/workflows/release.yml); any other build is a development
// one.
#ifndef MAD_FIRMWARE_VERSION
#define MAD_FIRMWARE_VERSION "0.0.0-dev"
#endif

// The MyAstroBoard API version this firmware speaks (/api/myastrodisplay/v1/).
// An OTA update is installed only when the server lists it in /info "api_versions".
#define MAD_API_VERSION 1

// Over-the-air updates (ADR 0007): ota.json, published with each release on this repository's
// GitHub Pages, and where the image it names must be.
#define MAD_OTA_BASE_URL "https://myastroboard.github.io/myastrodisplay/firmware/"
#define MAD_OTA_MANIFEST_URL MAD_OTA_BASE_URL "ota.json"

// The board, sent in pair/start and shown in My screens.
#define MAD_HARDWARE "waveshare-esp32-s3-touch-lcd-1.54"
