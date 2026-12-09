// Tests for src/model/display_settings.cpp: dimming schedule and brightness.
#include <unity.h>

#include "display_settings.h"

using mad::DimWindow;
using mad::DisplaySettings;

void setUp() {}
void tearDown() {}

/** Valid 24 h times are read as minutes after midnight; anything else is rejected. */
void test_parse_hhmm() {
    TEST_ASSERT_EQUAL_INT(0, mad::parse_hhmm("00:00").value());
    TEST_ASSERT_EQUAL_INT(1325, mad::parse_hhmm("22:05").value());
    TEST_ASSERT_EQUAL_INT(1439, mad::parse_hhmm("23:59").value());
    const char* invalid[] = {"24:00", "12:60", "7:00", "07:0", "07-00", "07:00 ", "ab:cd", ""};
    for (const char* text : invalid) {
        TEST_ASSERT_FALSE_MESSAGE(mad::parse_hhmm(text).has_value(), text);
    }
    TEST_ASSERT_FALSE(mad::parse_hhmm(nullptr).has_value());
}

/** A same-day window includes its start and excludes its end. */
void test_window_same_day() {
    const DimWindow window{13 * 60, 14 * 60, 10};
    TEST_ASSERT_FALSE(mad::in_dim_window(window, 13 * 60 - 1));
    TEST_ASSERT_TRUE(mad::in_dim_window(window, 13 * 60));
    TEST_ASSERT_TRUE(mad::in_dim_window(window, 14 * 60 - 1));
    TEST_ASSERT_FALSE(mad::in_dim_window(window, 14 * 60));
}

/** A window crossing midnight covers the evening and the early morning. */
void test_window_crossing_midnight() {
    const DimWindow window{22 * 60, 7 * 60, 10};
    TEST_ASSERT_FALSE(mad::in_dim_window(window, 21 * 60 + 59));
    TEST_ASSERT_TRUE(mad::in_dim_window(window, 22 * 60));
    TEST_ASSERT_TRUE(mad::in_dim_window(window, 23 * 60 + 59));
    TEST_ASSERT_TRUE(mad::in_dim_window(window, 0));
    TEST_ASSERT_TRUE(mad::in_dim_window(window, 6 * 60 + 59));
    TEST_ASSERT_FALSE(mad::in_dim_window(window, 7 * 60));
    TEST_ASSERT_FALSE(mad::in_dim_window(window, 12 * 60));
}

/** An empty window (start == end) never dims. */
void test_empty_window_never_dims() {
    const DimWindow window{8 * 60, 8 * 60, 10};
    TEST_ASSERT_FALSE(mad::in_dim_window(window, 8 * 60));
    TEST_ASSERT_FALSE(mad::in_dim_window(window, 0));
}

/** Brightness: defaults without settings, the day level, the dim level inside the window. */
void test_brightness_at() {
    TEST_ASSERT_EQUAL_INT(mad::kDefaultBrightnessPct, mad::brightness_at(std::nullopt, 600));

    DisplaySettings no_dim;
    no_dim.brightness_pct = 60;
    TEST_ASSERT_EQUAL_INT(60, mad::brightness_at(no_dim, 23 * 60));

    DisplaySettings dimmed;
    dimmed.brightness_pct = 70;
    dimmed.dim = DimWindow{22 * 60, 7 * 60, 10};
    TEST_ASSERT_EQUAL_INT(10, mad::brightness_at(dimmed, 23 * 60));
    TEST_ASSERT_EQUAL_INT(70, mad::brightness_at(dimmed, 12 * 60));
}

/** Only quarter turns are valid rotations. */
void test_valid_rotations() {
    TEST_ASSERT_TRUE(mad::is_valid_rotation(0));
    TEST_ASSERT_TRUE(mad::is_valid_rotation(90));
    TEST_ASSERT_TRUE(mad::is_valid_rotation(180));
    TEST_ASSERT_TRUE(mad::is_valid_rotation(270));
    TEST_ASSERT_FALSE(mad::is_valid_rotation(45));
    TEST_ASSERT_FALSE(mad::is_valid_rotation(360));
    TEST_ASSERT_FALSE(mad::is_valid_rotation(-90));
}

namespace {

// Where the picture's pixel (x, y) lands on the panel once the picture is turned clockwise:
// written from the geometry, independently of the code under test.
void picture_to_panel(int rotation, int size, int& x, int& y) {
    const int lx = x;
    const int ly = y;
    if (rotation == 90) {
        x = size - 1 - ly;
        y = lx;
    } else if (rotation == 180) {
        x = size - 1 - lx;
        y = size - 1 - ly;
    } else if (rotation == 270) {
        x = ly;
        y = size - 1 - lx;
    }
}

}  // namespace

/** A touch on the panel's top-left corner is the right picture corner for each rotation. */
void test_touch_corners() {
    struct Case {
        int rotation;
        int expected_x;
        int expected_y;
    };
    // Panel top-left (0, 0): with the picture turned 90 degrees clockwise, the panel's top-left
    // shows the picture's bottom-left corner.
    const Case cases[] = {{0, 0, 0}, {90, 0, 239}, {180, 239, 239}, {270, 239, 0}};
    for (const Case& c : cases) {
        int x = 0;
        int y = 0;
        mad::touch_to_picture(c.rotation, 240, 240, x, y);
        TEST_ASSERT_EQUAL_INT(c.expected_x, x);
        TEST_ASSERT_EQUAL_INT(c.expected_y, y);
    }
}

/** For every rotation, a touch on a drawn pixel gives back that pixel. */
void test_touch_follows_picture() {
    const int rotations[] = {0, 90, 180, 270};
    for (int rotation : rotations) {
        for (int ly = 0; ly < 240; ly += 7) {
            for (int lx = 0; lx < 240; lx += 7) {
                int x = lx;
                int y = ly;
                picture_to_panel(rotation, 240, x, y);
                mad::touch_to_picture(rotation, 240, 240, x, y);
                TEST_ASSERT_EQUAL_INT(lx, x);
                TEST_ASSERT_EQUAL_INT(ly, y);
            }
        }
    }
}

/** An invalid rotation leaves the touch point as read. */
void test_touch_invalid_rotation() {
    int x = 10;
    int y = 20;
    mad::touch_to_picture(45, 240, 240, x, y);
    TEST_ASSERT_EQUAL_INT(10, x);
    TEST_ASSERT_EQUAL_INT(20, y);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_parse_hhmm);
    RUN_TEST(test_window_same_day);
    RUN_TEST(test_window_crossing_midnight);
    RUN_TEST(test_empty_window_never_dims);
    RUN_TEST(test_brightness_at);
    RUN_TEST(test_valid_rotations);
    RUN_TEST(test_touch_corners);
    RUN_TEST(test_touch_follows_picture);
    RUN_TEST(test_touch_invalid_rotation);
    return UNITY_END();
}
