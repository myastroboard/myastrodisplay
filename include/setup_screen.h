// MyAstroDisplay - the setup screen, shown until the screen is paired.
//
// The Wi-Fi and server steps are in built-in English: no server is known yet to get translated
// labels from. The pairing step shows the server's labels, which the caller picks (ADR 0004).
#pragma once

#include <lvgl.h>

#include <string>

namespace mad {

enum class SetupStage {
    NeedWifi,  // No working Wi-Fi: go to the installer page.
    ConnectingWifi,
    NeedServer,  // Wi-Fi up, no server address yet.
    ServerSet,   // Address checked; pairing comes next.
};

// Builds the screen without showing it. Call once, after display_init().
lv_obj_t* setup_screen_create();

// Shows the screen at the given stage.
void setup_screen_show(SetupStage stage);

// Shows the captive portal: its network and password, a QR code to join it, and a status line
// (null: how to proceed).
void setup_screen_show_portal(const char* title, const std::string& ssid,
                              const std::string& password, const char* status);

// Shows the pairing code ("123 456"; empty while one is being asked for), with its title and
// hint. problem, when not null, is shown under the code.
void setup_screen_show_pairing(const char* title, const std::string& code, const char* hint,
                               const char* problem);

// Shown for the moment before restarting into a new version.
void setup_screen_show_update(const char* title, const std::string& version, const char* detail);

}  // namespace mad
