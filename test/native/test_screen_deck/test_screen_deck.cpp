// Tests for src/model/screen_deck.cpp: which screens exist and which one is shown.
#include <unity.h>

#include <vector>

#include "screen_deck.h"

using mad::DeckChange;
using mad::PlanState;
using mad::ScreenDeck;
using mad::ScreenId;
using mad::Summary;

namespace {

int as_int(ScreenId value) {
    return static_cast<int>(value);
}

Summary with(bool hourly, bool events, std::optional<PlanState> plan, std::size_t locations = 0) {
    Summary summary;
    if (hourly) {
        summary.hourly.push_back({"18:00", 40, false});
    }
    if (events) {
        summary.events.push_back(mad::Event{});
    }
    if (plan) {
        mad::Plan p;
        p.state = *plan;
        summary.plan = p;
    }
    summary.rotation.resize(locations);
    return summary;
}

}  // namespace

void setUp() {}
void tearDown() {}

/** A screen with nothing to show does not exist: Tonight needs events, Plan needs a plan. */
void test_available_screens() {
    auto screens = mad::available_screens(with(true, false, std::nullopt));
    TEST_ASSERT_EQUAL_UINT(2, screens.size());
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Hourly), as_int(screens[1]));

    screens = mad::available_screens(with(true, true, PlanState::Upcoming));
    TEST_ASSERT_EQUAL_UINT(4, screens.size());
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Tonight), as_int(screens[2]));
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Plan), as_int(screens[3]));

    screens = mad::available_screens(Summary());
    TEST_ASSERT_EQUAL_UINT(1, screens.size());
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Now), as_int(screens[0]));
}

/** Sun and Moon exists only with the server's sky track, between Hour by hour and Tonight. */
void test_sky_screen_needs_a_track() {
    Summary summary = with(true, true, std::nullopt);
    TEST_ASSERT_EQUAL_UINT(3, mad::available_screens(summary).size());

    summary.sky_track = mad::SkyTrack{};
    const auto screens = mad::available_screens(summary);
    TEST_ASSERT_EQUAL_UINT(4, screens.size());
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Hourly), as_int(screens[1]));
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Sky), as_int(screens[2]));
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Tonight), as_int(screens[3]));
}

/** Each new screen exists only with its data, in the documented order. */
void test_new_screens_need_their_data() {
    Summary summary = with(true, true, PlanState::Upcoming);
    summary.weather.push_back(mad::WeatherHour{});
    summary.nights.push_back(mad::DarkNight{});
    summary.sky_track = mad::SkyTrack{};
    summary.moon_phase_pct = 40;
    summary.targets.push_back(mad::Target{});
    summary.planets.push_back(mad::Planet{});
    summary.upcoming.push_back(mad::UpcomingEvent{});
    // The illumination alone (an older server) is not enough for the Moon screen.
    auto screens = mad::available_screens(summary);
    TEST_ASSERT_EQUAL_UINT(10, screens.size());

    summary.next_new_moon = mad::DayRef{"2026-12-20", "Sun 20"};
    screens = mad::available_screens(summary);
    const ScreenId expected[] = {ScreenId::Now,     ScreenId::Weather, ScreenId::Hourly,
                                 ScreenId::Nights,  ScreenId::Sky,     ScreenId::Moon,
                                 ScreenId::Targets, ScreenId::Planets, ScreenId::Upcoming,
                                 ScreenId::Tonight, ScreenId::Plan};
    TEST_ASSERT_EQUAL_UINT(11, screens.size());
    for (std::size_t i = 0; i < screens.size(); ++i) {
        TEST_ASSERT_EQUAL_INT(as_int(expected[i]), as_int(screens[i]));
    }
}

/** Plan is the default while it runs; an upcoming plan leaves Now as the default. */
void test_default_screen() {
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Now),
                          as_int(mad::default_screen(with(true, true, PlanState::Upcoming))));
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Plan),
                          as_int(mad::default_screen(with(true, true, PlanState::InProgress))));
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Now),
                          as_int(mad::default_screen(with(true, true, std::nullopt))));
}

/** Next and previous wrap around the available screens only. */
void test_navigation_wraps() {
    ScreenDeck deck;
    deck.set_summary(with(true, false, std::nullopt), 0);
    TEST_ASSERT_TRUE(deck.next(1).screen);
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Hourly), as_int(deck.current()));
    deck.next(2);
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Now), as_int(deck.current()));
    deck.previous(3);
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Hourly), as_int(deck.current()));
}

/** After a minute without input, the default screen comes back. */
void test_idle_returns_to_default() {
    ScreenDeck deck;
    deck.set_summary(with(true, true, std::nullopt), 0);
    deck.next(1000);
    deck.next(2000);
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Tonight), as_int(deck.current()));
    TEST_ASSERT_FALSE(deck.tick(61999).screen);
    TEST_ASSERT_TRUE(deck.tick(62000).screen);
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Now), as_int(deck.current()));
}

/** A screen that disappears (the plan ended) gives way to the default one. */
void test_screen_disappears() {
    ScreenDeck deck;
    deck.set_summary(with(true, true, PlanState::Upcoming), 0);
    deck.previous(1);
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Plan), as_int(deck.current()));
    const DeckChange change = deck.set_summary(with(true, true, std::nullopt), 2);
    TEST_ASSERT_TRUE(change.screen);
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Now), as_int(deck.current()));
}

/** A plan that starts takes the screen, unless the user is browsing another one. */
void test_plan_starts() {
    ScreenDeck deck;
    deck.set_summary(with(true, true, PlanState::Upcoming), 0);
    TEST_ASSERT_TRUE(deck.set_summary(with(true, true, PlanState::InProgress), 1000).screen);
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Plan), as_int(deck.current()));

    ScreenDeck browsing;
    browsing.set_summary(with(true, true, PlanState::Upcoming), 0);
    browsing.next(500);  // Hourly.
    TEST_ASSERT_FALSE(browsing.set_summary(with(true, true, PlanState::InProgress), 1000).screen);
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Hourly), as_int(browsing.current()));
    browsing.tick(60500);
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Plan), as_int(browsing.current()));
}

/** In rotation mode the Now screen steps through the locations every 10 s, and only there. */
void test_location_rotation() {
    ScreenDeck deck;
    TEST_ASSERT_TRUE(deck.set_summary(with(true, false, std::nullopt, 3), 0).location);
    TEST_ASSERT_EQUAL_UINT(0, deck.location_index());
    TEST_ASSERT_FALSE(deck.tick(9999).location);
    TEST_ASSERT_TRUE(deck.tick(10000).location);
    TEST_ASSERT_EQUAL_UINT(1, deck.location_index());
    deck.tick(20000);
    deck.tick(30000);
    TEST_ASSERT_EQUAL_UINT(0, deck.location_index());

    deck.next(31000);  // Hourly: the location stays.
    TEST_ASSERT_FALSE(deck.tick(45000).location);

    // One location only is no rotation; a new summary keeps the index while the count holds.
    ScreenDeck single;
    single.set_summary(with(true, false, std::nullopt, 1), 0);
    TEST_ASSERT_FALSE(single.tick(20000).location);
    TEST_ASSERT_EQUAL_UINT(0, single.location_index());
}

/** With the carousel on, the screens follow one another every interval and wrap around. */
void test_carousel_steps() {
    ScreenDeck deck;
    deck.set_carousel(20);
    deck.set_summary(with(true, true, std::nullopt), 0);
    TEST_ASSERT_FALSE(deck.tick(19999).screen);
    TEST_ASSERT_TRUE(deck.tick(20000).screen);
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Hourly), as_int(deck.current()));
    TEST_ASSERT_TRUE(deck.tick(40000).screen);
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Tonight), as_int(deck.current()));
    TEST_ASSERT_TRUE(deck.tick(60000).screen);
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Now), as_int(deck.current()));
}

/** A touch pauses the carousel for a minute; it then goes on from the screen the user chose. */
void test_carousel_paused_by_input() {
    ScreenDeck deck;
    deck.set_carousel(20);
    deck.set_summary(with(true, true, std::nullopt), 0);
    deck.next(5000);  // Hourly, by hand.
    TEST_ASSERT_FALSE(deck.tick(30000).screen);
    TEST_ASSERT_FALSE(deck.tick(64999).screen);
    TEST_ASSERT_TRUE(deck.tick(65000).screen);
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Tonight), as_int(deck.current()));
}

/** Turned off, the carousel leaves the screen alone: only the idle return to default remains. */
void test_carousel_off() {
    ScreenDeck deck;
    deck.set_carousel(20);
    deck.set_carousel(std::nullopt);
    deck.set_summary(with(true, true, std::nullopt), 0);
    TEST_ASSERT_FALSE(deck.tick(100000).screen);
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Now), as_int(deck.current()));
}

/** A single screen has nowhere to go. */
void test_carousel_single_screen() {
    ScreenDeck deck;
    deck.set_carousel(10);
    deck.set_summary(Summary(), 0);
    TEST_ASSERT_FALSE(deck.tick(30000).screen);
}

/** In rotation mode, Now stays until every location was shown, even with a short interval. */
void test_carousel_waits_for_locations() {
    ScreenDeck deck;
    deck.set_carousel(10);
    deck.set_summary(with(true, false, std::nullopt, 3), 0);
    TEST_ASSERT_FALSE(deck.tick(10000).screen);
    TEST_ASSERT_FALSE(deck.tick(20000).screen);
    TEST_ASSERT_TRUE(deck.tick(30000).screen);
    TEST_ASSERT_EQUAL_INT(as_int(ScreenId::Hourly), as_int(deck.current()));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_available_screens);
    RUN_TEST(test_sky_screen_needs_a_track);
    RUN_TEST(test_new_screens_need_their_data);
    RUN_TEST(test_default_screen);
    RUN_TEST(test_navigation_wraps);
    RUN_TEST(test_idle_returns_to_default);
    RUN_TEST(test_screen_disappears);
    RUN_TEST(test_plan_starts);
    RUN_TEST(test_location_rotation);
    RUN_TEST(test_carousel_steps);
    RUN_TEST(test_carousel_paused_by_input);
    RUN_TEST(test_carousel_off);
    RUN_TEST(test_carousel_single_screen);
    RUN_TEST(test_carousel_waits_for_locations);
    return UNITY_END();
}
