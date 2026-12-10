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
    // The verdict colour, as a full-size child: lv_screen_load() deletes the animations of the
    // screen object itself, which would cut a fade short.
    lv_obj_t* background = nullptr;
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
lv_color_t g_bg_from;  // The background colour transition: from, to.
lv_color_t g_bg_to;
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

void bg_mix_exec(void* var, int32_t v) {
    lv_obj_set_style_bg_color(static_cast<lv_obj_t*>(var),
                              lv_color_mix(g_bg_to, g_bg_from, static_cast<uint8_t>(v)), 0);
}

// The verdict colour changes gradually, not at once.
void fade_background(lv_color_t to) {
    if (lv_color_eq(to, g_bg_to)) {
        return;
    }
    g_bg_from = lv_obj_get_style_bg_color(g_widgets.background, LV_PART_MAIN);
    g_bg_to = to;
    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, g_widgets.background);
    lv_anim_set_exec_cb(&anim, bg_mix_exec);
    lv_anim_set_values(&anim, 0, 255);
    lv_anim_set_duration(&anim, 700);
    lv_anim_set_path_cb(&anim, lv_anim_path_ease_in_out);
    lv_anim_start(&anim);
}

void scale_exec(void* var, int32_t v) {
    lv_obj_set_style_transform_scale(static_cast<lv_obj_t*>(var), v, 0);
}

}  // namespace

lv_obj_t* now_screen_create() {
    lv_obj_t* screen = make_screen(kColorBackground);
    g_widgets.screen = screen;
    g_bg_from = g_bg_to = verdict_color(Verdict::Unknown);
    g_widgets.background = lv_obj_create(screen);
    lv_obj_remove_style_all(g_widgets.background);
    lv_obj_set_size(g_widgets.background, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_opa(g_widgets.background, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(g_widgets.background, g_bg_to, 0);
    lv_obj_set_clickable(g_widgets.background, false);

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
    // Scaled around its centre when it pulses.
    lv_obj_set_style_transform_pivot_x(w.verdict, full_width / 2, 0);
    lv_obj_set_style_transform_pivot_y(w.verdict, lv_font_get_line_height(&mad_font_32) / 2, 0);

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

void now_screen_pulse_verdict() {
    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, g_widgets.verdict);
    lv_anim_set_exec_cb(&anim, scale_exec);
    lv_anim_set_values(&anim, LV_SCALE_NONE, LV_SCALE_NONE * 13 / 10);
    lv_anim_set_duration(&anim, 350);
    lv_anim_set_reverse_duration(&anim, 350);
    lv_anim_set_repeat_count(&anim, 3);
    lv_anim_set_path_cb(&anim, lv_anim_path_ease_in_out);
    lv_anim_start(&anim);
}

void now_screen_update(const Summary& summary, std::size_t location_index) {
    const Widgets& w = g_widgets;
    const bool rotating = summary.rotation.size() >= 2 && location_index < summary.rotation.size();
    const Location& location =
        rotating ? summary.rotation[location_index].location : summary.location;
    const NowConditions& now = rotating ? summary.rotation[location_index].now : summary.now;

    fade_background(verdict_color(now.verdict));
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
