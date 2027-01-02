// Tests for src/model/event_status.cpp: an event's phase against the clock.
#include <unity.h>

#include <vector>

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

/** Every kind the server documents gets its own drawing; unknown kinds the generic one. */
void test_animation_family() {
    using mad::animation_family;
    using mad::AnimationFamily;
    const auto is = [](AnimationFamily expected, const char* kind) {
        TEST_ASSERT_EQUAL_INT_MESSAGE(static_cast<int>(expected),
                                      static_cast<int>(animation_family(kind)), kind);
    };
    is(AnimationFamily::Satellite, "iss_pass");
    is(AnimationFamily::Satellite, "css_pass");
    is(AnimationFamily::Transit, "iss_solar_transit");
    is(AnimationFamily::Transit, "css_lunar_transit");
    is(AnimationFamily::SolarEclipse, "solar_eclipse");
    is(AnimationFamily::LunarEclipse, "lunar_eclipse");
    is(AnimationFamily::Moon, "moon_phase");
    is(AnimationFamily::Moon, "moon_conjunction");
    is(AnimationFamily::Occultation, "lunar_occultation");
    is(AnimationFamily::Conjunction, "planetary_conjunction");
    is(AnimationFamily::Planet, "planetary_opposition");
    is(AnimationFamily::Planet, "planetary_elongation");
    is(AnimationFamily::Planet, "planetary_retrograde");
    is(AnimationFamily::Planet, "planetary_event");
    is(AnimationFamily::Aurora, "aurora");
    is(AnimationFamily::Meteors, "meteor_shower");
    is(AnimationFamily::Comet, "comet_appearance");
    is(AnimationFamily::Sky, "milky_way_core_visibility");
    is(AnimationFamily::Sky, "zodiacal_light_window");
    is(AnimationFamily::Season, "equinox");
    is(AnimationFamily::Season, "solstice");
    // The firmware's own alerts (sky_alert.h).
    is(AnimationFamily::Clearing, "sky_clearing");
    is(AnimationFamily::Clouds, "sky_clouds");
    is(AnimationFamily::Sky, "sky_dark");
    is(AnimationFamily::Generic, "special_phenomenon");
    is(AnimationFamily::Generic, "custom_event");
    is(AnimationFamily::Generic, "something_new");
    is(AnimationFamily::Generic, "");
}

/** Critical and high play at the reminder and the start, medium at the start, low never. */
void test_alert_wanted() {
    using mad::Importance;
    TEST_ASSERT_TRUE(mad::alert_wanted(Importance::Critical, EventPhase::Reminder));
    TEST_ASSERT_TRUE(mad::alert_wanted(Importance::High, EventPhase::Happening));
    TEST_ASSERT_FALSE(mad::alert_wanted(Importance::Medium, EventPhase::Reminder));
    TEST_ASSERT_TRUE(mad::alert_wanted(Importance::Medium, EventPhase::Happening));
    TEST_ASSERT_FALSE(mad::alert_wanted(Importance::Low, EventPhase::Happening));
    TEST_ASSERT_FALSE(mad::alert_wanted(Importance::Critical, EventPhase::Later));
    TEST_ASSERT_FALSE(mad::alert_wanted(Importance::Critical, EventPhase::Past));
}

// Polls, and marks what came out as shown, as the firmware does.
std::optional<mad::EventAlert> show(mad::AlertTracker& tracker, const std::vector<Event>& events,
                                    std::optional<int64_t> now) {
    const auto alert = tracker.poll(events, now);
    if (alert) {
        tracker.played(events[alert->index], alert->phase);
    }
    return alert;
}

/** Each moment shows once, the most important first when two are due together. */
void test_alert_tracker() {
    Event iss = event(10);
    iss.kind = "iss_pass";
    iss.importance = mad::Importance::High;
    Event eclipse = event(15);
    eclipse.kind = "lunar_eclipse";
    eclipse.importance = mad::Importance::Critical;
    eclipse.at = kStart + 60;
    const std::vector<Event> events = {iss, eclipse};

    mad::AlertTracker tracker;
    TEST_ASSERT_FALSE(show(tracker, events, kStart - 1200).has_value());  // Both later.
    auto alert = show(tracker, events, kStart - 300);                     // Both in their reminder.
    TEST_ASSERT_TRUE(alert.has_value());
    TEST_ASSERT_EQUAL_UINT(1, alert->index);  // The critical eclipse first.
    TEST_ASSERT_EQUAL_INT(as_int(EventPhase::Reminder), as_int(alert->phase));
    alert = show(tracker, events, kStart - 290);
    TEST_ASSERT_EQUAL_UINT(0, alert.value().index);                      // Then the ISS.
    TEST_ASSERT_FALSE(show(tracker, events, kStart - 200).has_value());  // Nothing twice.

    alert = show(tracker, events, kStart + 10);  // The ISS starts.
    TEST_ASSERT_EQUAL_UINT(0, alert.value().index);
    TEST_ASSERT_EQUAL_INT(as_int(EventPhase::Happening), as_int(alert->phase));
    TEST_ASSERT_FALSE(show(tracker, events, std::nullopt).has_value());  // No clock, no alert.
}

/** A moment not shown yet stays due: it is not lost while another one is on screen. */
void test_alert_waits() {
    Event iss = event(10);
    iss.importance = mad::Importance::High;
    mad::AlertTracker tracker;
    TEST_ASSERT_TRUE(tracker.poll({iss}, kStart - 300).has_value());
    TEST_ASSERT_TRUE(tracker.poll({iss}, kStart - 200).has_value());  // Still due.
    tracker.played(iss, EventPhase::Reminder);
    TEST_ASSERT_FALSE(tracker.poll({iss}, kStart - 100).has_value());
}

/** A low-importance event never shows; a medium one only when it starts. */
void test_alert_tracker_importance() {
    Event low = event(10);
    low.importance = mad::Importance::Low;
    Event medium = event(10);
    medium.kind = "aurora";
    medium.importance = mad::Importance::Medium;
    mad::AlertTracker tracker;
    TEST_ASSERT_FALSE(show(tracker, {low, medium}, kStart - 60).has_value());
    TEST_ASSERT_EQUAL_UINT(1, show(tracker, {low, medium}, kStart).value().index);
    TEST_ASSERT_FALSE(show(tracker, {low, medium}, kStart + 60).has_value());
}

/** An event keeps its key across summaries; another kind or time gives another key. */
void test_event_key() {
    Event a = event(10);
    a.kind = "iss_pass";
    Event b = a;
    b.title = "Another title";
    TEST_ASSERT_EQUAL_STRING(mad::event_key(a).c_str(), mad::event_key(b).c_str());
    b.at = kStart + 60;
    TEST_ASSERT_TRUE(mad::event_key(a) != mad::event_key(b));
    b = a;
    b.kind = "css_pass";
    TEST_ASSERT_TRUE(mad::event_key(a) != mad::event_key(b));
}

/** What takes over the screen: same event, a start over a reminder, or as important at least. */
void test_takes_over() {
    Event iss = event(10);
    iss.kind = "iss_pass";
    iss.importance = mad::Importance::High;
    Event eclipse = event(15);
    eclipse.kind = "lunar_eclipse";
    eclipse.importance = mad::Importance::Critical;
    eclipse.at = kStart + 180;
    const mad::ShownAlert eclipse_reminder = {mad::event_key(eclipse), mad::Importance::Critical,
                                              EventPhase::Reminder, false};

    // A less important reminder waits behind the critical reminder...
    TEST_ASSERT_FALSE(mad::takes_over(eclipse_reminder, iss, EventPhase::Reminder));
    // ...but its start takes over: it is happening now.
    TEST_ASSERT_TRUE(mad::takes_over(eclipse_reminder, iss, EventPhase::Happening));
    // The eclipse starting replaces its own reminder.
    TEST_ASSERT_TRUE(mad::takes_over(eclipse_reminder, eclipse, EventPhase::Happening));
    // A critical start takes over a high one under way; a medium start does not.
    const mad::ShownAlert iss_running = {mad::event_key(iss), mad::Importance::High,
                                         EventPhase::Happening, false};
    TEST_ASSERT_TRUE(mad::takes_over(iss_running, eclipse, EventPhase::Happening));
    Event aurora = event(10);
    aurora.kind = "aurora";
    aurora.importance = mad::Importance::Medium;
    TEST_ASSERT_FALSE(mad::takes_over(iss_running, aurora, EventPhase::Happening));
    // An equal one waits too: a tap brings it.
    Event css = event(10);
    css.kind = "css_pass";
    css.importance = mad::Importance::High;
    TEST_ASSERT_FALSE(mad::takes_over(iss_running, css, EventPhase::Happening));
    // A replay opened by hand gives way to anything due.
    mad::ShownAlert replay = iss_running;
    replay.replay = true;
    TEST_ASSERT_TRUE(mad::takes_over(replay, aurora, EventPhase::Happening));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_unknown);
    RUN_TEST(test_reminder);
    RUN_TEST(test_no_reminder);
    RUN_TEST(test_happening_then_past);
    RUN_TEST(test_animation_family);
    RUN_TEST(test_alert_wanted);
    RUN_TEST(test_alert_tracker);
    RUN_TEST(test_alert_waits);
    RUN_TEST(test_alert_tracker_importance);
    RUN_TEST(test_event_key);
    RUN_TEST(test_takes_over);
    return UNITY_END();
}
