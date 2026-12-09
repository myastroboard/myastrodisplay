// Tests for src/model/button.cpp: debounce, short and long presses.
#include <unity.h>

#include <cstdint>

#include "button.h"

using mad::ButtonAction;
using mad::ButtonTracker;

namespace {

constexpr uint32_t kLongMs = 3000;
constexpr uint32_t kDebounceMs = 30;

int as_int(ButtonAction action) {
    return static_cast<int>(action);
}

// Holds a level from `from` to `to` (exclusive), 5 ms steps; returns the first action seen.
ButtonAction hold(ButtonTracker& tracker, bool pressed, uint32_t from, uint32_t to) {
    ButtonAction first = ButtonAction::None;
    for (uint32_t t = from; t < to; t += 5) {
        const ButtonAction action = tracker.update(pressed, t);
        if (action != ButtonAction::None && first == ButtonAction::None) {
            first = action;
        }
    }
    return first;
}

}  // namespace

void setUp() {}
void tearDown() {}

/** A tap shorter than the long-press time fires ShortPress once, on release. */
void test_short_press_fires_on_release() {
    ButtonTracker tracker(kLongMs, kDebounceMs);
    tracker.begin(false, 0);
    TEST_ASSERT_EQUAL_INT(as_int(ButtonAction::None), as_int(hold(tracker, true, 0, 200)));
    TEST_ASSERT_EQUAL_INT(as_int(ButtonAction::ShortPress), as_int(hold(tracker, false, 200, 300)));
    TEST_ASSERT_EQUAL_INT(as_int(ButtonAction::None), as_int(hold(tracker, false, 300, 1000)));
}

/** Holding fires LongPress once when the time is reached, and nothing on release. */
void test_long_press_fires_once_while_held() {
    ButtonTracker tracker(kLongMs, kDebounceMs);
    tracker.begin(false, 0);
    TEST_ASSERT_EQUAL_INT(as_int(ButtonAction::None), as_int(hold(tracker, true, 0, 2990)));
    TEST_ASSERT_EQUAL_INT(as_int(ButtonAction::LongPress), as_int(hold(tracker, true, 2990, 3100)));
    TEST_ASSERT_EQUAL_INT(as_int(ButtonAction::None), as_int(hold(tracker, true, 3100, 6000)));
    TEST_ASSERT_EQUAL_INT(as_int(ButtonAction::None), as_int(hold(tracker, false, 6000, 6200)));
}

/** Contact bounce shorter than the debounce time is not a press. */
void test_bounce_is_ignored() {
    ButtonTracker tracker(kLongMs, kDebounceMs);
    tracker.begin(false, 0);
    for (uint32_t t = 0; t < 200; t += 10) {
        TEST_ASSERT_EQUAL_INT(as_int(ButtonAction::None),
                              as_int(tracker.update((t / 10) % 2 == 0, t)));
    }
    TEST_ASSERT_EQUAL_INT(as_int(ButtonAction::None), as_int(hold(tracker, false, 200, 500)));
}

/** The press that woke the board up is ignored until released; the next one counts. */
void test_press_held_at_start_is_ignored() {
    ButtonTracker tracker(kLongMs, kDebounceMs);
    tracker.begin(true, 0);
    TEST_ASSERT_EQUAL_INT(as_int(ButtonAction::None), as_int(hold(tracker, true, 0, 5000)));
    TEST_ASSERT_EQUAL_INT(as_int(ButtonAction::None), as_int(hold(tracker, false, 5000, 5200)));
    TEST_ASSERT_EQUAL_INT(as_int(ButtonAction::None), as_int(hold(tracker, true, 5200, 5300)));
    TEST_ASSERT_EQUAL_INT(as_int(ButtonAction::ShortPress),
                          as_int(hold(tracker, false, 5300, 5400)));
}

/** Timing stays right when millis() wraps around during a press. */
void test_millis_wrap_around() {
    ButtonTracker tracker(kLongMs, kDebounceMs);
    const uint32_t start = UINT32_MAX - 1000;
    tracker.begin(false, start);
    ButtonAction seen = ButtonAction::None;
    for (uint32_t step = 0; step < 4000 / 5; ++step) {
        const ButtonAction action = tracker.update(true, start + step * 5);
        if (action != ButtonAction::None) {
            seen = action;
            TEST_ASSERT_UINT32_WITHIN(20, kLongMs, step * 5);
            break;
        }
    }
    TEST_ASSERT_EQUAL_INT(as_int(ButtonAction::LongPress), as_int(seen));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_short_press_fires_on_release);
    RUN_TEST(test_long_press_fires_once_while_held);
    RUN_TEST(test_bounce_is_ignored);
    RUN_TEST(test_press_held_at_start_is_ignored);
    RUN_TEST(test_millis_wrap_around);
    return UNITY_END();
}
