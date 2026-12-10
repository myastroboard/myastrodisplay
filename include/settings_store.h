// MyAstroDisplay - what the screen keeps across reboots, in NVS.
//
// Secrets (Wi-Fi password, device token, Cloudflare service token) are stored here and nowhere
// else, and never logged. A factory reset erases everything.
#pragma once

#include <string>

#include "labels.h"
#include "ota_plan.h"

namespace mad {

struct StoredSettings {
    std::string wifi_ssid;
    std::string wifi_password;
    std::string server_url;  // Normalized base (server_url.h), empty until set.
    std::string token;       // Device token from pairing, empty until paired.
    std::string cf_client_id;
    std::string cf_client_secret;
    int rotation = 0;  // Last display.rotation received, applied at boot.
    std::string
        language;   // BCP 47 tag from the installer page (MAD1 LANG), empty: server's choice.
    Labels labels;  // Last translated labels received (ADR 0004), empty until then.
};

// Opens the store. Call once, before the other functions.
void settings_begin();

StoredSettings settings_load();

void settings_save_wifi(const std::string& ssid, const std::string& password);
// A different address than the stored one also clears the token: it belongs to the old server.
void settings_save_server(const std::string& base_url);
void settings_save_token(const std::string& token);
void settings_save_rotation(int degrees);
void settings_save_language(const std::string& tag);
// Written only when they changed, to spare the flash.
void settings_save_labels(const Labels& labels);
// Over-the-air update bookkeeping (ota_plan.h).
OtaMemory settings_load_ota();
void settings_save_ota(const OtaMemory& memory);
// Clears the token only (revoked: back to pairing).
void settings_clear_token();
// Erases everything (factory reset).
void settings_erase_all();

}  // namespace mad
