// MyAstroDisplay - the "Now" screen.
//
// 240x240 layout, top to bottom: the "Now" label and the location name, one dot per location in
// rotation mode, the score, the verdict, then two columns (clouds, Moon illumination). The whole
// background takes the verdict's colour.
#include "now_screen.h"

#include <lvgl.h>

#include <string>

#include "fonts.h"
#include "format.h"
#include "ui_style.h"

namespace mad {
namespace {

constexpr int32_t kMargin = 8;
constexpr int32_t kColumnWidth = 112;
constexpr int32_t kDotSize = 6;
constexpr int32_t kDotGap = 6;
constexpr std::size_t kMaxDots = 4;

struct Widgets {
    lv_obj_t* screen = nullptr;
    lv_obj_t* title = nullptr;
    lv_obj_t* location = nullptr;
    lv_obj_t* dots[kMaxDots] = {};
    lv_obj_t* score = nullptr;
    lv_obj_t* verdict = nullptr;
    lv_obj_t* clouds_label = nullptr;
    lv_obj_t* clouds_value = nullptr;
    lv_obj_t* moon_label = nullptr;
    lv_obj_t* moon_value = nullptr;
};

Widgets g_widgets;
std::string g_title_text = "Now";
std::string g_problem_text;

void show_title() {
    const bool problem = !g_problem_text.empty();
    lv_label_set_text(g_widgets.title, problem ? g_problem_text.c_str() : g_title_text.c_str());
    lv_obj_set_style_text_color(g_widgets.title,
                                problem ? lv_color_hex(kColorWarning) : lv_color_white(), 0);
}

// One dot per location, the shown one solid.
void show_dots(std::size_t count, std::size_t current) {
    const int32_t width = static_cast<int32_t>(count) * (kDotSize + kDotGap) - kDotGap;
    for (std::size_t i = 0; i < kMaxDots; ++i) {
        lv_obj_t* dot = g_widgets.dots[i];
        if (i >= count) {
            lv_obj_set_hidden(dot, true);
            continue;
        }
        lv_obj_set_hidden(dot, false);
        lv_obj_set_style_bg_opa(dot, i == current ? LV_OPA_COVER : LV_OPA_40, 0);
        lv_obj_align(dot, LV_ALIGN_TOP_MID,
                     -width / 2 + static_cast<int32_t>(i) * (kDotSize + kDotGap) + kDotSize / 2,
                     54);
    }
}

}  // namespace

lv_obj_t* now_screen_create() {
    lv_obj_t* screen = make_screen(kColorBackground);
    g_widgets.screen = screen;
    lv_obj_set_style_bg_color(screen, verdict_color(Verdict::Unknown), 0);

    const int32_t full_width = lv_display_get_horizontal_resolution(nullptr) - 2 * kMargin;
    Widgets& w = g_widgets;

    w.title = make_label(screen, &mad_font_14, full_width, 0xFFFFFF);
    lv_obj_set_style_text_opa(w.title, LV_OPA_80, 0);
    lv_obj_align(w.title, LV_ALIGN_TOP_MID, 0, 8);

    w.location = make_label(screen, &mad_font_20, full_width, 0xFFFFFF);
    lv_obj_align(w.location, LV_ALIGN_TOP_MID, 0, 26);

    for (lv_obj_t*& dot : w.dots) {
        dot = lv_obj_create(screen);
        lv_obj_remove_style_all(dot);
        lv_obj_set_size(dot, kDotSize, kDotSize);
        lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(dot, lv_color_white(), 0);
        lv_obj_set_hidden(dot, true);
    }

    w.score = make_label(screen, &mad_font_score, full_width, 0xFFFFFF);
    lv_obj_align(w.score, LV_ALIGN_CENTER, 0, -10);

    w.verdict = make_label(screen, &mad_font_32, full_width, 0xFFFFFF);
    lv_obj_align(w.verdict, LV_ALIGN_CENTER, 0, 54);

    w.clouds_label = make_label(screen, &mad_font_14, kColumnWidth, 0xFFFFFF);
    lv_obj_set_style_text_opa(w.clouds_label, LV_OPA_80, 0);
    lv_obj_align(w.clouds_label, LV_ALIGN_BOTTOM_LEFT, kMargin, -30);
    w.clouds_value = make_label(screen, &mad_font_20, kColumnWidth, 0xFFFFFF);
    lv_obj_align(w.clouds_value, LV_ALIGN_BOTTOM_LEFT, kMargin, -6);

    w.moon_label = make_label(screen, &mad_font_14, kColumnWidth, 0xFFFFFF);
    lv_obj_set_style_text_opa(w.moon_label, LV_OPA_80, 0);
    lv_obj_align(w.moon_label, LV_ALIGN_BOTTOM_RIGHT, -kMargin, -30);
    w.moon_value = make_label(screen, &mad_font_20, kColumnWidth, 0xFFFFFF);
    lv_obj_align(w.moon_value, LV_ALIGN_BOTTOM_RIGHT, -kMargin, -6);
    show_title();
    return screen;
}

void now_screen_show() {
    show_screen(g_widgets.screen);
}

void now_screen_set_problem(const char* problem) {
    g_problem_text = problem != nullptr ? problem : "";
    show_title();
}

void now_screen_update(const Summary& summary, std::size_t location_index) {
    const Widgets& w = g_widgets;
    const bool rotating = summary.rotation.size() >= 2 && location_index < summary.rotation.size();
    const Location& location =
        rotating ? summary.rotation[location_index].location : summary.location;
    const NowConditions& now = rotating ? summary.rotation[location_index].now : summary.now;

    lv_obj_set_style_bg_color(w.screen, verdict_color(now.verdict), 0);
    g_title_text = summary.label("now", "Now");
    show_title();
    lv_label_set_text(w.location, location.name.empty() ? kUnknownValue : location.name.c_str());
    show_dots(rotating ? summary.rotation.size() : 0, location_index);
    lv_label_set_text(w.score, format_number(now.score).c_str());
    lv_label_set_text(w.verdict,
                      summary.label(verdict_label_key(now.verdict), verdict_fallback(now.verdict)));
    lv_label_set_text(w.clouds_label, summary.label("clouds", "Clouds"));
    lv_label_set_text(w.clouds_value, format_percent(now.clouds_pct).c_str());
    lv_label_set_text(w.moon_label, summary.label("moon", "Moon"));
    lv_label_set_text(w.moon_value, format_percent(summary.moon_phase_pct).c_str());
}

}  // namespace mad
