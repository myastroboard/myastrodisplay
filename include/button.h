// MyAstroDisplay - one push button: debounce, short press, long press.
//
// Hardware-free so it runs in host tests. The enclosure presses PWR through a mechanical cam, so
// both a tap and a long hold must be recognized from the same contact.
#pragma once

#include <cstdint>

namespace mad {

enum class ButtonAction { None, ShortPress, LongPress };

class ButtonTracker {
  public:
    // long_press_ms: hold time that fires LongPress (once, while still held).
    explicit ButtonTracker(uint32_t long_press_ms, uint32_t debounce_ms = 30);

    // Starts tracking. A button already held now (the press that woke the board up) is ignored
    // until it is released.
    void begin(bool pressed, uint32_t now_ms);

    // Feeds the raw level (true = pressed); returns what just happened, at most one action.
    // ShortPress fires on release, LongPress as soon as the hold time is reached.
    ButtonAction update(bool pressed, uint32_t now_ms);

  private:
    uint32_t long_press_ms_;
    uint32_t debounce_ms_;
    bool raw_ = false;
    uint32_t raw_since_ms_ = 0;
    bool stable_ = false;
    uint32_t pressed_at_ms_ = 0;
    bool long_fired_ = false;
    bool ignore_until_release_ = false;
};

}  // namespace mad
