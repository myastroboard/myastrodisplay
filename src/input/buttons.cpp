// MyAstroDisplay - button pins and their trackers. All three are active low (board.h).
#include "buttons.h"

#include <Arduino.h>

#include "board.h"

namespace mad {
namespace {

constexpr uint32_t kPowerLongMs = 3000;
constexpr uint32_t kFactoryResetMs = 10000;
constexpr uint32_t kPlusLongMs = 3000;

struct Entry {
    Button button;
    uint8_t pin;
    ButtonTracker tracker;
};

Entry g_buttons[] = {
    {Button::Minus, MAD_BTN_PIN_MINUS, ButtonTracker(kFactoryResetMs)},
    {Button::Plus, MAD_BTN_PIN_PLUS, ButtonTracker(kPlusLongMs)},
    {Button::Power, MAD_BTN_PIN_PWR, ButtonTracker(kPowerLongMs)},
};

bool is_pressed(uint8_t pin) {
    return digitalRead(pin) == LOW;
}

}  // namespace

void buttons_init(uint32_t now_ms) {
    for (Entry& entry : g_buttons) {
        pinMode(entry.pin, INPUT_PULLUP);
    }
    delay(5);  // Let the pull-ups settle before the first read.
    for (Entry& entry : g_buttons) {
        entry.tracker.begin(is_pressed(entry.pin), now_ms);
    }
}

bool buttons_poll(uint32_t now_ms, ButtonEvent& event) {
    for (Entry& entry : g_buttons) {
        const ButtonAction action = entry.tracker.update(is_pressed(entry.pin), now_ms);
        if (action != ButtonAction::None) {
            event = {entry.button, action};
            return true;
        }
    }
    return false;
}

bool button_power_pressed() {
    return is_pressed(MAD_BTN_PIN_PWR);
}

const char* button_name(Button button) {
    switch (button) {
        case Button::Minus:
            return "BOOT";
        case Button::Plus:
            return "PLUS";
        case Button::Power:
            return "PWR";
    }
    return "?";
}

}  // namespace mad
