// MyAstroDisplay - display settings rules.
#include "display_settings.h"

#include <cctype>

namespace mad {

std::optional<int> parse_hhmm(const char* text) {
    if (text == nullptr) {
        return std::nullopt;
    }
    for (int i = 0; i < 5; ++i) {
        const char c = text[i];
        if (i == 2 ? c != ':' : !std::isdigit(static_cast<unsigned char>(c))) {
            return std::nullopt;
        }
    }
    if (text[5] != '\0') {
        return std::nullopt;
    }
    const int hours = (text[0] - '0') * 10 + (text[1] - '0');
    const int minutes = (text[3] - '0') * 10 + (text[4] - '0');
    if (hours > 23 || minutes > 59) {
        return std::nullopt;
    }
    return hours * 60 + minutes;
}

bool in_dim_window(const DimWindow& window, int minute_of_day) {
    if (window.start_min == window.end_min) {
        return false;  // The server forbids it; an empty window is the safe reading.
    }
    if (window.start_min < window.end_min) {
        return minute_of_day >= window.start_min && minute_of_day < window.end_min;
    }
    // Crosses midnight: from start to 24:00, then from 00:00 to end.
    return minute_of_day >= window.start_min || minute_of_day < window.end_min;
}

int brightness_at(const std::optional<DisplaySettings>& settings, int minute_of_day) {
    if (!settings) {
        return kDefaultBrightnessPct;
    }
    if (settings->dim && in_dim_window(*settings->dim, minute_of_day)) {
        return settings->dim->brightness_pct;
    }
    return settings->brightness_pct;
}

bool is_valid_rotation(int degrees) {
    return degrees == 0 || degrees == 90 || degrees == 180 || degrees == 270;
}

void touch_to_picture(int rotation, int width, int height, int& x, int& y) {
    const int px = x;
    const int py = y;
    switch (rotation) {
        case 90:  // The picture's top-left corner sits at the panel's top-right.
            x = py;
            y = width - 1 - px;
            break;
        case 180:
            x = width - 1 - px;
            y = height - 1 - py;
            break;
        case 270:  // The picture's top-left corner sits at the panel's bottom-left.
            x = height - 1 - py;
            y = px;
            break;
        default:
            break;
    }
}

}  // namespace mad
