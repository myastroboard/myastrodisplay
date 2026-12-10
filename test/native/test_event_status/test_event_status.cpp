// Tests for src/model/event_status.cpp: an event's phase against the clock.
#include <unity.h>

#include "event_status.h"

using mad::Event;
using mad::EventPhase;

namespace {

constexpr int64_t kStart = 1796852520;  // Any instant.

Event event(std::optional<int> alert_min) {
    Event e;
    e.at = kStart;
    e.alert_min = alert_min;
    return e;
}

int phase(const Event& e, int64_t now) {
    return static_cast<int>(mad::event_status(e, now).phase);
}

int as_int(EventPhase value) {
    return static_cast<int>(value);
}

}  // namespace

void setUp() {}
void tearDown() {}

/** Without a clock or a readable time, the phase is unknown: no countdown is invented. */
void test_unknown() {
    TEST_ASSERT_EQUAL_INT(as_int(EventPhase::Unknown),
                          static_cast<int>(mad::event_status(event(10), std::nullopt).phase));
    Event no_time = event(10);
    no_time.at.reset();
    TEST_ASSERT_EQUAL_INT(as_int(EventPhase::Unknown), phase(no_time, kStart));
}

/** The reminder runs alert_min minutes before the start, counting whole minutes up. */
void test_reminder() {
    const Event iss = event(10);
    TEST_ASSERT_EQUAL_INT(as_int(EventPhase::Later), phase(iss, kStart - 601));
    TEST_ASSERT_EQUAL_INT(as_int(EventPhase::Reminder), phase(iss, kStart - 600));
    TEST_ASSERT_EQUAL_INT(10, mad::event_status(iss, kStart - 600).minutes_left);
    TEST_ASSERT_EQUAL_INT(7, mad::event_status(iss, kStart - 361).minutes_left);
    TEST_ASSERT_EQUAL_INT(1, mad::event_status(iss, kStart - 1).minutes_left);
}

/** Without alert_min there is no reminder. */
void test_no_reminder() {
    TEST_ASSERT_EQUAL_INT(as_int(EventPhase::Later), phase(event(std::nullopt), kStart - 60));
    TEST_ASSERT_EQUAL_INT(as_int(EventPhase::Later), phase(event(0), kStart - 60));
}

/** From its start an event is happening for 15 minutes, then past. */
void test_happening_then_past() {
    const Event e = event(10);
    TEST_ASSERT_EQUAL_INT(as_int(EventPhase::Happening), phase(e, kStart));
    TEST_ASSERT_EQUAL_INT(as_int(EventPhase::Happening), phase(e, kStart + 899));
    TEST_ASSERT_EQUAL_INT(as_int(EventPhase::Past), phase(e, kStart + 900));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_unknown);
    RUN_TEST(test_reminder);
    RUN_TEST(test_no_reminder);
    RUN_TEST(test_happening_then_past);
    return UNITY_END();
}
