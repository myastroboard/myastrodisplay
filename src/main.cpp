// MyAstroDisplay firmware entry point.
//
// M0, proof of concept: the "Now" screen drawn from the sample payload embedded at build time
// (test/fixtures/summary_v1.json, see platformio.ini), touch, buttons and power. No Wi-Fi yet.
// See README.md for the milestones.

#include <Arduino.h>
#include <lvgl.h>

#include <cstring>

#include "buttons.h"
#include "config.h"
#include "display.h"
#include "log.h"
#include "now_screen.h"
#include "power.h"
#include "summary.h"
#include "touch.h"

namespace {

constexpr const char* kTag = "main";
constexpr uint8_t kBrightnessPercent = 80;

// Null-terminated by embed_txtfiles.
extern "C" const char kSampleSummary[] asm("_binary_test_fixtures_summary_v1_json_start");

uint32_t tick_ms() {
    return millis();
}

// M0 hardware check: every tap is logged with its position.
void on_tap(lv_event_t*) {
    lv_point_t point;
    lv_indev_get_point(lv_indev_active(), &point);
    MAD_LOGI(kTag, "tap at %d,%d", static_cast<int>(point.x), static_cast<int>(point.y));
}

void show_sample_summary() {
    mad::Summary summary;
    const mad::ParseError error =
        mad::parse_summary(kSampleSummary, std::strlen(kSampleSummary), summary);
    if (error != mad::ParseError::None) {
        MAD_LOGE(kTag, "sample summary rejected: %s", mad::parse_error_name(error));
        return;
    }
    MAD_LOGI(kTag, "sample summary: location %s, score %s", summary.location.id.c_str(),
             summary.now.score ? "known" : "unknown");
    mad::now_screen_update(summary);
}

void handle(const mad::ButtonEvent& event) {
    using mad::Button;
    using mad::ButtonAction;
    const bool is_long = event.action == ButtonAction::LongPress;
    MAD_LOGI(kTag, "%s %s press", mad::button_name(event.button), is_long ? "long" : "short");

    if (event.button == Button::Power) {
        if (is_long) {
            mad::power_off();
        }
        mad::power_sleep();
    }
    if (event.button == Button::Minus && is_long) {
        // Nothing is stored yet; M2 erases Wi-Fi, server and token here.
        MAD_LOGW(kTag, "factory reset requested: nothing to erase before M2");
    }
}

}  // namespace

void setup() {
    mad::power_init();  // First: keeps the board on when it runs on battery.

    Serial.begin(115200);
    MAD_LOGI(kTag, "MyAstroDisplay %s (API v%d)", MAD_FIRMWARE_VERSION, MAD_API_VERSION);

    mad::buttons_init(millis());

    lv_init();
    lv_tick_set_cb(tick_ms);
    if (!mad::display_init()) {
        MAD_LOGE(kTag, "display init failed, nothing will be shown");
        return;
    }
    mad::touch_init();
    mad::now_screen_create();
    lv_obj_add_event_cb(lv_screen_active(), on_tap, LV_EVENT_CLICKED, nullptr);
    show_sample_summary();

    lv_timer_handler();  // Draw the first frame before lighting the panel.
    mad::display_set_brightness(kBrightnessPercent);
}

void loop() {
    mad::ButtonEvent event;
    if (mad::buttons_poll(millis(), event)) {
        handle(event);
    }
    lv_timer_handler();
    delay(5);
}
