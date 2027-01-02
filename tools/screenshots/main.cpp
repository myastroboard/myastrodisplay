// MyAstroDisplay - README screenshots, drawn on a computer by the firmware's own screens.
//
//   pio run -e screenshots && .pio/build/screenshots/program
//
// Reads tools/screenshots/roswell.json (made-up data for Roswell, New Mexico), draws each screen
// with LVGL into memory at a frozen time, and writes docs/images/*.png at twice the panel size.
// Run it from the repository root.
#include <lvgl.h>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "event_animation.h"
#include "event_status.h"
#include "forecast_screens.h"
#include "format.h"
#include "night_screens.h"
#include "now_screen.h"
#include "sky_objects_screens.h"
#include "sky_screen.h"
#include "summary.h"
#include "wall_clock.h"

// LVGL bundles lodepng, built as C (enabled for this tool only, LV_USE_LODEPNG in
// platformio.ini). Its header also declares C++ helpers that do not compile under LVGL's
// extern "C", so the one function used is declared here.
extern "C" unsigned lodepng_encode24(unsigned char** out, size_t* outsize,
                                     const unsigned char* image, unsigned w, unsigned h);

namespace {

constexpr int32_t kSize = 240;
constexpr int kScale = 2;
constexpr const char* kData = "tools/screenshots/roswell.json";
constexpr const char* kOut = "docs/images/";

// The frozen moment: 2026-12-13 21:30 in Roswell (MST, UTC-7).
constexpr int64_t kNowUnix = 1797222600;
constexpr int kNowLocalMinutes = 21 * 60 + 30;
constexpr int64_t kToday = 20800;  // 2026-12-13, days since 1970-01-01.

uint32_t g_ms = 0;
std::vector<uint16_t> g_frame(kSize* kSize);

uint32_t tick() {
    return g_ms;
}

void flush(lv_display_t* display, const lv_area_t* area, uint8_t* pixels) {
    const auto* source = reinterpret_cast<const uint16_t*>(pixels);
    const int32_t width = lv_area_get_width(area);
    for (int32_t y = area->y1; y <= area->y2; ++y) {
        for (int32_t x = area->x1; x <= area->x2; ++x) {
            g_frame[y * kSize + x] = source[(y - area->y1) * width + (x - area->x1)];
        }
    }
    lv_display_flush_ready(display);
}

// Lets animations and timers run for this long, 10 ms at a time.
void run(uint32_t ms) {
    for (uint32_t done = 0; done < ms; done += 10) {
        g_ms += 10;
        lv_timer_handler();
    }
}

bool save(const char* name) {
    lv_refr_now(nullptr);
    std::vector<uint8_t> rgb;
    rgb.reserve(kSize * kSize * kScale * kScale * 3);
    for (int32_t y = 0; y < kSize * kScale; ++y) {
        for (int32_t x = 0; x < kSize * kScale; ++x) {
            const uint16_t p = g_frame[(y / kScale) * kSize + x / kScale];
            rgb.push_back(static_cast<uint8_t>(((p >> 11) & 0x1F) * 255 / 31));
            rgb.push_back(static_cast<uint8_t>(((p >> 5) & 0x3F) * 255 / 63));
            rgb.push_back(static_cast<uint8_t>((p & 0x1F) * 255 / 31));
        }
    }
    const std::string path = std::string(kOut) + name + ".png";
    unsigned char* png = nullptr;
    size_t png_size = 0;
    bool ok = lodepng_encode24(&png, &png_size, rgb.data(), kSize * kScale, kSize * kScale) == 0;
    if (ok) {
        std::ofstream out(path, std::ios::binary);
        out.write(reinterpret_cast<const char*>(png), static_cast<std::streamsize>(png_size));
        ok = static_cast<bool>(out);
    }
    lv_free(png);
    std::printf("%s %s\n", ok ? "wrote" : "FAILED", path.c_str());
    return ok;
}

void ignore_input(lv_event_t*) {}

}  // namespace

// The firmware's clock, frozen (src/system/wall_clock.cpp needs the board).
namespace mad {
void clock_set_from_http_date(const std::string&) {}
void clock_set_timezone(const std::string&) {}
std::optional<int64_t> clock_now_unix() {
    return kNowUnix;
}
std::optional<int> clock_local_minutes() {
    return kNowLocalMinutes;
}
std::optional<int> clock_local_minutes_in(const std::string&) {
    return kNowLocalMinutes;
}
std::optional<int64_t> clock_local_day() {
    return kToday;
}
}  // namespace mad

int main() {
    std::ifstream file(kData, std::ios::binary);
    std::stringstream text;
    text << file.rdbuf();
    const std::string json = text.str();
    mad::Summary summary;
    if (json.empty() ||
        mad::parse_summary(json.c_str(), json.size(), summary) != mad::ParseError::None) {
        std::printf("cannot read %s (run from the repository root)\n", kData);
        return 1;
    }

    lv_init();
    lv_tick_set_cb(tick);
    lv_display_t* display = lv_display_create(kSize, kSize);
    static std::vector<uint16_t> buffer(kSize * kSize);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(display, buffer.data(), nullptr, buffer.size() * sizeof(uint16_t),
                           LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(display, flush);

    mad::now_screen_create();
    mad::night_screens_create(ignore_input);
    mad::sky_screen_create(ignore_input);
    mad::forecast_screens_create(ignore_input);
    mad::sky_objects_screens_create(ignore_input);
    mad::hourly_screen_update(summary);
    mad::plan_screen_update(summary);
    mad::tonight_screen_update(summary, kNowUnix);

    bool ok = true;
    mad::now_screen_update(summary);
    mad::now_screen_show();
    run(4000);  // The score counts up, the ring fills, the clouds drift.
    ok &= save("now");

    mad::hourly_screen_show();
    run(1000);
    ok &= save("hourly");

    mad::sky_screen_update(summary, kNowUnix);
    mad::sky_screen_show();
    run(1000);
    ok &= save("sky");

    mad::tonight_screen_show();
    run(1000);
    ok &= save("tonight");

    mad::plan_screen_show();
    run(1000);
    ok &= save("plan");

    mad::weather_screen_update(summary);
    mad::weather_screen_show();
    run(1000);
    ok &= save("weather");

    mad::nights_screen_update(summary, kToday);
    mad::nights_screen_show();
    run(1000);
    ok &= save("nights");

    mad::moon_screen_update(summary, kToday);
    mad::moon_screen_show();
    run(1000);
    ok &= save("moon");

    mad::targets_screen_update(summary);
    mad::targets_screen_show();
    run(1000);
    ok &= save("targets");

    mad::planets_screen_update(summary);
    mad::planets_screen_show();
    run(1000);
    ok &= save("planets");

    mad::upcoming_screen_update(summary, kToday);
    mad::upcoming_screen_show();
    run(1000);
    ok &= save("upcoming");

    // The firmware's own alert: the sky clearing.
    mad::event_animation_play("sky_clearing", mad::Importance::Medium,
                              summary.label("alert_clear", "Sky clearing"), "GO 86");
    run(2200);
    ok &= save("alert_clearing");
    mad::event_animation_close();

    // The ISS pass, 12 minutes before: its reminder animation.
    const mad::Event& iss = summary.events.at(0);
    mad::event_animation_play(
        iss.kind, iss.importance, iss.title,
        mad::fill_placeholder(summary.label("in_minutes", "in {n} min"), "n", "12"));
    run(1500);
    ok &= save("event_iss");
    mad::event_animation_close();

    // The Moon near Jupiter, later in the night: its time under the scene.
    const mad::Event& conjunction = summary.events.at(2);
    mad::event_animation_play(conjunction.kind, conjunction.importance, conjunction.title,
                              conjunction.t, conjunction.bodies);
    run(1900);  // The phases of a month pass in 10 s: a thick crescent by now.
    ok &= save("event_moon");
    mad::event_animation_close();

    // Not in the night's events: drawn for the picture, each at a telling moment.
    const std::string now = summary.label("happening_now", "Happening now");
    const struct {
        const char* file;
        const char* kind;
        const char* title;
        std::string moment;
        std::vector<std::string> bodies;
        uint32_t ms;
    } pictures[] = {
        {"event_occultation",
         "lunar_occultation",
         "Saturn hidden by the Moon",
         mad::fill_placeholder(summary.label("in_minutes", "in {n} min"), "n", "8"),
         {"saturn"},
         3250},
        {"event_aurora", "aurora", "Aurora possible, Kp 8", now, {}, 2050},
        {"event_eclipse", "lunar_eclipse", "Total lunar eclipse", now, {}, 3000},
        {"event_jupiter",
         "planetary_opposition",
         "Jupiter at opposition",
         "23:40",
         {"jupiter"},
         1800},
    };
    for (const auto& picture : pictures) {
        mad::event_animation_play(picture.kind, mad::Importance::High, picture.title,
                                  picture.moment, picture.bodies);
        run(picture.ms);
        ok &= save(picture.file);
        mad::event_animation_close();
    }

    return ok ? 0 : 1;
}
