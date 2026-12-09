// MyAstroDisplay - the setup screen, shown until the screen is paired.
//
// Its texts are built in, in English: before pairing the screen has no server to get translated
// labels from (CLAUDE.md, section 3 relaxation).
#pragma once

#include <lvgl.h>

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

}  // namespace mad
