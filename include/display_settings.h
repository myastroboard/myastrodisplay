// MyAstroDisplay - per-screen display settings, set in MyAstroBoard ("My screens") and sent in
// the summary's "display" block. Nothing is configured on the device itself.
//
// Contract: brightness values are integers from 5 to 100; dimming times are "HH:MM", 24 h, in the
// main location's timezone; the window may cross midnight, start inclusive, end exclusive.
// Rotation is a clockwise turn of the picture, 0, 90, 180 or 270; touch turns with it.
// The carousel, when on, moves to the next screen every interval (10 to 300 s) while nobody
// touches the screen.
#pragma once

#include <optional>

namespace mad {

// Used when the server sends no "display" block (an older server) or an invalid one.
constexpr int kDefaultBrightnessPct = 80;
constexpr int kMinBrightnessPct = 5;
constexpr int kMaxBrightnessPct = 100;
constexpr int kDefaultRotation = 0;
constexpr int kMinCarouselS = 10;
constexpr int kMaxCarouselS = 300;

struct DimWindow {
    int start_min = 0;  // Minutes after midnight, inclusive.
    int end_min = 0;    // Minutes after midnight, exclusive.
    int brightness_pct = kMinBrightnessPct;
};

struct DisplaySettings {
    int brightness_pct = kDefaultBrightnessPct;
    std::optional<DimWindow> dim;
    int rotation = kDefaultRotation;
    std::optional<int> carousel_s;  // Empty: the carousel is off (default).
};

// "22:05" -> 1325. Empty for anything that is not a valid 24 h time.
std::optional<int> parse_hhmm(const char* text);

// Whether minute_of_day (0-1439) falls in the window.
bool in_dim_window(const DimWindow& window, int minute_of_day);

// The backlight level to use at minute_of_day; firmware defaults without settings.
int brightness_at(const std::optional<DisplaySettings>& settings, int minute_of_day);

// 0, 90, 180 or 270.
bool is_valid_rotation(int degrees);

// Turns a point read on the touch panel (unrotated, width x height) into the coordinates of the
// picture turned clockwise by rotation degrees. An invalid rotation leaves the point unchanged.
void touch_to_picture(int rotation, int width, int height, int& x, int& y);

}  // namespace mad
