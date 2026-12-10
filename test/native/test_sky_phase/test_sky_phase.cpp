// Host tests: the phase of the sky from the night's times.
#include <unity.h>

#include "sky_phase.h"

using mad::Night;
using mad::SkyPhase;

namespace {

Night winter_night() {
    Night night;
    night.sunset = "17:10";
    night.civil_dusk = "17:45";
    night.nautical_dusk = "18:22";
    night.astro_dusk = "19:00";
    night.astro_dawn = "06:30";
    night.nautical_dawn = "07:08";
    night.civil_dawn = "07:45";
    night.sunrise = "08:20";
    return night;
}

int at(int hours, int minutes) {
    return hours * 60 + minutes;
}

void expect(SkyPhase expected, const Night& night, int minutes) {
    TEST_ASSERT_EQUAL_INT(static_cast<int>(expected),
                          static_cast<int>(mad::sky_phase(night, minutes)));
}

}  // namespace

void setUp() {}
void tearDown() {}

/** Each phase runs from its own boundary to the next, around the evening and the morning. */
void test_phases_through_the_night() {
    const Night night = winter_night();
    expect(SkyPhase::Day, night, at(12, 0));
    expect(SkyPhase::Civil, night, at(17, 10));
    expect(SkyPhase::Civil, night, at(17, 44));
    expect(SkyPhase::Nautical, night, at(18, 0));
    expect(SkyPhase::Astro, night, at(18, 30));
    expect(SkyPhase::Night, night, at(23, 0));
    expect(SkyPhase::Night, night, at(2, 0));
    expect(SkyPhase::Astro, night, at(6, 45));
    expect(SkyPhase::Nautical, night, at(7, 30));
    expect(SkyPhase::Civil, night, at(8, 0));
    expect(SkyPhase::Day, night, at(8, 20));
}

/** A dusk after midnight (summer, high latitude) is still read on the circle. */
void test_dusk_after_midnight() {
    Night night = winter_night();
    night.astro_dusk = "00:40";
    night.astro_dawn = "02:10";
    expect(SkyPhase::Astro, night, at(23, 50));
    expect(SkyPhase::Night, night, at(1, 0));
    expect(SkyPhase::Astro, night, at(2, 30));
}

/** No astronomical dusk (the Sun stays above -18 degrees): the darkest phase is astro twilight. */
void test_missing_times_are_skipped() {
    Night night = winter_night();
    night.astro_dusk.clear();
    night.astro_dawn.clear();
    expect(SkyPhase::Astro, night, at(0, 0));
    expect(SkyPhase::Nautical, night, at(7, 30));
}

/** Without times or without the clock the phase is unknown. */
void test_unknown() {
    expect(SkyPhase::Unknown, Night(), at(12, 0));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(SkyPhase::Unknown),
                          static_cast<int>(mad::sky_phase(winter_night(), std::nullopt)));
}

/** Each phase has a label key and an English fallback; unknown has neither. */
void test_labels() {
    TEST_ASSERT_EQUAL_STRING("sky_night", mad::sky_phase_label_key(SkyPhase::Night));
    TEST_ASSERT_EQUAL_STRING("Civil twilight", mad::sky_phase_fallback(SkyPhase::Civil));
    TEST_ASSERT_EQUAL_STRING("", mad::sky_phase_label_key(SkyPhase::Unknown));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_phases_through_the_night);
    RUN_TEST(test_dusk_after_midnight);
    RUN_TEST(test_missing_times_are_skipped);
    RUN_TEST(test_unknown);
    RUN_TEST(test_labels);
    return UNITY_END();
}
