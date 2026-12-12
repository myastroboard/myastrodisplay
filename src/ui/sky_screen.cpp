// MyAstroDisplay - the "Sun and Moon" screen. 240x240.
#include "sky_screen.h"

#include <algorithm>
#include <initializer_list>
#include <string>

#include "fonts.h"
#include "format.h"
#include "sky_phase.h"
#include "sky_track.h"
#include "ui_style.h"

namespace mad {
namespace {

constexpr int32_t kWidth = 240;
constexpr int32_t kMargin = 8;
constexpr int32_t kContentWidth = kWidth - 2 * kMargin;
constexpr int32_t kColumnWidth = 112;

// The chart: 24 h across; above the horizon up to 70 degrees, below it down to the nadir, on a
// tighter scale (what is under the horizon matters less).
constexpr int32_t kChartLeft = kMargin;
constexpr int32_t kChartWidth = kContentWidth;
constexpr int32_t kChartTop = 54;
constexpr int32_t kChartHeight = 112;
constexpr int32_t kAboveHeight = 64;
constexpr int32_t kHorizonY = kChartTop + kAboveHeight;
constexpr float kMaxAltitude = 70.0f;

// The Sun warm and thick, the Moon cool and thin: told apart at a glance, even in a photo.
constexpr uint32_t kColorSun = 0xFFA928;
constexpr uint32_t kColorMoon = 0xA9BCD6;
constexpr int32_t kSunLine = 3;
constexpr int32_t kMoonLine = 2;
constexpr int32_t kSunSize = 12;
constexpr int32_t kMoonSize = 10;

// Runs of one phase across the chart; runs of known samples along a curve, and of the curve above
// the horizon.
constexpr std::size_t kMaxBands = 16;
constexpr std::size_t kMaxRuns = 4;
constexpr std::size_t kMaxRisen = 4;
constexpr std::size_t kTicks = 3;
constexpr int kTickHours[kTicks] = {18, 0, 6};

// The whole curve dimmed, and in full colour where the body is up.
struct Curve {
    lv_obj_t* lines[kMaxRuns] = {};
    lv_point_precise_t points[kMaxTrackSamples] = {};
    lv_obj_t* risen[kMaxRisen] = {};
    // Each risen run may add a point where it crosses the horizon, at both ends.
    lv_point_precise_t risen_points[kMaxTrackSamples + 2 * kMaxRisen] = {};
};

struct Sky {
    lv_obj_t* screen = nullptr;
    lv_obj_t* title = nullptr;
    lv_obj_t* night = nullptr;
    lv_obj_t* bands[kMaxBands] = {};
    lv_obj_t* tick_lines[kTicks] = {};
    lv_obj_t* ticks[kTicks] = {};
    lv_obj_t* horizon = nullptr;
    Curve sun;
    Curve moon;
    lv_obj_t* now_line = nullptr;
    lv_obj_t* sun_dot = nullptr;
    lv_obj_t* moon_dot = nullptr;
    lv_obj_t* rise_label = nullptr;
    lv_obj_t* rise_value = nullptr;
    lv_obj_t* set_label = nullptr;
    lv_obj_t* set_value = nullptr;
    lv_obj_t* moon_icon = nullptr;
};

Sky g_sky;

lv_obj_t* make_rect(lv_obj_t* parent, uint32_t color) {
    lv_obj_t* rect = lv_obj_create(parent);
    lv_obj_remove_style_all(rect);
    lv_obj_set_style_bg_opa(rect, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(rect, lv_color_hex(color), 0);
    lv_obj_set_clickable(rect, false);
    return rect;
}

lv_obj_t* make_dot(lv_obj_t* parent, int32_t size, uint32_t color) {
    lv_obj_t* dot = make_rect(parent, color);
    lv_obj_set_size(dot, size, size);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    return dot;
}

uint32_t phase_color(SkyPhase phase) {
    switch (phase) {
        case SkyPhase::Day:
            return 0x2E4466;
        case SkyPhase::Civil:
            return 0x263656;
        case SkyPhase::Nautical:
            return 0x1D2945;
        case SkyPhase::Astro:
            return 0x161E36;
        case SkyPhase::Night:
            return 0x0A0D18;
        case SkyPhase::Unknown:
            break;
    }
    return kColorBackground;
}

int32_t x_of(const SkyTrack& track, int64_t at) {
    const int64_t span = std::max<int64_t>(track.span_s(), 1);
    return kChartLeft + static_cast<int32_t>((at - track.start_at) * kChartWidth / span);
}

int32_t y_of(float degrees) {
    if (degrees >= 0.0f) {
        const float up = std::min(kMaxAltitude, degrees);
        return kHorizonY - static_cast<int32_t>(up * kAboveHeight / kMaxAltitude);
    }
    const float down = std::min(90.0f, -degrees);
    return kHorizonY + static_cast<int32_t>(down * (kChartHeight - kAboveHeight - 1) / 90.0f);
}

// The moment at the middle of chart column c.
int64_t at_column(const SkyTrack& track, int32_t c) {
    return track.start_at + (track.span_s() * (2 * c + 1)) / (2 * kChartWidth);
}

// The sky behind: one rectangle per run of columns in the same phase of the Sun.
void fill_bands(Sky& s, const SkyTrack& track) {
    std::size_t used = 0;
    int32_t run_start = 0;
    SkyPhase run_phase = SkyPhase::Unknown;
    // Column kChartWidth is past the chart: it closes the last run.
    for (int32_t c = 0; c <= kChartWidth; ++c) {
        SkyPhase phase = SkyPhase::Unknown;
        if (c < kChartWidth) {
            const std::optional<float> sun = track_altitude(track, track.sun, at_column(track, c));
            phase = sun ? phase_of_sun_altitude(*sun) : SkyPhase::Unknown;
        }
        if (c == 0) {
            run_phase = phase;
            continue;
        }
        if (phase == run_phase && c < kChartWidth) {
            continue;
        }
        if (run_phase != SkyPhase::Unknown && used < kMaxBands) {
            lv_obj_t* band = s.bands[used++];
            lv_obj_set_style_bg_color(band, lv_color_hex(phase_color(run_phase)), 0);
            lv_obj_set_pos(band, kChartLeft + run_start, kChartTop);
            lv_obj_set_size(band, c - run_start, kChartHeight);
            lv_obj_set_hidden(band, false);
        }
        run_start = c;
        run_phase = phase;
    }
    for (std::size_t i = used; i < kMaxBands; ++i) {
        lv_obj_set_hidden(s.bands[i], true);
    }
}

// The dimmed curve: one line per run of known samples, a missing sample leaves a gap.
void fill_dimmed(Curve& curve, const SkyTrack& track,
                 const std::vector<std::optional<int>>& samples) {
    const int64_t step_s = static_cast<int64_t>(track.step_min) * 60;
    std::size_t used = 0;
    std::size_t i = 0;
    while (i < samples.size() && used < kMaxRuns) {
        if (!samples[i]) {
            ++i;
            continue;
        }
        const std::size_t first = i;
        while (i < samples.size() && samples[i]) {
            curve.points[i].x = x_of(track, track.start_at + static_cast<int64_t>(i) * step_s);
            curve.points[i].y = y_of(static_cast<float>(*samples[i]));
            ++i;
        }
        if (i - first >= 2) {
            lv_obj_t* line = curve.lines[used++];
            lv_line_set_points(line, &curve.points[first], static_cast<uint32_t>(i - first));
            lv_obj_set_hidden(line, false);
        }
    }
    for (std::size_t k = used; k < kMaxRuns; ++k) {
        lv_obj_set_hidden(curve.lines[k], true);
    }
}

// The bright curve: the parts above the horizon, cut where the body rises and sets.
void fill_risen(Curve& curve, const SkyTrack& track,
                const std::vector<std::optional<int>>& samples) {
    const int64_t step_s = static_cast<int64_t>(track.step_min) * 60;
    const auto point = [&track](int64_t at, float degrees) {
        lv_point_precise_t p;
        p.x = x_of(track, at);
        p.y = y_of(degrees);
        return p;
    };
    std::size_t used = 0;
    std::size_t count = 0;  // Points written in risen_points.
    std::size_t first = 0;  // Where the open run starts in risen_points.
    bool open = false;
    const auto close = [&]() {
        if (open && count - first >= 2 && used < kMaxRisen) {
            lv_obj_t* line = curve.risen[used++];
            lv_line_set_points(line, &curve.risen_points[first],
                               static_cast<uint32_t>(count - first));
            lv_obj_set_hidden(line, false);
        }
        open = false;
    };
    const std::size_t capacity = sizeof(curve.risen_points) / sizeof(curve.risen_points[0]);
    for (std::size_t i = 0; i + 1 < samples.size() && count + 2 <= capacity; ++i) {
        if (!samples[i] || !samples[i + 1]) {
            close();
            continue;
        }
        const float a = static_cast<float>(*samples[i]);
        const float b = static_cast<float>(*samples[i + 1]);
        const int64_t ta = track.start_at + static_cast<int64_t>(i) * step_s;
        const int64_t tb = ta + step_s;
        // The moment the segment crosses the horizon, when it does.
        const int64_t tc = a != b ? ta + static_cast<int64_t>(step_s * a / (a - b)) : ta;
        if (a >= 0.0f) {
            if (!open) {
                open = true;
                first = count;
                curve.risen_points[count++] = point(ta, a);
            }
            if (b >= 0.0f) {
                curve.risen_points[count++] = point(tb, b);
            } else {
                curve.risen_points[count++] = point(tc, 0.0f);
                close();
            }
        } else if (b >= 0.0f) {
            open = true;
            first = count;
            curve.risen_points[count++] = point(tc, 0.0f);
            curve.risen_points[count++] = point(tb, b);
        }
    }
    close();
    for (std::size_t k = used; k < kMaxRisen; ++k) {
        lv_obj_set_hidden(curve.risen[k], true);
    }
}

void fill_curve(Curve& curve, const SkyTrack& track,
                const std::vector<std::optional<int>>& samples) {
    fill_dimmed(curve, track, samples);
    fill_risen(curve, track, samples);
}

lv_obj_t* make_line(lv_obj_t* parent, lv_color_t color, int32_t width) {
    lv_obj_t* line = lv_line_create(parent);
    lv_obj_set_pos(line, 0, 0);
    lv_obj_set_style_line_width(line, width, 0);
    lv_obj_set_style_line_color(line, color, 0);
    lv_obj_set_style_line_rounded(line, true, 0);
    lv_obj_set_clickable(line, false);
    lv_obj_set_hidden(line, true);
    return line;
}

void create_curve(lv_obj_t* parent, Curve& curve, uint32_t color, int32_t width) {
    // Dimmed by mixing with the night, not by opacity: overlapping segment ends would show dots.
    const lv_color_t dimmed = lv_color_mix(lv_color_hex(color), lv_color_hex(0x0A0D18), 100);
    for (lv_obj_t*& line : curve.lines) {
        line = make_line(parent, dimmed, width);
    }
    for (lv_obj_t*& line : curve.risen) {
        line = make_line(parent, lv_color_hex(color), width);
    }
}

// "18" in 24 h, "6 PM" in 12 h.
std::string tick_text(int hour, const std::string& time_format) {
    const std::string hh = (hour < 10 ? "0" : "") + std::to_string(hour) + ":00";
    std::string text = format_time(hh, time_format);
    const std::size_t colon = text.find(':');
    if (colon == std::string::npos) {
        return text;
    }
    if (time_format == "12h") {
        return text.erase(colon, 3);
    }
    return text.substr(0, colon);
}

// A body where it is now: hidden when its altitude is not known at that moment.
void place_dot(lv_obj_t* dot, int32_t size, const SkyTrack& track,
               const std::vector<std::optional<int>>& samples, int64_t now) {
    const std::optional<float> altitude = track_altitude(track, samples, now);
    lv_obj_set_hidden(dot, !altitude);
    if (altitude) {
        lv_obj_set_pos(dot, x_of(track, now) - size / 2, y_of(*altitude) - size / 2);
        lv_obj_set_style_opa(dot, *altitude >= 0.0f ? LV_OPA_COVER : LV_OPA_50, 0);
    }
}

}  // namespace

void sky_screen_create(lv_event_cb_t on_input) {
    Sky& s = g_sky;
    s.screen = make_screen(kColorBackground);
    lv_obj_add_event_cb(s.screen, on_input, LV_EVENT_ALL, nullptr);

    s.title = make_label(s.screen, &mad_font_14, kContentWidth, kColorMuted);
    lv_obj_align(s.title, LV_ALIGN_TOP_MID, 0, 8);
    s.night = make_label(s.screen, &mad_font_20, kContentWidth, kColorText);
    lv_obj_align(s.night, LV_ALIGN_TOP_MID, 0, 25);

    for (lv_obj_t*& band : s.bands) {
        band = make_rect(s.screen, kColorBackground);
        lv_obj_set_hidden(band, true);
    }
    for (std::size_t i = 0; i < kTicks; ++i) {
        s.tick_lines[i] = make_rect(s.screen, 0xFFFFFF);
        lv_obj_set_style_bg_opa(s.tick_lines[i], LV_OPA_10, 0);
        lv_obj_set_size(s.tick_lines[i], 1, kChartHeight);
        s.ticks[i] = make_label(s.screen, &mad_font_14, 60, kColorMuted);
    }
    s.horizon = make_rect(s.screen, 0xFFFFFF);
    lv_obj_set_style_bg_opa(s.horizon, LV_OPA_40, 0);
    lv_obj_set_pos(s.horizon, kChartLeft, kHorizonY);
    lv_obj_set_size(s.horizon, kChartWidth, 1);

    create_curve(s.screen, s.moon, kColorMoon, kMoonLine);
    create_curve(s.screen, s.sun, kColorSun, kSunLine);

    s.now_line = make_rect(s.screen, 0xFFFFFF);
    lv_obj_set_style_bg_opa(s.now_line, LV_OPA_70, 0);
    lv_obj_set_size(s.now_line, 1, kChartHeight);
    s.moon_dot = make_dot(s.screen, kMoonSize, kColorMoon);
    s.sun_dot = make_dot(s.screen, kSunSize, kColorSun);

    // The Moon's next rise and set, in two columns around a small Moon.
    constexpr int32_t kLabelsY = 190;
    s.rise_label = make_label(s.screen, &mad_font_14, kColumnWidth, kColorMoon);
    lv_obj_align(s.rise_label, LV_ALIGN_TOP_LEFT, kMargin, kLabelsY);
    s.rise_value = make_label(s.screen, &mad_font_20, kColumnWidth, kColorText);
    lv_obj_align(s.rise_value, LV_ALIGN_TOP_LEFT, kMargin, kLabelsY + 16);
    s.set_label = make_label(s.screen, &mad_font_14, kColumnWidth, kColorMoon);
    lv_obj_align(s.set_label, LV_ALIGN_TOP_RIGHT, -kMargin, kLabelsY);
    s.set_value = make_label(s.screen, &mad_font_20, kColumnWidth, kColorText);
    lv_obj_align(s.set_value, LV_ALIGN_TOP_RIGHT, -kMargin, kLabelsY + 16);
    s.moon_icon = make_dot(s.screen, kMoonSize, kColorMoon);
    lv_obj_align(s.moon_icon, LV_ALIGN_TOP_MID, 0, kLabelsY + 14);
}

void sky_screen_update(const Summary& summary, std::optional<int64_t> now_unix) {
    Sky& s = g_sky;
    const std::string& tf = summary.time_format;
    lv_label_set_text(s.title, summary.label("sky_night", "Full night"));
    const Night& night = summary.night;
    const std::string span =
        night.astro_dusk.empty() || night.astro_dawn.empty()
            ? std::string(kUnknownValue)
            : format_time(night.astro_dusk, tf) + " - " + format_time(night.astro_dawn, tf);
    lv_label_set_text(s.night, span.c_str());

    lv_label_set_text(s.rise_label, summary.label("rise", "Rise"));
    lv_label_set_text(s.set_label, summary.label("set", "Set"));
    lv_label_set_text(s.rise_value, night.moon_rise.empty()
                                        ? kUnknownValue
                                        : format_time(night.moon_rise, tf).c_str());
    lv_label_set_text(s.set_value, night.moon_set.empty()
                                       ? kUnknownValue
                                       : format_time(night.moon_set, tf).c_str());

    if (!summary.sky_track) {
        for (lv_obj_t* band : s.bands) {
            lv_obj_set_hidden(band, true);
        }
        for (Curve* curve : {&s.sun, &s.moon}) {
            for (lv_obj_t* line : curve->lines) {
                lv_obj_set_hidden(line, true);
            }
            for (lv_obj_t* line : curve->risen) {
                lv_obj_set_hidden(line, true);
            }
        }
        lv_obj_set_hidden(s.now_line, true);
        lv_obj_set_hidden(s.sun_dot, true);
        lv_obj_set_hidden(s.moon_dot, true);
        return;
    }
    const SkyTrack& track = *summary.sky_track;
    fill_bands(s, track);
    fill_curve(s.sun, track, track.sun);
    fill_curve(s.moon, track, track.moon);

    // The track opens at local noon: 18:00 is 6 h in, midnight 12 h, 06:00 18 h.
    for (std::size_t i = 0; i < kTicks; ++i) {
        const int64_t hours_in = (kTickHours[i] - 12 + 24) % 24;
        const int32_t x = x_of(track, track.start_at + hours_in * 3600);
        lv_obj_set_pos(s.tick_lines[i], x, kChartTop);
        lv_label_set_text(s.ticks[i], tick_text(kTickHours[i], tf).c_str());
        lv_obj_set_pos(s.ticks[i], x - 30, kChartTop + kChartHeight + 2);
    }

    const bool now_known =
        now_unix && *now_unix >= track.start_at && *now_unix <= track.start_at + track.span_s();
    lv_obj_set_hidden(s.now_line, !now_known);
    if (!now_known) {
        lv_obj_set_hidden(s.sun_dot, true);
        lv_obj_set_hidden(s.moon_dot, true);
        return;
    }
    lv_obj_set_pos(s.now_line, x_of(track, *now_unix), kChartTop);
    place_dot(s.moon_dot, kMoonSize, track, track.moon, *now_unix);
    place_dot(s.sun_dot, kSunSize, track, track.sun, *now_unix);
}

void sky_screen_show() {
    show_screen(g_sky.screen);
}

}  // namespace mad
