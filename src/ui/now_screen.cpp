// MyAstroDisplay - the "Now" screen.
//
// 240x240 layout, top to bottom: where the Sun is (day, a twilight, full night) and the location
// name, one dot per location in rotation mode, a ring filled to the score with the score and the
// verdict inside, then two columns (clouds, Moon illumination). The whole background takes the
// verdict's colour; behind the text, a sky shows the conditions: stars as clear as the
// transparency, clouds drifting as many as the cloud cover, under a glow from the horizon that
// follows the Sun's phase.
#include "now_screen.h"

#include <lvgl.h>

#include <algorithm>
#include <optional>
#include <string>

#include "fonts.h"
#include "format.h"
#include "sky_phase.h"
#include "ui_style.h"
#include "wall_clock.h"

namespace mad {
namespace {

constexpr int32_t kMargin = 8;
constexpr int32_t kColumnWidth = 112;
constexpr int32_t kDotSize = 6;
constexpr int32_t kDotGap = 6;
constexpr std::size_t kMaxDots = 4;
constexpr int32_t kRingSize = 132;
constexpr int32_t kRingWidth = 7;
constexpr int32_t kRingCentreY = 124;
constexpr int kMaxStars = 30;
constexpr int kMaxClouds = 5;
constexpr lv_opa_t kCloudOpa = 36;  // Faint: the text stays readable over them.

struct Widgets {
    lv_obj_t* screen = nullptr;
    // The verdict colour, as a full-size child: lv_screen_load() deletes the animations of the
    // screen object itself, which would cut a fade short.
    lv_obj_t* background = nullptr;
    lv_obj_t* glow = nullptr;  // The horizon, coloured by the Sun's phase.
    lv_obj_t* stars[kMaxStars] = {};
    lv_obj_t* clouds[kMaxClouds] = {};
    lv_obj_t* ring = nullptr;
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
int g_score_shown = -1;
// The shown location's night times and timezone, and its conditions, for the phase refresh.
Night g_night;
std::string g_tz_posix;
NowConditions g_now;
std::string g_phase_labels[6];               // Indexed by SkyPhase, from the last summary.
constexpr uint32_t kPhaseRefreshMs = 30000;  // The score the ring and the number show, -1 for none.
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
                     48);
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

void set_opa(void* obj, int32_t v) {
    lv_obj_set_style_opa(static_cast<lv_obj_t*>(obj), static_cast<lv_opa_t>(v), 0);
}

void set_x(void* obj, int32_t v) {
    lv_obj_set_x(static_cast<lv_obj_t*>(obj), v);
}

lv_obj_t* blob(lv_obj_t* parent, int32_t w, int32_t h, int32_t x, int32_t y, lv_opa_t opa) {
    lv_obj_t* obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_size(obj, w, h);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_style_radius(obj, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(obj, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(obj, opa, 0);
    lv_obj_set_clickable(obj, false);
    return obj;
}

void loop(lv_obj_t* obj, lv_anim_exec_xcb_t exec, int32_t from, int32_t to, uint32_t duration,
          uint32_t delay, bool reverse) {
    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, obj);
    lv_anim_set_exec_cb(&anim, exec);
    lv_anim_set_values(&anim, from, to);
    lv_anim_set_duration(&anim, duration);
    lv_anim_set_delay(&anim, delay);
    lv_anim_set_repeat_count(&anim, LV_ANIM_REPEAT_INFINITE);
    if (reverse) {
        lv_anim_set_reverse_duration(&anim, duration);
        lv_anim_set_path_cb(&anim, lv_anim_path_ease_in_out);
    }
    lv_anim_start(&anim);
}

// The sky: scattered twinkling stars and slow clouds, all hidden until a summary says how many.
void create_sky(lv_obj_t* screen) {
    uint32_t seed = 0x9E3779B9;  // A small LCG: the same sky on every start.
    const auto next = [&seed](uint32_t range) {
        seed = seed * 1664525U + 1013904223U;
        return static_cast<int32_t>((seed >> 8) % range);
    };
    for (lv_obj_t*& star : g_widgets.stars) {
        const int32_t size = 1 + next(2);
        star = blob(screen, size, size, next(240), next(240), LV_OPA_COVER);
        lv_obj_set_hidden(star, true);
        loop(star, set_opa, 40, 230, 900 + static_cast<uint32_t>(next(1800)),
             static_cast<uint32_t>(next(1500)), true);
    }
    // A cloud is a wide soft ellipse with a puff on top, drifting left to right across the screen.
    for (int i = 0; i < kMaxClouds; ++i) {
        lv_obj_t* cloud = lv_obj_create(screen);
        lv_obj_remove_style_all(cloud);
        lv_obj_set_size(cloud, 110, 44);
        lv_obj_set_y(cloud, 60 + i * 31 % 140);
        lv_obj_set_clickable(cloud, false);
        blob(cloud, 110, 26, 0, 18, kCloudOpa);
        blob(cloud, 56, 34, 26 + (i % 2) * 18, 4, kCloudOpa);
        lv_obj_set_hidden(cloud, true);
        // 40 to 60 s for a crossing, staggered so they never move as one.
        const uint32_t duration = 40000 + static_cast<uint32_t>(i) * 5000;
        loop(cloud, set_x, -120, 250, duration, 0, false);
        lv_anim_t* anim = lv_anim_get(cloud, set_x);
        if (anim != nullptr) {
            anim->act_time = static_cast<int32_t>(duration * static_cast<uint32_t>(i) / kMaxClouds);
        }
        g_widgets.clouds[i] = cloud;
    }
}

// How much sky shows: the stars from the transparency (or the clear part of the sky), fewer in
// twilight and none by day; the clouds from the cover. Unknown conditions draw neither.
void show_sky(const NowConditions& now, SkyPhase phase) {
    int stars = 0;
    if (now.transparency) {
        stars = static_cast<int>(*now.transparency * kMaxStars / 100.0F);
    } else if (now.clouds_pct) {
        stars = (100 - *now.clouds_pct) * kMaxStars / 100;
    }
    switch (phase) {
        case SkyPhase::Day:
            stars = 0;
            break;
        case SkyPhase::Civil:
            stars /= 6;
            break;
        case SkyPhase::Nautical:
            stars /= 2;
            break;
        case SkyPhase::Astro:
            stars = stars * 3 / 4;
            break;
        case SkyPhase::Night:
        case SkyPhase::Unknown:
            break;
    }
    const int clouds = now.clouds_pct ? (*now.clouds_pct * kMaxClouds + 50) / 100 : 0;
    for (int i = 0; i < kMaxStars; ++i) {
        lv_obj_set_hidden(g_widgets.stars[i], i >= stars);
    }
    for (int i = 0; i < kMaxClouds; ++i) {
        lv_obj_set_hidden(g_widgets.clouds[i], i >= clouds);
    }

    // The horizon: sky blue by day, the warm glow of civil twilight, then deeper blues.
    struct Glow {
        uint32_t color;
        lv_opa_t opa;
    };
    Glow glow = {0, LV_OPA_TRANSP};
    switch (phase) {
        case SkyPhase::Day:
            glow = {0x6EC3FF, LV_OPA_30};
            break;
        case SkyPhase::Civil:
            glow = {0xFF8A3D, LV_OPA_60};
            break;
        case SkyPhase::Nautical:
            glow = {0x3F5FD0, LV_OPA_50};
            break;
        case SkyPhase::Astro:
            glow = {0x2A3480, LV_OPA_40};
            break;
        case SkyPhase::Night:
        case SkyPhase::Unknown:
            break;
    }
    lv_obj_set_style_bg_grad_color(g_widgets.glow, lv_color_hex(glow.color), 0);
    lv_obj_set_style_bg_grad_opa(g_widgets.glow, glow.opa, 0);
}

SkyPhase current_phase() {
    return sky_phase(g_night, clock_local_minutes_in(g_tz_posix));
}

void show_phase() {
    const SkyPhase phase = current_phase();
    const std::string& label = g_phase_labels[static_cast<int>(phase)];
    g_title_text = phase == SkyPhase::Unknown || label.empty() ? g_phase_labels[0] : label;
    show_title();
    show_sky(g_now, phase);
}

// The phase moves on with the clock, between two summaries.
void refresh_phase(lv_timer_t*) {
    show_phase();
}

void score_exec(void* var, int32_t v) {
    lv_arc_set_value(static_cast<lv_obj_t*>(var), static_cast<int16_t>(v));
    lv_label_set_text_fmt(g_widgets.score, "%d", static_cast<int>(v));
    g_score_shown = static_cast<int>(v);
}

// The ring fills, and the number counts, from the score shown to the new one.
void show_score(std::optional<int> score) {
    lv_anim_delete(g_widgets.ring, score_exec);
    if (!score) {
        g_score_shown = -1;
        lv_arc_set_value(g_widgets.ring, 0);
        lv_label_set_text(g_widgets.score, kUnknownValue);
        return;
    }
    const int target = std::clamp(*score, 0, 100);
    if (target == g_score_shown) {
        return;
    }
    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, g_widgets.ring);
    lv_anim_set_exec_cb(&anim, score_exec);
    lv_anim_set_values(&anim, g_score_shown < 0 ? 0 : g_score_shown, target);
    lv_anim_set_duration(&anim, 900);
    lv_anim_set_path_cb(&anim, lv_anim_path_ease_out);
    lv_anim_start(&anim);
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
    // The glow: a full-screen gradient, clear at the top, coloured at the horizon.
    g_widgets.glow = lv_obj_create(screen);
    lv_obj_remove_style_all(g_widgets.glow);
    lv_obj_set_size(g_widgets.glow, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_opa(g_widgets.glow, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_main_opa(g_widgets.glow, LV_OPA_TRANSP, 0);
    lv_obj_set_style_bg_grad_opa(g_widgets.glow, LV_OPA_TRANSP, 0);
    lv_obj_set_style_bg_grad_dir(g_widgets.glow, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_main_stop(g_widgets.glow, 90, 0);
    lv_obj_set_clickable(g_widgets.glow, false);
    create_sky(screen);
    g_phase_labels[0] = g_title_text;
    lv_timer_create(refresh_phase, kPhaseRefreshMs, nullptr);

    const int32_t full_width = lv_display_get_horizontal_resolution(nullptr) - 2 * kMargin;
    Widgets& w = g_widgets;

    w.title = make_label(screen, &mad_font_14, full_width, 0xFFFFFF);
    lv_obj_set_style_text_opa(w.title, LV_OPA_80, 0);
    // A problem ("MyAstroDisplay is disabled on this server") is read in full, not cut.
    lv_label_set_long_mode(w.title, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
    lv_obj_align(w.title, LV_ALIGN_TOP_MID, 0, 8);

    w.location = make_label(screen, &mad_font_20, full_width, 0xFFFFFF);
    lv_obj_align(w.location, LV_ALIGN_TOP_MID, 0, 22);

    for (lv_obj_t*& dot : w.dots) {
        dot = lv_obj_create(screen);
        lv_obj_remove_style_all(dot);
        lv_obj_set_size(dot, kDotSize, kDotSize);
        lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(dot, lv_color_white(), 0);
        lv_obj_set_hidden(dot, true);
    }

    // The ring: a faint full track, and the arc of the score from the top, clockwise.
    w.ring = lv_arc_create(screen);
    lv_obj_set_size(w.ring, kRingSize, kRingSize);
    lv_obj_align(w.ring, LV_ALIGN_TOP_MID, 0, kRingCentreY - kRingSize / 2);
    lv_obj_remove_style(w.ring, nullptr, LV_PART_KNOB);
    lv_obj_set_clickable(w.ring, false);
    lv_arc_set_rotation(w.ring, 270);
    lv_arc_set_bg_angles(w.ring, 0, 360);
    lv_arc_set_range(w.ring, 0, 100);
    lv_arc_set_value(w.ring, 0);
    lv_obj_set_style_arc_width(w.ring, kRingWidth, LV_PART_MAIN);
    lv_obj_set_style_arc_color(w.ring, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_arc_opa(w.ring, LV_OPA_20, LV_PART_MAIN);
    lv_obj_set_style_arc_width(w.ring, kRingWidth, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(w.ring, lv_color_white(), LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(w.ring, true, LV_PART_INDICATOR);

    const int32_t inner_width = kRingSize - 2 * kRingWidth - 8;
    w.score = make_label(screen, &mad_font_score, inner_width, 0xFFFFFF);
    lv_obj_align(w.score, LV_ALIGN_TOP_MID, 0,
                 kRingCentreY - 12 - lv_font_get_line_height(&mad_font_score) / 2);

    w.verdict = make_label(screen, &mad_font_20, inner_width - 16, 0xFFFFFF);
    lv_obj_align(w.verdict, LV_ALIGN_TOP_MID, 0, kRingCentreY + 22);
    // Scaled around its centre when it pulses.
    lv_obj_set_style_transform_pivot_x(w.verdict, (inner_width - 16) / 2, 0);
    lv_obj_set_style_transform_pivot_y(w.verdict, lv_font_get_line_height(&mad_font_20) / 2, 0);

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
    g_phase_labels[0] = summary.label("now", "Now");  // While the phase is unknown.
    for (int i = 1; i < 6; ++i) {
        const auto phase = static_cast<SkyPhase>(i);
        g_phase_labels[i] = summary.label(sky_phase_label_key(phase), sky_phase_fallback(phase));
    }
    lv_label_set_text(w.location, location.name.empty() ? kUnknownValue : location.name.c_str());
    show_dots(rotating ? summary.rotation.size() : 0, location_index);
    show_score(now.score);
    g_night = rotating ? summary.rotation[location_index].night : summary.night;
    g_tz_posix = location.tz_posix;
    g_now = now;
    show_phase();
    lv_label_set_text(w.verdict,
                      summary.label(verdict_label_key(now.verdict), verdict_fallback(now.verdict)));
    lv_label_set_text(w.clouds_label, summary.label("clouds", "Clouds"));
    lv_label_set_text(w.clouds_value, format_percent(now.clouds_pct).c_str());
    lv_label_set_text(w.moon_label, summary.label("moon", "Moon"));
    lv_label_set_text(w.moon_value, format_percent(summary.moon_phase_pct).c_str());
}

}  // namespace mad
