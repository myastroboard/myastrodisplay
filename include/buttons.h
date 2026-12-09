// MyAstroDisplay - the board's three buttons.
//
// Roles (docs/adr/0002-pwr-button.md): PWR short = sleep, PWR 3 s = power off;
// BOOT (MINUS) 10 s = factory reset; PLUS has no role yet.
#pragma once

#include <cstdint>

#include "button.h"

namespace mad {

enum class Button { Minus, Plus, Power };

struct ButtonEvent {
    Button button;
    ButtonAction action;
};

// Configures the pins. A button held at boot (the PWR press that woke the board) is ignored
// until released.
void buttons_init(uint32_t now_ms);

// Call every loop; returns true and fills event when a button did something.
bool buttons_poll(uint32_t now_ms, ButtonEvent& event);

// Raw level of PWR, true while pressed.
bool button_power_pressed();

const char* button_name(Button button);

}  // namespace mad
