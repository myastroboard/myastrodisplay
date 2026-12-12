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

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_available_screens);
    RUN_TEST(test_sky_screen_needs_a_track);
    RUN_TEST(test_default_screen);
    RUN_TEST(test_navigation_wraps);
    RUN_TEST(test_idle_returns_to_default);
    RUN_TEST(test_screen_disappears);
    RUN_TEST(test_plan_starts);
    RUN_TEST(test_location_rotation);
    return UNITY_END();
}
