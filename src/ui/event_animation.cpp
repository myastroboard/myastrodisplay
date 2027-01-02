// MyAstroDisplay - the event animations.
//
// The overlay lives on LVGL's top layer, above every screen. The stage is the upper 150 px; the
// title and the moment sit below it. Deleting the overlay deletes its children, and LVGL stops
// the animations of deleted objects.
#include "event_animation.h"

#include <lvgl.h>

#include <algorithm>
#include <cstdint>

#include "fonts.h"
#include "moon_canvas.h"
#include "planet_images.h"
#include "ui_style.h"

namespace mad {
namespace {

constexpr int32_t kSize = 240;
constexpr int32_t kStageHeight = 150;
constexpr uint32_t kNightSky = 0x05070C;
constexpr int kStars = 22;

lv_obj_t* g_overlay = nullptr;
lv_obj_t* g_moment = nullptr;  // The moment line, updated while the overlay stays.

// --- Shapes and motions -----------------------------------------------------------------------

lv_obj_t* shape(lv_obj_t* parent, int32_t w, int32_t h, uint32_t color, bool round = true) {
    lv_obj_t* obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_size(obj, w, h);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(obj, lv_color_hex(color), 0);
    if (round) {
        lv_obj_set_style_radius(obj, LV_RADIUS_CIRCLE, 0);
    }
    lv_obj_set_clickable(obj, false);
    return obj;
}

lv_obj_t* disc(lv_obj_t* parent, int32_t size, uint32_t color, int32_t x, int32_t y) {
    lv_obj_t* obj = shape(parent, size, size, color);
    lv_obj_set_pos(obj, x - size / 2, y - size / 2);
    return obj;
}

void glow(lv_obj_t* obj, uint32_t color, int32_t width) {
    lv_obj_set_style_shadow_width(obj, width, 0);
    lv_obj_set_style_shadow_color(obj, lv_color_hex(color), 0);
    lv_obj_set_style_shadow_opa(obj, LV_OPA_70, 0);
}

// A picture with a glow behind it, in a transparent box that moves as one. The glow fits in the
// box, so that nothing is left behind when it moves.
struct Body {
    lv_obj_t* box;
    lv_obj_t* halo;
    int32_t half;  // Half the side of the box.
};

// Centred on x, y; the picture is for the caller to add, centred in the box. globe is the diameter
// the glow starts from.
Body make_body(lv_obj_t* stage, int32_t picture, int32_t globe, uint32_t color, int32_t width,
               int32_t x, int32_t y) {
    Body body;
    // LVGL spreads half the shadow's width outwards.
    body.half = (std::max(picture, globe + width) + 3) / 2;
    body.box = lv_obj_create(stage);
    lv_obj_remove_style_all(body.box);
    lv_obj_set_size(body.box, 2 * body.half, 2 * body.half);
    lv_obj_set_pos(body.box, x - body.half, y - body.half);
    lv_obj_set_clickable(body.box, false);
    // A little smaller than the picture: its edge must not show around it.
    const int32_t size = (globe - 2) / 2 * 2;
    body.halo = disc(body.box, size, kNightSky, body.half, body.half);
    glow(body.halo, color, width);
    return body;
}

Body make_planet(lv_obj_t* stage, const PlanetImage& planet, int32_t glow_width, int32_t x,
                 int32_t y) {
    const int32_t picture = std::max<int32_t>(planet.image.header.w, planet.image.header.h);
    const Body body = make_body(stage, picture, planet.globe, planet.color, glow_width, x, y);
    lv_obj_t* image = lv_image_create(body.box);
    lv_image_set_src(image, &planet.image);
    lv_obj_center(image);
    return body;
}

// The full Moon; canvas, if asked for, to draw it again at another phase.
Body make_moon(lv_obj_t* stage, uint32_t color, int32_t glow_width, int32_t x, int32_t y,
               lv_obj_t** canvas = nullptr) {
    const Body body = make_body(stage, kMoonCanvasSize, kMoonCanvasSize, color, glow_width, x, y);
    lv_obj_t* moon = moon_canvas_create(body.box);
    lv_obj_center(moon);
    moon_canvas_draw(moon, 100, true);
    if (canvas != nullptr) {
        *canvas = moon;
    }
    return body;
}

// A bright star, or a planet the firmware has no picture of.
lv_obj_t* make_star(lv_obj_t* stage, int32_t x, int32_t y) {
    lv_obj_t* star = disc(stage, 8, 0xFFF4D6, x, y);
    glow(star, 0xFFE2A0, 10);
    return star;
}

struct Motion {
    lv_anim_exec_xcb_t exec;
    int32_t from;
    int32_t to;
    uint32_t duration;
    uint32_t delay = 0;
    bool reverse = false;
    uint32_t repeat_delay = 0;
};

void animate(lv_obj_t* obj, const Motion& motion) {
    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, obj);
    lv_anim_set_exec_cb(&anim, motion.exec);
    lv_anim_set_values(&anim, motion.from, motion.to);
    lv_anim_set_duration(&anim, motion.duration);
    lv_anim_set_delay(&anim, motion.delay);
    lv_anim_set_repeat_count(&anim, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_repeat_delay(&anim, motion.repeat_delay);
    if (motion.reverse) {
        lv_anim_set_reverse_duration(&anim, motion.duration);
    }
    lv_anim_set_path_cb(&anim, lv_anim_path_ease_in_out);
    lv_anim_start(&anim);
}

void set_x(void* obj, int32_t v) {
    lv_obj_set_x(static_cast<lv_obj_t*>(obj), v);
}
void set_y(void* obj, int32_t v) {
    lv_obj_set_y(static_cast<lv_obj_t*>(obj), v);
}
void set_opa(void* obj, int32_t v) {
    lv_obj_set_style_opa(static_cast<lv_obj_t*>(obj), static_cast<lv_opa_t>(v), 0);
}

// A pass over the sky: x across the stage, y on a parabola peaking at 30 px in the middle.
void arc_exec(void* var, int32_t x) {
    auto* obj = static_cast<lv_obj_t*>(var);
    const int32_t dx = x - kSize / 2;
    const int32_t y = 30 + dx * dx / 180;
    lv_obj_set_pos(obj, x - lv_obj_get_width(obj) / 2, y - lv_obj_get_height(obj) / 2);
}

void set_glow(void* obj, int32_t v) {
    lv_obj_set_style_shadow_opa(static_cast<lv_obj_t*>(obj), static_cast<lv_opa_t>(v), 0);
}

// Lunar eclipse: from the grey of the full Moon (0) to the copper of totality (255).
void blood_moon_exec(void* var, int32_t v) {
    moon_canvas_draw(static_cast<lv_obj_t*>(var), 100, true, static_cast<uint8_t>(v));
}

// The Moon's phase from its angle to the Sun: 0 new, 180 full.
void phase_exec(void* var, int32_t degrees) {
    const int32_t lit_pct =
        50 * (LV_TRIGO_SIN_MAX - lv_trigo_cos(static_cast<int16_t>(degrees))) / LV_TRIGO_SIN_MAX;
    moon_canvas_draw(static_cast<lv_obj_t*>(var), static_cast<int>(lit_pct), degrees < 180);
}

// An expanding ring that fades: grows from 16 to 160 px around the stage centre.
void ring_exec(void* var, int32_t v) {
    auto* obj = static_cast<lv_obj_t*>(var);
    lv_obj_set_size(obj, v, v);
    lv_obj_set_pos(obj, kSize / 2 - v / 2, kStageHeight / 2 - v / 2);
    lv_obj_set_style_border_opa(obj, static_cast<lv_opa_t>(255 - (v - 16) * 255 / 144), 0);
}

// A planet's ring breathing: an ellipse 100-130 px wide, centred.
void planet_ring_exec(void* var, int32_t w) {
    auto* obj = static_cast<lv_obj_t*>(var);
    lv_obj_set_size(obj, w, w / 4);
    lv_obj_set_pos(obj, kSize / 2 - w / 2, kStageHeight / 2 - w / 8);
}

// --- Scenes -----------------------------------------------------------------------------------

// Fixed, scattered stars, each twinkling at its own pace (a small LCG keeps them reproducible).
void stars(lv_obj_t* stage, int count) {
    uint32_t seed = 0x2545F491;
    const auto next = [&seed](uint32_t range) {
        seed = seed * 1664525U + 1013904223U;
        return static_cast<int32_t>((seed >> 8) % range);
    };
    for (int i = 0; i < count; ++i) {
        const int32_t size = 1 + next(2);
        lv_obj_t* star = disc(stage, size, 0xFFFFFF, next(kSize), next(kStageHeight));
        animate(star, {set_opa, 60, 255, 800 + static_cast<uint32_t>(next(1600)),
                       static_cast<uint32_t>(next(1000)), true});
    }
}

void satellite(lv_obj_t* stage) {
    // A bright point and its fading trail, crossing again and again.
    for (int i = 3; i >= 0; --i) {
        lv_obj_t* dot = disc(stage, i == 0 ? 7 : 5 - i, 0xFFFFFF, -20, 0);
        lv_obj_set_style_opa(dot, static_cast<lv_opa_t>(255 - i * 55), 0);
        if (i == 0) {
            glow(dot, 0xBFD8FF, 12);
        }
        animate(dot, {arc_exec, -20, kSize + 20, 4200, static_cast<uint32_t>(i) * 90, false, 600});
    }
}

void transit(lv_obj_t* stage, bool solar) {
    if (solar) {
        glow(disc(stage, 96, 0xFFC447, kSize / 2, kStageHeight / 2), 0xFF9A1F, 30);
    } else {
        make_moon(stage, 0x8090A0, 14, kSize / 2, kStageHeight / 2);
    }
    // The station's silhouette crosses the disc in about a second, as it does in the sky.
    lv_obj_t* station = shape(stage, 12, 5, 0x05070C, false);
    lv_obj_set_y(station, kStageHeight / 2 - 3);
    animate(station, {set_x, kSize / 2 - 70, kSize / 2 + 58, 1400, 0, false, 1600});
}

void solar_eclipse(lv_obj_t* stage) {
    lv_obj_t* sun = disc(stage, 96, 0xFFD15C, kSize / 2, kStageHeight / 2);
    glow(sun, 0xFFF2C8, 34);  // The corona shows as the Moon covers the Sun.
    lv_obj_t* moon = disc(stage, 98, kNightSky, kSize / 2, kStageHeight / 2);
    animate(moon, {set_x, kSize / 2 - 49 - 110, kSize / 2 - 49, 3500, 0, true, 400});
}

void lunar_eclipse(lv_obj_t* stage) {
    lv_obj_t* canvas = nullptr;
    make_moon(stage, 0x6A2414, 20, kSize / 2, kStageHeight / 2, &canvas);
    animate(canvas, {blood_moon_exec, 0, 255, 3500, 0, true, 500});
}

using Planets = std::vector<const PlanetImage*>;

void moon(lv_obj_t* stage, const Planets& planets) {
    lv_obj_t* canvas = nullptr;
    make_moon(stage, 0x9098A8, 16, kSize / 2, kStageHeight / 2, &canvas);
    // The phases of a whole month, in a few seconds.
    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, canvas);
    lv_anim_set_exec_cb(&anim, phase_exec);
    lv_anim_set_values(&anim, 0, 359);
    lv_anim_set_duration(&anim, 10000);
    lv_anim_set_repeat_count(&anim, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&anim);  // Linear path: a seamless loop.
    // A companion star or planet beside it (conjunctions).
    constexpr int32_t kX = kSize / 2 + 78;
    constexpr int32_t kY = kStageHeight / 2 - 40;
    if (planets.empty()) {
        animate(make_star(stage, kX, kY), {set_opa, 120, 255, 900, 0, true});
    } else {
        animate(make_planet(stage, *planets[0], 14, kX, kY).halo,
                {set_glow, 40, 220, 900, 0, true});
    }
}

void occultation(lv_obj_t* stage, const Planets& planets) {
    // The Moon slides over a planet or a star, which goes out at its edge and comes back on the
    // other side. From right to left, the way the Moon moves seen from the northern hemisphere.
    if (planets.empty()) {
        make_star(stage, kSize / 2, kStageHeight / 2 - 10);
    } else {
        make_planet(stage, *planets[0], 12, kSize / 2, kStageHeight / 2 - 10);
    }
    const Body body = make_moon(stage, 0x9098A8, 16, kSize, kStageHeight / 2);
    animate(body.box, {set_x, kSize, -2 * body.half, 9000, 0, false, 600});
}

void planet(lv_obj_t* stage, const Planets& planets) {
    if (!planets.empty()) {
        const Body body = make_planet(stage, *planets[0], 30, kSize / 2, kStageHeight / 2);
        animate(body.halo, {set_glow, 60, 230, 1800, 0, true});
        return;
    }
    // A planet that could be any: a plain disc and its ring.
    lv_obj_t* ring = lv_obj_create(stage);
    lv_obj_remove_style_all(ring);
    lv_obj_set_style_radius(ring, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(ring, 3, 0);
    lv_obj_set_style_border_color(ring, lv_color_hex(0xE6C88E), 0);
    lv_obj_set_clickable(ring, false);
    lv_obj_t* body = disc(stage, 54, 0xD9944E, kSize / 2, kStageHeight / 2);
    glow(body, 0xD9944E, 18);
    animate(ring, {planet_ring_exec, 100, 136, 1800, 0, true});
    animate(body, {set_opa, 190, 255, 1800, 0, true});
}

void conjunction(lv_obj_t* stage, const Planets& planets) {
    // Two planets drifting together until they almost touch, then apart again.
    constexpr uint32_t kDrift = 3200;
    constexpr uint32_t kPause = 300;
    if (!planets.empty()) {
        constexpr int32_t kGap = 3;  // Left on each side of the middle.
        constexpr int32_t kFar = 84;
        const PlanetImage& first = *planets[0];
        const Body left = make_planet(stage, first, 12, 0, kStageHeight / 2 - 6);
        const int32_t left_near = first.image.header.w / 2 + kGap;
        animate(left.box, {set_x, kSize / 2 - kFar - left.half, kSize / 2 - left_near - left.half,
                           kDrift, 0, true, kPause});
        // With a star, only the planet is known.
        lv_obj_t* other = nullptr;
        int32_t other_half = 4;
        int32_t right_near = other_half + kGap;
        if (planets.size() > 1) {
            const Body right = make_planet(stage, *planets[1], 12, 0, kStageHeight / 2 + 6);
            other = right.box;
            other_half = right.half;
            right_near = planets[1]->image.header.w / 2 + kGap;
        } else {
            other = make_star(stage, 0, kStageHeight / 2 + 6);
        }
        animate(other, {set_x, kSize / 2 + kFar - other_half, kSize / 2 + right_near - other_half,
                        kDrift, 0, true, kPause});
        return;
    }
    lv_obj_t* venus = disc(stage, 14, 0xFFF4D6, 0, 0);
    glow(venus, 0xFFE2A0, 14);
    lv_obj_t* jupiter = disc(stage, 22, 0xE0B98A, 0, 0);
    glow(jupiter, 0xD9944E, 12);
    lv_obj_set_y(venus, kStageHeight / 2 - 14);
    lv_obj_set_y(jupiter, kStageHeight / 2 - 6);
    animate(venus, {set_x, 30, kSize / 2 - 18, kDrift, 0, true, kPause});
    animate(jupiter, {set_x, kSize - 52, kSize / 2 - 2, kDrift, 0, true, kPause});
}

// Aurora: curtains of light. Each curtain is a row of vertical rays, bright at their foot and
// fading upwards; the feet follow a slow wave and the rays stretch and shrink, so the curtain
// sways and flickers as one.
struct Curtain {
    int32_t base_y;     // Mean height of the feet.
    int32_t amplitude;  // Of the wave the feet follow.
    int32_t height;     // Mean length of a ray.
};
const Curtain kCurtains[] = {{70, 14, 46}, {96, 18, 62}};  // Back (violet), front (green).
constexpr int32_t kRayStep = 6;
constexpr int32_t kRayWidth = 8;

void curtain_exec(void* var, int32_t phase) {
    auto* row = static_cast<lv_obj_t*>(var);
    const Curtain& curtain = *static_cast<const Curtain*>(lv_obj_get_user_data(row));
    const uint32_t count = lv_obj_get_child_count(row);
    for (uint32_t i = 0; i < count; ++i) {
        lv_obj_t* ray = lv_obj_get_child(row, static_cast<int32_t>(i));
        const int32_t x = static_cast<int32_t>(i) * kRayStep;
        const int32_t wave =
            lv_trigo_sin(static_cast<int16_t>((x * 2 + phase) % 360)) +
            lv_trigo_sin(static_cast<int16_t>((x * 5 + 720 - phase * 2) % 360)) / 3;
        const int32_t flicker = lv_trigo_sin(static_cast<int16_t>((x * 11 + phase * 3) % 360));
        const int32_t foot = curtain.base_y + curtain.amplitude * wave / LV_TRIGO_SIN_MAX;
        const int32_t length = curtain.height + curtain.height / 3 * flicker / LV_TRIGO_SIN_MAX;
        lv_obj_set_pos(ray, x, foot - length);
        lv_obj_set_height(ray, length);
    }
}

void aurora(lv_obj_t* stage) {
    const uint32_t colors[] = {0x8A5BE0, 0x3BE08C};
    for (int c = 0; c < 2; ++c) {
        lv_obj_t* row = lv_obj_create(stage);
        lv_obj_remove_style_all(row);
        lv_obj_set_size(row, kSize, kStageHeight);
        lv_obj_set_clickable(row, false);
        lv_obj_set_user_data(row, const_cast<Curtain*>(&kCurtains[c]));
        for (int32_t x = 0; x < kSize; x += kRayStep) {
            lv_obj_t* ray = shape(row, kRayWidth, 10, colors[c], false);
            lv_obj_set_style_bg_grad_color(ray, lv_color_hex(colors[c]), 0);
            lv_obj_set_style_bg_grad_dir(ray, LV_GRAD_DIR_VER, 0);
            lv_obj_set_style_bg_main_opa(ray, LV_OPA_TRANSP, 0);
            lv_obj_set_style_bg_grad_opa(ray, c == 0 ? LV_OPA_50 : LV_OPA_80, 0);
        }
        curtain_exec(row, 0);
        lv_anim_t anim;
        lv_anim_init(&anim);
        lv_anim_set_var(&anim, row);
        lv_anim_set_exec_cb(&anim, curtain_exec);
        lv_anim_set_values(&anim, 0, 359);
        lv_anim_set_duration(&anim, c == 0 ? 7000 : 5000);
        lv_anim_set_repeat_count(&anim, LV_ANIM_REPEAT_INFINITE);
        lv_anim_start(&anim);  // Linear path: a seamless loop of the phase.
        animate(row, {set_opa, 150, 255, 2300 + static_cast<uint32_t>(c) * 700, 0, true});
    }
}

void meteors(lv_obj_t* stage) {
    // Streaks falling down and to the left, staggered, each a short line that fades.
    // No negative coordinates: LVGL cuts what is drawn outside the line's own box.
    static const lv_point_precise_t kStreak[] = {{0, 17}, {34, 0}};
    for (int i = 0; i < 5; ++i) {
        lv_obj_t* line = lv_line_create(stage);
        lv_line_set_points(line, kStreak, 2);
        lv_obj_set_style_line_width(line, 2, 0);
        lv_obj_set_style_line_color(line, lv_color_white(), 0);
        lv_obj_set_style_line_rounded(line, true, 0);
        lv_obj_set_clickable(line, false);
        const uint32_t delay = static_cast<uint32_t>(i) * 520;
        const int32_t start_x = 120 + i * 30;
        animate(line, {set_x, start_x, start_x - 110, 900, delay, false, 1700});
        animate(line, {set_y, 10 + (i % 3) * 14, 65 + (i % 3) * 14, 900, delay, false, 1700});
        animate(line, {set_opa, 255, 0, 900, delay, false, 1700});
    }
}

void comet(lv_obj_t* stage) {
    lv_obj_t* body = lv_obj_create(stage);
    lv_obj_remove_style_all(body);
    lv_obj_set_size(body, 120, 14);
    lv_obj_set_clickable(body, false);
    lv_obj_t* tail = shape(body, 110, 6, 0xBFE6FF);
    lv_obj_set_pos(tail, 10, 4);
    lv_obj_set_style_bg_grad_color(tail, lv_color_hex(0xBFE6FF), 0);
    lv_obj_set_style_bg_grad_dir(tail, LV_GRAD_DIR_HOR, 0);
    lv_obj_set_style_bg_main_opa(tail, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_grad_opa(tail, LV_OPA_TRANSP, 0);
    lv_obj_t* head = disc(body, 12, 0xFFFFFF, 7, 7);
    glow(head, 0x9FD8FF, 14);
    animate(body, {set_x, kSize + 10, -130, 6000});
    animate(body, {set_y, 40, 80, 6000});
}

void sky(lv_obj_t* stage) {
    // A soft band of light across the sky, and more stars.
    lv_obj_t* band = shape(stage, kSize + 40, 46, 0xB8C4FF, false);
    lv_obj_set_pos(band, -20, kStageHeight / 2 - 23);
    lv_obj_set_style_bg_grad_color(band, lv_color_hex(0xB8C4FF), 0);
    lv_obj_set_style_bg_grad_dir(band, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_main_opa(band, LV_OPA_TRANSP, 0);
    lv_obj_set_style_bg_grad_opa(band, LV_OPA_40, 0);
    animate(band, {set_opa, 120, 255, 2500, 0, true});
    stars(stage, 30);
}

void season(lv_obj_t* stage) {
    lv_obj_t* horizon = shape(stage, kSize, 2, 0x5B6BD6, false);
    lv_obj_set_y(horizon, kStageHeight - 20);
    lv_obj_t* sun = disc(stage, 30, 0xFFC447, -20, 0);
    glow(sun, 0xFF9A1F, 20);
    animate(sun, {arc_exec, 10, kSize - 10, 5000, 0, false, 800});
}

// A soft cloud: three overlapping grey discs on a flat base, 110 x 50 px, its origin top-left.
lv_obj_t* cloud(lv_obj_t* stage, int32_t x, int32_t y) {
    lv_obj_t* body = lv_obj_create(stage);
    lv_obj_remove_style_all(body);
    lv_obj_set_size(body, 110, 50);
    lv_obj_set_pos(body, x, y);
    lv_obj_set_clickable(body, false);
    constexpr uint32_t kCloud = 0x59606E;
    disc(body, 40, kCloud, 28, 30);
    disc(body, 54, kCloud, 58, 24);
    disc(body, 38, kCloud, 84, 31);
    lv_obj_t* base = shape(body, 84, 18, kCloud);
    lv_obj_set_pos(base, 13, 32);
    return body;
}

// The sky clearing: the clouds part to both sides and the stars come out.
void clearing(lv_obj_t* stage) {
    lv_obj_t* left = cloud(stage, 10, 30);
    lv_obj_t* right = cloud(stage, kSize - 120, 60);
    animate(left, {set_x, 10, -130, 3000, 300, false, 1500});
    animate(right, {set_x, kSize - 120, kSize + 20, 3000, 300, false, 1500});
    lv_obj_t* star = disc(stage, 10, 0xFFFFFF, kSize / 2, kStageHeight / 2);
    glow(star, 0xFFFFFF, 18);
    animate(star, {set_opa, 0, 255, 3000, 300, false, 1500});
}

// Clouds coming: they drift in from the right over the stars, one after the other.
void clouds(lv_obj_t* stage) {
    for (int i = 0; i < 3; ++i) {
        lv_obj_t* body = cloud(stage, kSize, 10 + i * 34);
        animate(body,
                {set_x, kSize, -40 - i * 30, 4500, static_cast<uint32_t>(i) * 700, false, 800});
    }
}

void generic(lv_obj_t* stage, lv_color_t accent) {
    for (int i = 0; i < 3; ++i) {
        lv_obj_t* ring = lv_obj_create(stage);
        lv_obj_remove_style_all(ring);
        lv_obj_set_style_radius(ring, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_border_width(ring, 3, 0);
        lv_obj_set_style_border_color(ring, accent, 0);
        lv_obj_set_clickable(ring, false);
        animate(ring, {ring_exec, 16, 160, 2400, static_cast<uint32_t>(i) * 800});
    }
    lv_obj_t* star = disc(stage, 14, 0xFFFFFF, kSize / 2, kStageHeight / 2);
    glow(star, 0xFFFFFF, 16);
    animate(star, {set_opa, 150, 255, 700, 0, true});
}

// --- Overlay ----------------------------------------------------------------------------------

void close_overlay() {
    if (g_overlay != nullptr) {
        lv_obj_delete(g_overlay);
        g_overlay = nullptr;
        g_moment = nullptr;
    }
}

void on_tap(lv_event_t*) {
    // Deleting the object that received the event is not allowed inside its own callback.
    lv_async_call([](void*) { close_overlay(); }, nullptr);
}

}  // namespace

void event_animation_play(const std::string& kind, Importance importance, const std::string& title,
                          const std::string& moment, const std::vector<std::string>& bodies) {
    close_overlay();
    g_overlay = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(g_overlay);
    lv_obj_set_size(g_overlay, kSize, kSize);
    lv_obj_set_style_bg_opa(g_overlay, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(g_overlay, lv_color_hex(kNightSky), 0);
    lv_obj_add_event_cb(g_overlay, on_tap, LV_EVENT_CLICKED, nullptr);

    lv_obj_t* stage = lv_obj_create(g_overlay);
    lv_obj_remove_style_all(stage);
    lv_obj_set_size(stage, kSize, kStageHeight);
    lv_obj_set_clickable(stage, false);

    const AnimationFamily family = animation_family(kind);
    // Alone on the stage, or beside something else.
    const PlanetSize size =
        family == AnimationFamily::Planet ? PlanetSize::Large : PlanetSize::Small;
    Planets planets;  // Those the firmware has a picture of.
    for (const std::string& key : bodies) {
        if (const PlanetImage* image = planet_image(key, size)) {
            planets.push_back(image);
        }
    }
    if (family != AnimationFamily::Sky) {
        stars(stage, kStars);
    }
    const lv_color_t accent = importance_color(importance);
    switch (family) {
        case AnimationFamily::Satellite:
            satellite(stage);
            break;
        case AnimationFamily::Transit:
            transit(stage, kind.find("solar") != std::string::npos);
            break;
        case AnimationFamily::SolarEclipse:
            solar_eclipse(stage);
            break;
        case AnimationFamily::LunarEclipse:
            lunar_eclipse(stage);
            break;
        case AnimationFamily::Moon:
            moon(stage, planets);
            break;
        case AnimationFamily::Occultation:
            occultation(stage, planets);
            break;
        case AnimationFamily::Conjunction:
            conjunction(stage, planets);
            break;
        case AnimationFamily::Planet:
            planet(stage, planets);
            break;
        case AnimationFamily::Aurora:
            aurora(stage);
            break;
        case AnimationFamily::Meteors:
            meteors(stage);
            break;
        case AnimationFamily::Comet:
            comet(stage);
            break;
        case AnimationFamily::Sky:
            sky(stage);
            break;
        case AnimationFamily::Season:
            season(stage);
            break;
        case AnimationFamily::Clearing:
            clearing(stage);
            break;
        case AnimationFamily::Clouds:
            clouds(stage);
            break;
        case AnimationFamily::Generic:
            generic(stage, accent);
            break;
    }

    // The title on up to two lines; longer ones end in "...".
    lv_obj_t* title_label = make_label(g_overlay, &mad_font_20, kSize - 16, kColorText);
    lv_obj_set_height(title_label, 2 * lv_font_get_line_height(&mad_font_20));
    lv_label_set_long_mode(title_label, LV_LABEL_LONG_MODE_DOTS);
    lv_label_set_text(title_label, title.c_str());
    lv_obj_align(title_label, LV_ALIGN_TOP_MID, 0, kStageHeight + 2);
    g_moment = make_label(g_overlay, &mad_font_20, kSize - 16, 0xFFFFFF);
    lv_obj_set_style_text_color(g_moment, accent, 0);
    lv_label_set_text(g_moment, moment.c_str());
    lv_obj_align(g_moment, LV_ALIGN_BOTTOM_MID, 0, -6);

    // Fade in; it stays until the event is over or a tap closes it.
    lv_obj_set_style_opa(g_overlay, LV_OPA_TRANSP, 0);
    lv_obj_fade_in(g_overlay, 400, 0);
}

bool event_animation_playing() {
    return g_overlay != nullptr;
}

void event_animation_set_moment(const std::string& moment) {
    if (g_moment != nullptr && moment != lv_label_get_text(g_moment)) {
        lv_label_set_text(g_moment, moment.c_str());
    }
}

void event_animation_close() {
    close_overlay();
}

}  // namespace mad
