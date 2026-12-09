// MyAstroDisplay - button press tracking.
#include "button.h"

namespace mad {

ButtonTracker::ButtonTracker(uint32_t long_press_ms, uint32_t debounce_ms)
    : long_press_ms_(long_press_ms), debounce_ms_(debounce_ms) {}

void ButtonTracker::begin(bool pressed, uint32_t now_ms) {
    raw_ = pressed;
    raw_since_ms_ = now_ms;
    stable_ = pressed;
    pressed_at_ms_ = now_ms;
    long_fired_ = false;
    ignore_until_release_ = pressed;
}

ButtonAction ButtonTracker::update(bool pressed, uint32_t now_ms) {
    if (pressed != raw_) {
        raw_ = pressed;
        raw_since_ms_ = now_ms;
    }

    // Unsigned differences stay correct across the millis() wrap-around.
    if (raw_ != stable_ && now_ms - raw_since_ms_ >= debounce_ms_) {
        stable_ = raw_;
        if (stable_) {
            pressed_at_ms_ = raw_since_ms_;
            long_fired_ = false;
            return ButtonAction::None;
        }
        const bool silent = ignore_until_release_ || long_fired_;
        ignore_until_release_ = false;
        return silent ? ButtonAction::None : ButtonAction::ShortPress;
    }

    if (stable_ && !ignore_until_release_ && !long_fired_ &&
        now_ms - pressed_at_ms_ >= long_press_ms_) {
        long_fired_ = true;
        return ButtonAction::LongPress;
    }
    return ButtonAction::None;
}

}  // namespace mad
