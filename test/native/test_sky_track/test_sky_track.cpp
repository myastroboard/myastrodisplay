// Tests for src/model/sky_track.cpp: the Sun and Moon altitudes between two samples.
#include <unity.h>

#include "sky_phase.h"
#include "sky_track.h"

using mad::SkyPhase;
using mad::SkyTrack;

namespace {

constexpr int64_t kStart = 1797073200;  // 2026-12-12 12:00 in Paris.

SkyTrack track_of(std::vector<std::optional<int>> sun) {
    SkyTrack track;
    track.start_at = kStart;
    track.step_min = 30;
    track.sun = std::move(sun);
    return track;
}

template <typename E>
int as_int(E value) {
    return static_cast<int>(value);
}

}  // namespace

void setUp() {}
void tearDown() {}

/** On a sample, the altitude is the sample itself. */
void test_on_a_sample() {
    const SkyTrack track = track_of({10, 4, -2});
    TEST_ASSERT_EQUAL_FLOAT(10.0f, *mad::track_altitude(track, track.sun, kStart));
    TEST_ASSERT_EQUAL_FLOAT(-2.0f, *mad::track_altitude(track, track.sun, kStart + 3600));
}

/** Between two samples, the altitude moves in a straight line. */
void test_between_samples() {
    const SkyTrack track = track_of({10, 4, -2});
    TEST_ASSERT_EQUAL_FLOAT(7.0f, *mad::track_altitude(track, track.sun, kStart + 900));
    TEST_ASSERT_EQUAL_FLOAT(2.5f, *mad::track_altitude(track, track.sun, kStart + 1800 + 450));
}

/** Before the first sample or after the last one, nothing is known. */
void test_outside_the_track() {
    const SkyTrack track = track_of({10, 4, -2});
    TEST_ASSERT_FALSE(mad::track_altitude(track, track.sun, kStart - 1).has_value());
    TEST_ASSERT_FALSE(mad::track_altitude(track, track.sun, kStart + 3601).has_value());
    TEST_ASSERT_EQUAL_INT(3600, static_cast<int>(track.span_s()));
}

/** A missing sample leaves a gap: no value is made up on either side of it. */
void test_missing_sample_is_a_gap() {
    const SkyTrack track = track_of({10, std::nullopt, -2});
    TEST_ASSERT_FALSE(mad::track_altitude(track, track.sun, kStart + 1800).has_value());
    TEST_ASSERT_FALSE(mad::track_altitude(track, track.sun, kStart + 900).has_value());
    TEST_ASSERT_FALSE(mad::track_altitude(track, track.sun, kStart + 2700).has_value());
    TEST_ASSERT_EQUAL_FLOAT(10.0f, *mad::track_altitude(track, track.sun, kStart));
}

/** A track without a usable step gives nothing rather than dividing by zero. */
void test_invalid_step() {
    SkyTrack track = track_of({10, 4});
    track.step_min = 0;
    TEST_ASSERT_FALSE(mad::track_altitude(track, track.sun, kStart).has_value());
    TEST_ASSERT_EQUAL_INT(0, static_cast<int>(track.span_s()));
}

/** The Moon list is read with the same timing as the Sun's. */
void test_moon_samples() {
    SkyTrack track = track_of({10, 4, -2});
    track.moon = {-30, -20};
    TEST_ASSERT_EQUAL_FLOAT(-25.0f, *mad::track_altitude(track, track.moon, kStart + 900));
    TEST_ASSERT_FALSE(mad::track_altitude(track, track.moon, kStart + 3600).has_value());
}

/** The Sun's altitude gives the phase: horizon, then -6, -12 and -18 degrees. */
void test_phase_of_sun_altitude() {
    TEST_ASSERT_EQUAL_INT(as_int(SkyPhase::Day), as_int(mad::phase_of_sun_altitude(12.0f)));
    TEST_ASSERT_EQUAL_INT(as_int(SkyPhase::Day), as_int(mad::phase_of_sun_altitude(0.0f)));
    TEST_ASSERT_EQUAL_INT(as_int(SkyPhase::Civil), as_int(mad::phase_of_sun_altitude(-0.5f)));
    TEST_ASSERT_EQUAL_INT(as_int(SkyPhase::Civil), as_int(mad::phase_of_sun_altitude(-6.0f)));
    TEST_ASSERT_EQUAL_INT(as_int(SkyPhase::Nautical), as_int(mad::phase_of_sun_altitude(-6.1f)));
    TEST_ASSERT_EQUAL_INT(as_int(SkyPhase::Astro), as_int(mad::phase_of_sun_altitude(-18.0f)));
    TEST_ASSERT_EQUAL_INT(as_int(SkyPhase::Night), as_int(mad::phase_of_sun_altitude(-18.1f)));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_on_a_sample);
    RUN_TEST(test_between_samples);
    RUN_TEST(test_outside_the_track);
    RUN_TEST(test_missing_sample_is_a_gap);
    RUN_TEST(test_invalid_step);
    RUN_TEST(test_moon_samples);
    RUN_TEST(test_phase_of_sun_altitude);
    return UNITY_END();
}
