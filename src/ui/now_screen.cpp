// MyAstroDisplay - the "Now" screen.
//
// 240x240 layout, top to bottom: the "Now" label and the location name, the score, the verdict,
// then two columns (clouds, Moon illumination). The whole background takes the verdict's colour.
#include "now_screen.h"

#include <lvgl.h>

#include <string>

#include "fonts.h"
#include "format.h"

namespace mad {
namespace {

struct Widgets {
    lv_obj_t* screen = nullptr;
    lv_obj_t* title = nullptr;
    lv_obj_t* location = nullptr;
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
                                problem ? lv_color_hex(0xFFD27A) : lv_color_white(), 0);
}

constexpr int32_t kMargin = 8;
constexpr int32_t kColumnWidth = 112;

lv_color_t verdict_color(Verdict verdict) {
    switch (verdict) {
        case Verdict::Go:
            return lv_color_hex(0x1E7B34);
        case Verdict::Bof:
            return lv_color_hex(0xB86E00);
        case Verdict::NoGo:
            return lv_color_hex(0xA12424);
        case Verdict::Unknown:
            break;
    }
    return lv_color_hex(0x3B4048);
}

lv_obj_t* make_label(lv_obj_t* parent, const lv_font_t* font, int32_t width) {
    lv_obj_t* label = lv_label_create(parent);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_width(label, width);
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOTS);
    lv_label_set_text(label, kUnknownValue);
    return label;
}

}  // namespace

lv_obj_t* now_screen_create() {
    lv_obj_t* screen = lv_obj_create(nullptr);
    g_widgets.screen = screen;
    lv_obj_set_scrollable(screen, false);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(screen, verdict_color(Verdict::Unknown), 0);

    const int32_t full_width = lv_display_get_horizontal_resolution(nullptr) - 2 * kMargin;
    Widgets& w = g_widgets;

    w.title = make_label(screen, &mad_font_14, full_width);
    lv_obj_set_style_text_opa(w.title, LV_OPA_80, 0);
    lv_obj_align(w.title, LV_ALIGN_TOP_MID, 0, 8);

    w.location = make_label(screen, &mad_font_20, full_width);
    lv_obj_align(w.location, LV_ALIGN_TOP_MID, 0, 26);

    w.score = make_label(screen, &mad_font_score, full_width);
    lv_obj_align(w.score, LV_ALIGN_CENTER, 0, -14);

    w.verdict = make_label(screen, &mad_font_32, full_width);
    lv_obj_align(w.verdict, LV_ALIGN_CENTER, 0, 52);

    w.clouds_label = make_label(screen, &mad_font_14, kColumnWidth);
    lv_obj_set_style_text_opa(w.clouds_label, LV_OPA_80, 0);
    lv_obj_align(w.clouds_label, LV_ALIGN_BOTTOM_LEFT, kMargin, -30);
    w.clouds_value = make_label(screen, &mad_font_20, kColumnWidth);
    lv_obj_align(w.clouds_value, LV_ALIGN_BOTTOM_LEFT, kMargin, -6);

    w.moon_label = make_label(screen, &mad_font_14, kColumnWidth);
    lv_obj_set_style_text_opa(w.moon_label, LV_OPA_80, 0);
    lv_obj_align(w.moon_label, LV_ALIGN_BOTTOM_RIGHT, -kMargin, -30);
    w.moon_value = make_label(screen, &mad_font_20, kColumnWidth);
    lv_obj_align(w.moon_value, LV_ALIGN_BOTTOM_RIGHT, -kMargin, -6);
    show_title();
    return screen;
}

void now_screen_show() {
    if (lv_screen_active() != g_widgets.screen) {
        lv_screen_load(g_widgets.screen);
    }
}

void now_screen_set_problem(const char* problem) {
    g_problem_text = problem != nullptr ? problem : "";
    show_title();
}

void now_screen_update(const Summary& summary) {
    const Widgets& w = g_widgets;
    const Verdict verdict = summary.now.verdict;

    lv_obj_set_style_bg_color(w.screen, verdict_color(verdict), 0);

    g_title_text = summary.label("now", "Now");
    show_title();
    lv_label_set_text(
        w.location, summary.location.name.empty() ? kUnknownValue : summary.location.name.c_str());
    lv_label_set_text(w.score, format_number(summary.now.score).c_str());
    lv_label_set_text(w.verdict,
                      summary.label(verdict_label_key(verdict), verdict_fallback(verdict)));
    lv_label_set_text(w.clouds_label, summary.label("clouds", "Clouds"));
    lv_label_set_text(w.clouds_value, format_percent(summary.now.clouds_pct).c_str());
    lv_label_set_text(w.moon_label, summary.label("moon", "Moon"));
    lv_label_set_text(w.moon_value, format_percent(summary.moon_phase_pct).c_str());
}

}  // namespace mad
