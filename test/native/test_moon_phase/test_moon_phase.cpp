// Host tests: the lit part of the Moon's disc.
#include <unity.h>

#include <initializer_list>

#include "moon_phase.h"

namespace {

constexpr int kSize = 200;
constexpr float kPixel = 2.0F / kSize;

float lit(float x, float y, int pct, bool waxing) {
    return mad::moon_lit(x, y, pct, waxing, kPixel);
}

// The lit share of the disc's area, in percent.
float lit_area_pct(int pct, bool waxing) {
    float disc = 0;
    float lit_part = 0;
    for (int row = 0; row < kSize; ++row) {
        for (int column = 0; column < kSize; ++column) {
            const float x = (static_cast<float>(column) + 0.5F) * kPixel - 1.0F;
            const float y = (static_cast<float>(row) + 0.5F) * kPixel - 1.0F;
            const float coverage = mad::moon_disc_coverage(x, y, kPixel);
            disc += coverage;
            lit_part += coverage * lit(x, y, pct, waxing);
        }
    }
    return 100.0F * lit_part / disc;
}

}  // namespace

void setUp() {}
void tearDown() {}

/** The lit area is the illumination shown next to it, waxing or waning. */
void test_lit_area_is_the_illumination() {
    for (const int pct : {0, 1, 22, 50, 66, 99, 100}) {
        TEST_ASSERT_FLOAT_WITHIN(0.5F, static_cast<float>(pct), lit_area_pct(pct, true));
        TEST_ASSERT_FLOAT_WITHIN(0.5F, static_cast<float>(pct), lit_area_pct(pct, false));
    }
}

/** A gibbous Moon bulges past the centre into the dark side, and meets the edge at the poles. */
void test_gibbous_terminator_bulges_to_the_dark_side() {
    TEST_ASSERT_EQUAL_FLOAT(1.0F, lit(-0.25F, 0.0F, 66, true));
    TEST_ASSERT_EQUAL_FLOAT(0.0F, lit(-0.40F, 0.0F, 66, true));
    TEST_ASSERT_EQUAL_FLOAT(0.0F, lit(-0.25F, 0.9F, 66, true));
    TEST_ASSERT_EQUAL_FLOAT(0.0F, lit(-0.25F, -0.9F, 66, true));
}

/** A crescent leaves the centre dark; its terminator bends towards the lit side. */
void test_crescent_leaves_the_centre_dark() {
    TEST_ASSERT_EQUAL_FLOAT(0.0F, lit(0.0F, 0.0F, 22, true));
    TEST_ASSERT_EQUAL_FLOAT(0.0F, lit(0.5F, 0.0F, 22, true));
    TEST_ASSERT_EQUAL_FLOAT(1.0F, lit(0.6F, 0.0F, 22, true));
}

/** The waning Moon is the mirror of the waxing one. */
void test_waning_mirrors_waxing() {
    TEST_ASSERT_EQUAL_FLOAT(1.0F, lit(0.9F, 0.0F, 66, true));
    TEST_ASSERT_EQUAL_FLOAT(0.0F, lit(-0.9F, 0.0F, 66, true));
    TEST_ASSERT_EQUAL_FLOAT(0.0F, lit(0.9F, 0.0F, 66, false));
    TEST_ASSERT_EQUAL_FLOAT(1.0F, lit(-0.9F, 0.0F, 66, false));
}

/** An illumination out of range is the nearest valid one. */
void test_out_of_range_is_clamped() {
    TEST_ASSERT_EQUAL_FLOAT(0.0F, lit(0.9F, 0.0F, -5, true));
    TEST_ASSERT_EQUAL_FLOAT(1.0F, lit(-0.9F, 0.0F, 120, true));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_lit_area_is_the_illumination);
    RUN_TEST(test_gibbous_terminator_bulges_to_the_dark_side);
    RUN_TEST(test_crescent_leaves_the_centre_dark);
    RUN_TEST(test_waning_mirrors_waxing);
    RUN_TEST(test_out_of_range_is_clamped);
    return UNITY_END();
}
