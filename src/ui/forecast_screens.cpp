// MyAstroDisplay - "Next hours", "Next nights" and "Moon". 240x240 each.
#include "forecast_screens.h"

#include <algorithm>
#include <string>
#include <vector>

#include "fonts.h"
#include "format.h"
#include "moon_phase.h"
#include "moon_texture.h"
#include "ui_style.h"

namespace mad {
namespace {

constexpr int32_t kWidth = 240;
constexpr int32_t kMargin = 8;
constexpr int32_t kContentWidth = kWidth - 2 * kMargin;
constexpr uint32_t kColorNightText = 0x9AA6F5;  // The time of a full-night hour.
constexpr uint32_t kColorMoon = 0xE8EAEE;

lv_obj_t* make_left_label(lv_obj_t* parent, const lv_font_t* font, int32_t width, uint32_t color) {
    lv_obj_t* label = make_label(parent, font, width, color);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_LEFT, 0);
    return label;
}

lv_obj_t* make_right_label(lv_obj_t* parent, const lv_font_t* font, int32_t width, uint32_t color) {
    lv_obj_t* label = make_label(parent, font, width, color);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_RIGHT, 0);
    return label;
}

// --- Next hours -------------------------------------------------------------------------------

constexpr std::size_t kWeatherRows = 6;
constexpr int32_t kIconTop = 29;
constexpr int32_t kIconWidth = 26;
constexpr int32_t kIconHeight = 18;
constexpr int32_t kUnitTop = 47;
constexpr int32_t kWeatherRowTop = 68;
constexpr int32_t kWeatherRowHeight = 24;
constexpr int32_t kLegendTop = 216;

// Columns: hour, clouds, temperature, rain, wind; x and width.
enum Column { kHour, kClouds, kTemp, kRain, kWind, kColumns };
constexpr int32_t kColumnX[kColumns] = {6, 50, 104, 152, 190};
constexpr int32_t kColumnWidth[kColumns] = {44, 52, 46, 38, 44};

// The start of an hour: "21:00", or "9 PM" in 12 h (the minutes are always 00).
std::string hour_text(const std::string& t, const std::string& time_format) {
    std::string text = format_time(t, time_format);
    const std::size_t minutes = text.find(":00 ");
    if (minutes != std::string::npos) {
        text.erase(minutes, 3);
    }
    return text;
}

struct WeatherWidgets {
    lv_obj_t* screen = nullptr;
    lv_obj_t* title = nullptr;
    lv_obj_t* cells[kWeatherRows][kColumns] = {};
    lv_obj_t* legend_dot = nullptr;
    lv_obj_t* legend = nullptr;
};

WeatherWidgets g_weather;

// The column headings are drawn, not written: the same in every language, and never cut short.
// Each icon fills a kIconWidth x kIconHeight box.
lv_obj_t* icon_box(lv_obj_t* parent, Column column) {
    lv_obj_t* box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_set_size(box, kIconWidth, kIconHeight);
    lv_obj_set_pos(box, kColumnX[column] + (kColumnWidth[column] - kIconWidth) / 2, kIconTop);
    lv_obj_set_clickable(box, false);
    return box;
}

void disc_at(lv_obj_t* parent, int32_t size, uint32_t color, int32_t cx, int32_t cy) {
    lv_obj_set_pos(make_disc(parent, size, color), cx - size / 2, cy - size / 2);
}

// A line through points (kept by LVGL: they must outlive the object).
void stroke(lv_obj_t* parent, const lv_point_precise_t* points, uint32_t count, uint32_t color) {
    lv_obj_t* line = lv_line_create(parent);
    lv_line_set_points(line, points, count);
    lv_obj_set_style_line_width(line, 2, 0);
    lv_obj_set_style_line_color(line, lv_color_hex(color), 0);
    lv_obj_set_style_line_rounded(line, true, 0);
    lv_obj_set_clickable(line, false);
}

void cloud_icon(lv_obj_t* box) {
    constexpr uint32_t kCloud = 0xC8D0DC;
    disc_at(box, 10, kCloud, 7, 11);
    disc_at(box, 14, kCloud, 13, 8);
    disc_at(box, 10, kCloud, 19, 11);
    lv_obj_t* base = make_rect(box);
    lv_obj_set_style_bg_color(base, lv_color_hex(kCloud), 0);
    lv_obj_set_style_radius(base, 3, 0);
    lv_obj_set_size(base, 16, 6);
    lv_obj_set_pos(base, 5, 10);
}

void thermometer_icon(lv_obj_t* box) {
    constexpr uint32_t kRed = 0xFF7A6B;
    lv_obj_t* tube = make_rect(box);
    lv_obj_set_size(tube, 6, 14);
    lv_obj_set_pos(tube, 10, 0);
    lv_obj_set_style_radius(tube, 3, 0);
    lv_obj_set_style_bg_opa(tube, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(tube, 1, 0);
    lv_obj_set_style_border_color(tube, lv_color_hex(kColorMuted), 0);
    lv_obj_t* mercury = make_rect(box);
    lv_obj_set_style_bg_color(mercury, lv_color_hex(kRed), 0);
    lv_obj_set_size(mercury, 2, 9);
    lv_obj_set_pos(mercury, 12, 5);
    disc_at(box, 9, kRed, 13, 13);
}

void rain_icon(lv_obj_t* box) {
    // A drop: a disc with a square turned 45 degrees on top for its point.
    constexpr uint32_t kBlue = 0x5AB4FF;
    lv_obj_t* point = make_rect(box);
    lv_obj_set_style_bg_color(point, lv_color_hex(kBlue), 0);
    lv_obj_set_size(point, 8, 8);
    lv_obj_set_pos(point, 9, 4);
    lv_obj_set_style_transform_pivot_x(point, 4, 0);
    lv_obj_set_style_transform_pivot_y(point, 4, 0);
    lv_obj_set_style_transform_rotation(point, 450, 0);  // Tenths of a degree.
    disc_at(box, 12, kBlue, 13, 11);
}

void wind_icon(lv_obj_t* box) {
    static const lv_point_precise_t kGusts[][2] = {
        {{2, 3}, {20, 3}}, {{6, 9}, {24, 9}}, {{2, 15}, {16, 15}}};
    for (const auto& gust : kGusts) {
        stroke(box, gust, 2, 0xB8C4D4);
    }
}

void create_weather() {
    WeatherWidgets& w = g_weather;
    w.screen = make_screen(kColorBackground);
    w.title = make_label(w.screen, &mad_font_14, kContentWidth, kColorMuted);
    lv_obj_align(w.title, LV_ALIGN_TOP_MID, 0, 8);

    static const char* const kUnits[kColumns] = {"", "%",
                                                 "\xC2\xB0"
                                                 "C",
                                                 "%", "km/h"};
    cloud_icon(icon_box(w.screen, kClouds));
    thermometer_icon(icon_box(w.screen, kTemp));
    rain_icon(icon_box(w.screen, kRain));
    wind_icon(icon_box(w.screen, kWind));
    for (int c = 0; c < kColumns; ++c) {
        lv_obj_t* unit = make_label(w.screen, &mad_font_14, kColumnWidth[c], kColorMuted);
        lv_obj_set_pos(unit, kColumnX[c], kUnitTop);
        lv_label_set_text(unit, kUnits[c]);
    }
    for (std::size_t r = 0; r < kWeatherRows; ++r) {
        const int32_t y = kWeatherRowTop + static_cast<int32_t>(r) * kWeatherRowHeight;
        for (int c = 0; c < kColumns; ++c) {
            w.cells[r][c] = make_label(w.screen, &mad_font_14, kColumnWidth[c], kColorText);
            lv_obj_set_pos(w.cells[r][c], kColumnX[c], y);
        }
        lv_obj_set_style_text_align(w.cells[r][kHour], LV_TEXT_ALIGN_LEFT, 0);
    }
    w.legend_dot = make_disc(w.screen, 8, kColorWarning);
    w.legend = make_left_label(w.screen, &mad_font_14, kContentWidth - 16, kColorMuted);
    lv_obj_set_pos(w.legend, kMargin + 16, kLegendTop);
    lv_obj_set_pos(w.legend_dot, kMargin + 2, kLegendTop + 5);
}

// --- Next nights ------------------------------------------------------------------------------

constexpr std::size_t kNightSlots = 6;
constexpr int32_t kNightSlot = 37;  // 6 x 37 = 222 px.
constexpr int32_t kNightBarWidth = 20;
constexpr int32_t kNightBarsTop = 96;
constexpr int32_t kNightBarsHeight = 78;
constexpr int32_t kNightMoonSize = 10;
constexpr int32_t kNightMoonTop = kNightBarsTop + kNightBarsHeight + 6;
constexpr int32_t kNightDayTop = kNightMoonTop + kNightMoonSize + 4;

struct NightsWidgets {
    lv_obj_t* screen = nullptr;
    lv_obj_t* title = nullptr;
    lv_obj_t* next_label = nullptr;
    lv_obj_t* next_day = nullptr;
    lv_obj_t* next_detail = nullptr;
    lv_obj_t* none = nullptr;  // In place of the three next_* lines, without a dark night.
    lv_obj_t* bars[kNightSlots] = {};
    lv_obj_t* moons[kNightSlots] = {};
    lv_obj_t* weekdays[kNightSlots] = {};
    lv_obj_t* dates[kNightSlots] = {};
};

NightsWidgets g_nights;

int32_t night_slot_x(std::size_t i) {
    return (kWidth - static_cast<int32_t>(kNightSlots) * kNightSlot) / 2 +
           static_cast<int32_t>(i) * kNightSlot;
}

void create_nights() {
    NightsWidgets& n = g_nights;
    n.screen = make_screen(kColorBackground);
    n.title = make_label(n.screen, &mad_font_14, kContentWidth, kColorMuted);
    lv_obj_align(n.title, LV_ALIGN_TOP_MID, 0, 8);
    n.next_label = make_label(n.screen, &mad_font_14, kContentWidth, kColorMuted);
    lv_obj_align(n.next_label, LV_ALIGN_TOP_MID, 0, 28);
    n.next_day = make_label(n.screen, &mad_font_20, kContentWidth, kColorText);
    lv_obj_align(n.next_day, LV_ALIGN_TOP_MID, 0, 46);
    n.next_detail = make_label(n.screen, &mad_font_14, kContentWidth, kColorMuted);
    lv_obj_align(n.next_detail, LV_ALIGN_TOP_MID, 0, 72);
    // Wrapped on two lines: most translations are too long for one.
    n.none = make_label(n.screen, &mad_font_20, kContentWidth, kColorText);
    lv_label_set_long_mode(n.none, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_height(n.none, LV_SIZE_CONTENT);
    lv_obj_align(n.none, LV_ALIGN_TOP_MID, 0, 36);
    for (std::size_t i = 0; i < kNightSlots; ++i) {
        const int32_t x = night_slot_x(i);
        n.bars[i] = make_rect(n.screen);
        lv_obj_set_style_radius(n.bars[i], 3, 0);
        lv_obj_set_width(n.bars[i], kNightBarWidth);
        lv_obj_set_x(n.bars[i], x + (kNightSlot - kNightBarWidth) / 2);
        n.moons[i] = make_disc(n.screen, kNightMoonSize, kColorMoon);
        lv_obj_set_pos(n.moons[i], x + (kNightSlot - kNightMoonSize) / 2, kNightMoonTop);
        n.weekdays[i] = make_label(n.screen, &mad_font_14, kNightSlot, kColorMuted);
        lv_obj_set_pos(n.weekdays[i], x, kNightDayTop);
        n.dates[i] = make_label(n.screen, &mad_font_14, kNightSlot, kColorText);
        lv_obj_set_pos(n.dates[i], x, kNightDayTop + 17);
    }
}

// --- Moon -------------------------------------------------------------------------------------

constexpr int32_t kMoonSize = kMoonTextureSize;
constexpr int32_t kMoonTop = 30;
constexpr int32_t kNextTop = 182;
constexpr int32_t kNextLine = 18;
constexpr int32_t kNextWidth = kContentWidth / 2;
constexpr float kMoonShadow = 0.7F;  // How much the dark side is darkened, as on MyAstroBoard.

struct MoonWidgets {
    lv_obj_t* screen = nullptr;
    lv_obj_t* title = nullptr;
    lv_obj_t* canvas = nullptr;  // The Moon at its phase.
    lv_obj_t* phase = nullptr;
    lv_obj_t* rise_set = nullptr;
    lv_obj_t* names[2] = {};  // The next new and full Moons, a column each.
    lv_obj_t* days[2] = {};
    lv_obj_t* countdowns[2] = {};
};

MoonWidgets g_moon;

void create_moon() {
    MoonWidgets& m = g_moon;
    m.screen = make_screen(kColorBackground);
    m.title = make_label(m.screen, &mad_font_14, kContentWidth, kColorMuted);
    lv_obj_align(m.title, LV_ALIGN_TOP_MID, 0, 8);

    // The glow around the Moon, from a disc hidden behind it.
    lv_obj_t* glow = make_disc(m.screen, kMoonSize, kColorBackground);
    lv_obj_set_pos(glow, (kWidth - kMoonSize) / 2, kMoonTop);
    lv_obj_set_style_shadow_width(glow, 18, 0);
    lv_obj_set_style_shadow_color(glow, lv_color_hex(0x9098A8), 0);
    lv_obj_set_style_shadow_opa(glow, LV_OPA_40, 0);
    m.canvas = lv_canvas_create(m.screen);
    lv_obj_set_pos(m.canvas, (kWidth - kMoonSize) / 2, kMoonTop);
    lv_draw_buf_t* pixels =
        lv_draw_buf_create(kMoonSize, kMoonSize, LV_COLOR_FORMAT_ARGB8888, LV_STRIDE_AUTO);
    if (pixels != nullptr) {
        lv_canvas_set_draw_buf(m.canvas, pixels);
    }

    m.phase = make_label(m.screen, &mad_font_20, kContentWidth, kColorText);
    lv_obj_align(m.phase, LV_ALIGN_TOP_MID, 0, kMoonTop + kMoonSize + 10);
    m.rise_set = make_label(m.screen, &mad_font_14, kContentWidth, kColorMuted);
    lv_obj_align(m.rise_set, LV_ALIGN_TOP_MID, 0, kMoonTop + kMoonSize + 36);
    for (int i = 0; i < 2; ++i) {
        // Stacked: in French, the name, the day and the countdown do not fit on one line.
        const int32_t x = kMargin + i * kNextWidth;
        m.names[i] = make_label(m.screen, &mad_font_14, kNextWidth, kColorMuted);
        lv_obj_set_pos(m.names[i], x, kNextTop);
        m.days[i] = make_label(m.screen, &mad_font_14, kNextWidth, kColorText);
        lv_obj_set_pos(m.days[i], x, kNextTop + kNextLine);
        m.countdowns[i] = make_label(m.screen, &mad_font_14, kNextWidth, kColorText);
        lv_obj_set_pos(m.countdowns[i], x, kNextTop + 2 * kNextLine);
    }
}

// Draws the Moon's texture, its unlit part darkened. Without the direction, the place of the
// shadow would be a guess: the whole disc, dimmed to the phase.
void draw_moon(lv_obj_t* canvas, int phase_pct, std::optional<bool> waxing) {
    lv_draw_buf_t* pixels = lv_canvas_get_draw_buf(canvas);
    if (pixels == nullptr) {
        return;
    }
    constexpr float kPixel = 2.0F / kMoonSize;  // The disc has a radius of 1.
    const float dimmed = static_cast<float>(std::clamp(phase_pct, 0, 100)) / 100.0F;
    const uint8_t* texture = kMoonTexture;
    for (int32_t row = 0; row < kMoonSize; ++row) {
        auto* out = static_cast<lv_color32_t*>(lv_draw_buf_goto_xy(pixels, 0, row));
        const float y = (static_cast<float>(row) + 0.5F) * kPixel - 1.0F;
        for (int32_t column = 0; column < kMoonSize; ++column, texture += 3) {
            const float x = (static_cast<float>(column) + 0.5F) * kPixel - 1.0F;
            const float lit = waxing ? moon_lit(x, y, phase_pct, *waxing, kPixel) : dimmed;
            const float light = 1.0F - kMoonShadow * (1.0F - lit);
            out[column].red = static_cast<uint8_t>(static_cast<float>(texture[0]) * light);
            out[column].green = static_cast<uint8_t>(static_cast<float>(texture[1]) * light);
            out[column].blue = static_cast<uint8_t>(static_cast<float>(texture[2]) * light);
            out[column].alpha = static_cast<uint8_t>(255.0F * moon_disc_coverage(x, y, kPixel));
        }
    }
    lv_draw_buf_flush_cache(pixels, nullptr);
    lv_obj_invalidate(canvas);
}

}  // namespace

void forecast_screens_create(lv_event_cb_t on_input) {
    create_weather();
    create_nights();
    create_moon();
    for (lv_obj_t* screen : {g_weather.screen, g_nights.screen, g_moon.screen}) {
        lv_obj_add_event_cb(screen, on_input, LV_EVENT_ALL, nullptr);
    }
}

void weather_screen_update(const Summary& summary) {
    WeatherWidgets& w = g_weather;
    lv_label_set_text(w.title, summary.label("weather", "Next hours"));
    bool any_dew = false;
    for (std::size_t r = 0; r < kWeatherRows; ++r) {
        const bool present = r < summary.weather.size();
        for (lv_obj_t* cell : w.cells[r]) {
            lv_obj_set_hidden(cell, !present);
        }
        if (!present) {
            continue;
        }
        const WeatherHour& hour = summary.weather[r];
        const bool dew = dew_risk(hour);
        any_dew = any_dew || dew;
        lv_label_set_text(w.cells[r][kHour], hour_text(hour.t, summary.time_format).c_str());
        lv_obj_set_style_text_color(w.cells[r][kHour],
                                    lv_color_hex(hour.night ? kColorNightText : kColorText), 0);
        lv_label_set_text(w.cells[r][kClouds], format_number(hour.clouds_pct).c_str());
        const std::string temp = format_decimal(hour.temp_c, 1, summary.labels);
        lv_label_set_text(w.cells[r][kTemp], temp.c_str());
        lv_obj_set_style_text_color(w.cells[r][kTemp],
                                    lv_color_hex(dew ? kColorWarning : kColorText), 0);
        lv_label_set_text(w.cells[r][kRain], format_number(hour.precip_pct).c_str());
        const std::optional<int> wind =
            hour.wind_kmh ? std::optional<int>(static_cast<int>(*hour.wind_kmh + 0.5f))
                          : std::nullopt;
        lv_label_set_text(w.cells[r][kWind], format_number(wind).c_str());
    }
    // The legend explains the amber temperatures, when there are some.
    lv_obj_set_hidden(w.legend_dot, !any_dew);
    lv_obj_set_hidden(w.legend, !any_dew);
    lv_label_set_text(w.legend, summary.label("dew_risk", "Dew risk"));
}

void weather_screen_show() {
    show_screen(g_weather.screen);
}

void nights_screen_update(const Summary& summary, std::optional<int64_t> today) {
    NightsWidgets& n = g_nights;
    lv_label_set_text(n.title, summary.label("nights", "Next nights"));

    const std::optional<std::size_t> next = next_dark_night(summary.nights);
    for (lv_obj_t* line : {n.next_label, n.next_day, n.next_detail}) {
        lv_obj_set_hidden(line, !next);
    }
    lv_obj_set_hidden(n.none, next.has_value());
    if (next) {
        const DarkNight& night = summary.nights[*next];
        lv_label_set_text(n.next_label, summary.label("next_dark_night", "Next dark night"));
        const std::string day =
            night.day.day + "  " + format_in_days(today, night.day.date, summary);
        lv_label_set_text(n.next_day, day.c_str());
        std::string detail = fill_placeholder(summary.label("dark_hours", "{n} h dark"), "n",
                                              format_decimal(night.dark_h, 1, summary.labels));
        detail += std::string("  \xC2\xB7  ") + summary.label("moon", "Moon") + " " +
                  format_percent(night.moon_pct);
        lv_label_set_text(n.next_detail, detail.c_str());
    } else {
        lv_label_set_text(n.none, summary.label("no_dark_night", "No dark night ahead"));
    }

    for (std::size_t i = 0; i < kNightSlots; ++i) {
        const bool present = i < summary.nights.size();
        lv_obj_t* parts[] = {n.bars[i], n.moons[i], n.weekdays[i], n.dates[i]};
        for (lv_obj_t* part : parts) {
            lv_obj_set_hidden(part, !present);
        }
        if (!present) {
            continue;
        }
        const DarkNight& night = summary.nights[i];
        const int32_t height = night.dark_score
                                   ? std::max<int32_t>(3, std::clamp(*night.dark_score, 0, 100) *
                                                              kNightBarsHeight / 100)
                                   : 3;
        lv_obj_set_height(n.bars[i], height);
        lv_obj_set_y(n.bars[i], kNightBarsTop + kNightBarsHeight - height);
        lv_obj_set_style_bg_color(n.bars[i], verdict_color(verdict_of_score(night.dark_score)), 0);
        // The Moon as bright as it gets that night; none drawn when unknown.
        lv_obj_set_hidden(n.moons[i], !night.moon_pct);
        const int moon = std::clamp(night.moon_pct.value_or(0), 0, 100);
        lv_obj_set_style_bg_opa(n.moons[i], static_cast<lv_opa_t>(30 + moon * 225 / 100), 0);
        const auto parts_of_day = split_day(night.day.day);
        lv_label_set_text(n.weekdays[i], parts_of_day.first.c_str());
        lv_label_set_text(n.dates[i], parts_of_day.second.c_str());
        const bool highlighted = next && *next == i;
        lv_obj_set_style_text_color(n.dates[i],
                                    lv_color_hex(highlighted ? kColorWarning : kColorText), 0);
    }
}

void nights_screen_show() {
    show_screen(g_nights.screen);
}

void moon_screen_update(const Summary& summary, std::optional<int64_t> today) {
    MoonWidgets& m = g_moon;
    lv_label_set_text(m.title, summary.label("moon", "Moon"));

    draw_moon(m.canvas, summary.moon_phase_pct.value_or(0), summary.moon_waxing);

    std::string text = format_percent(summary.moon_phase_pct);
    if (summary.moon_waxing) {
        text += std::string("  \xC2\xB7  ") + (*summary.moon_waxing
                                                   ? summary.label("waxing", "Waxing")
                                                   : summary.label("waning", "Waning"));
    }
    lv_label_set_text(m.phase, text.c_str());
    const std::string rise_set = std::string(summary.label("rise", "Rise")) + " " +
                                 format_time(summary.night.moon_rise, summary.time_format) + "   " +
                                 summary.label("set", "Set") + " " +
                                 format_time(summary.night.moon_set, summary.time_format);
    lv_label_set_text(m.rise_set, rise_set.c_str());

    // The next new and full Moons, the soonest first.
    struct Next {
        const char* name;
        const std::optional<DayRef>* day;
    };
    Next rows[2] = {{summary.label("new_moon", "New Moon"), &summary.next_new_moon},
                    {summary.label("full_moon", "Full Moon"), &summary.next_full_moon}};
    if (summary.next_new_moon && summary.next_full_moon &&
        summary.next_full_moon->date < summary.next_new_moon->date) {
        std::swap(rows[0], rows[1]);
    }
    for (int i = 0; i < 2; ++i) {
        const std::optional<DayRef>& day = *rows[i].day;
        lv_obj_set_hidden(m.names[i], !day);
        lv_obj_set_hidden(m.days[i], !day);
        lv_obj_set_hidden(m.countdowns[i], !day);
        if (!day) {
            continue;
        }
        lv_label_set_text(m.names[i], rows[i].name);
        lv_label_set_text(m.days[i], day->day.c_str());
        lv_label_set_text(m.countdowns[i], format_in_days(today, day->date, summary).c_str());
    }
}

void moon_screen_show() {
    show_screen(g_moon.screen);
}

}  // namespace mad
