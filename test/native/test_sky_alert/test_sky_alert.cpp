// Host tests: alerts drawn from the data (sky clearing, clouds coming, astronomical night).
#include <unity.h>

#include "sky_alert.h"

using mad::SkyAlert;
using mad::SkyWatch;
using mad::Summary;
using mad::Verdict;

namespace {

constexpr int64_t kT0 = 1797222600;  // Any instant: only differences matter.

int at(int hours, int minutes) {
    return hours * 60 + minutes;
}

Summary night_with(Verdict verdict) {
    Summary summary;
    summary.night.sunset = "17:10";
    summary.night.civil_dusk = "17:45";
    summary.night.nautical_dusk = "18:22";
    summary.night.astro_dusk = "19:00";
    summary.night.astro_dawn = "06:30";
    summary.night.nautical_dawn = "07:08";
    summary.night.civil_dawn = "07:45";
    summary.night.sunrise = "08:20";
    summary.now.verdict = verdict;
    return summary;
}

int as_int(SkyAlert alert) {
    return static_cast<int>(alert);
}

}  // namespace

void setUp() {}
void tearDown() {}

/** NO-GO or MAYBE turning GO in the dark is the sky clearing. */
void test_clearing() {
    SkyWatch watch;
    watch.on_summary(night_with(Verdict::NoGo), at(22, 0), kT0);
    TEST_ASSERT_EQUAL_INT(as_int(SkyAlert::Clearing),
                          as_int(watch.on_summary(night_with(Verdict::Go), at(22, 5), kT0 + 300)));

    SkyWatch from_maybe;
    from_maybe.on_summary(night_with(Verdict::Bof), at(22, 0), kT0);
    TEST_ASSERT_EQUAL_INT(
        as_int(SkyAlert::Clearing),
        as_int(from_maybe.on_summary(night_with(Verdict::Go), at(22, 5), kT0 + 300)));
}

/** GO turning NO-GO is clouds coming; GO turning MAYBE is not worth an alert. */
void test_clouds() {
    SkyWatch watch;
    watch.on_summary(night_with(Verdict::Go), at(22, 0), kT0);
    TEST_ASSERT_EQUAL_INT(as_int(SkyAlert::Clouds),
                          as_int(watch.on_summary(night_with(Verdict::NoGo), at(22, 5), kT0 + 1)));

    SkyWatch to_maybe;
    to_maybe.on_summary(night_with(Verdict::Go), at(22, 0), kT0);
    TEST_ASSERT_EQUAL_INT(
        as_int(SkyAlert::None),
        as_int(to_maybe.on_summary(night_with(Verdict::Bof), at(22, 5), kT0 + 1)));
}

/** In daylight or civil twilight the verdict changing raises nothing. */
void test_quiet_in_daylight() {
    SkyWatch watch;
    watch.on_summary(night_with(Verdict::NoGo), at(14, 0), kT0);
    TEST_ASSERT_EQUAL_INT(as_int(SkyAlert::None),
                          as_int(watch.on_summary(night_with(Verdict::Go), at(14, 5), kT0 + 1)));
    watch.on_summary(night_with(Verdict::NoGo), at(17, 20), kT0 + 2);
    TEST_ASSERT_EQUAL_INT(as_int(SkyAlert::None),
                          as_int(watch.on_summary(night_with(Verdict::Go), at(17, 30), kT0 + 3)));
    // Nautical twilight is dark enough.
    watch.on_summary(night_with(Verdict::NoGo), at(17, 40), kT0 + 4);
    TEST_ASSERT_EQUAL_INT(as_int(SkyAlert::Clearing),
                          as_int(watch.on_summary(night_with(Verdict::Go), at(18, 5), kT0 + 5)));
}

/** The first summary, an unknown verdict, or no clock raise nothing; unknown does not hide a
 * change. */
void test_unknowns() {
    SkyWatch watch;
    TEST_ASSERT_EQUAL_INT(as_int(SkyAlert::None),
                          as_int(watch.on_summary(night_with(Verdict::Go), at(22, 0), kT0)));
    TEST_ASSERT_EQUAL_INT(as_int(SkyAlert::None),
                          as_int(watch.on_summary(night_with(Verdict::Unknown), at(22, 5), kT0)));
    TEST_ASSERT_EQUAL_INT(as_int(SkyAlert::Clouds),
                          as_int(watch.on_summary(night_with(Verdict::NoGo), at(22, 10), kT0)));

    SkyWatch no_clock;
    no_clock.on_summary(night_with(Verdict::NoGo), std::nullopt, std::nullopt);
    TEST_ASSERT_EQUAL_INT(
        as_int(SkyAlert::None),
        as_int(no_clock.on_summary(night_with(Verdict::Go), std::nullopt, std::nullopt)));
}

/** At most one alert an hour: a verdict hovering at a threshold does not flash every poll. */
void test_cooldown() {
    SkyWatch watch;
    watch.on_summary(night_with(Verdict::NoGo), at(22, 0), kT0);
    TEST_ASSERT_EQUAL_INT(as_int(SkyAlert::Clearing),
                          as_int(watch.on_summary(night_with(Verdict::Go), at(22, 5), kT0)));
    TEST_ASSERT_EQUAL_INT(as_int(SkyAlert::None), as_int(watch.on_summary(night_with(Verdict::NoGo),
                                                                          at(22, 10), kT0 + 600)));
    TEST_ASSERT_EQUAL_INT(
        as_int(SkyAlert::Clearing),
        as_int(watch.on_summary(night_with(Verdict::Go), at(23, 5), kT0 + SkyWatch::kCooldownS)));
}

/** The astronomical night starting on a GO night is announced, once, when seen happening. */
void test_dark() {
    SkyWatch watch;
    const Summary go = night_with(Verdict::Go);
    TEST_ASSERT_EQUAL_INT(as_int(SkyAlert::None), as_int(watch.on_clock(go, at(18, 58), kT0)));
    TEST_ASSERT_EQUAL_INT(as_int(SkyAlert::Dark), as_int(watch.on_clock(go, at(19, 0), kT0 + 120)));
    TEST_ASSERT_EQUAL_INT(as_int(SkyAlert::None), as_int(watch.on_clock(go, at(19, 1), kT0 + 180)));

    // Switched on in the middle of the night: quiet.
    SkyWatch late;
    TEST_ASSERT_EQUAL_INT(as_int(SkyAlert::None), as_int(late.on_clock(go, at(23, 0), kT0)));

    // A cloudy night: nothing to announce.
    SkyWatch cloudy;
    const Summary nogo = night_with(Verdict::NoGo);
    cloudy.on_clock(nogo, at(18, 58), kT0);
    TEST_ASSERT_EQUAL_INT(as_int(SkyAlert::None), as_int(cloudy.on_clock(nogo, at(19, 0), kT0)));
}

/** Each alert has its animation kind and its label. */
void test_alert_texts() {
    TEST_ASSERT_EQUAL_STRING("sky_clearing", mad::sky_alert_kind(SkyAlert::Clearing));
    TEST_ASSERT_EQUAL_STRING("sky_clouds", mad::sky_alert_kind(SkyAlert::Clouds));
    TEST_ASSERT_EQUAL_STRING("sky_dark", mad::sky_alert_kind(SkyAlert::Dark));
    TEST_ASSERT_NULL(mad::sky_alert_kind(SkyAlert::None));
    TEST_ASSERT_EQUAL_STRING("alert_clear", mad::sky_alert_label_key(SkyAlert::Clearing));
    TEST_ASSERT_EQUAL_STRING("Clouds coming", mad::sky_alert_fallback(SkyAlert::Clouds));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_clearing);
    RUN_TEST(test_clouds);
    RUN_TEST(test_quiet_in_daylight);
    RUN_TEST(test_unknowns);
    RUN_TEST(test_cooldown);
    RUN_TEST(test_dark);
    RUN_TEST(test_alert_texts);
    return UNITY_END();
}
