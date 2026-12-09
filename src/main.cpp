// MyAstroDisplay firmware entry point.
//
// M2 in progress: Wi-Fi by Improv Serial and the server address by the MAD1 line protocol, both
// from the installer page (ADR 0003). Pairing and polling come next; until then the "Now" screen
// is kept for the sample payload. See README.md for the milestones.

#include <Arduino.h>
#include <lvgl.h>

#include <cstring>

#include "buttons.h"
#include "config.h"
#include "display.h"
#include "http.h"
#include "log.h"
#include "now_screen.h"
#include "power.h"
#include "serial_setup.h"
#include "settings_store.h"
#include "setup_screen.h"
#include "summary.h"
#include "touch.h"
#include "wifi_link.h"

namespace {

constexpr const char* kTag = "main";
constexpr uint32_t kWifiTimeoutMs = 15000;

// Null-terminated by embed_txtfiles. Kept for the "Now" screen until polling replaces it.
extern "C" const char kSampleSummary[] asm("_binary_test_fixtures_summary_v1_json_start");

bool g_display_ok = false;

uint32_t tick_ms() {
    return millis();
}

void render_now() {
    if (g_display_ok) {
        lv_timer_handler();
    }
}

void apply_brightness(const std::optional<mad::DisplaySettings>& settings) {
    // Until the clock is set (NTP, with polling), the day level applies.
    mad::display_set_brightness(static_cast<uint8_t>(mad::brightness_at(settings, 12 * 60)));
}

// Shows where the setup stands, from what is stored and the Wi-Fi state.
void show_setup_state() {
    if (!g_display_ok) {
        return;
    }
    const mad::StoredSettings stored = mad::settings_load();
    if (stored.wifi_ssid.empty() || !mad::wifi_connected()) {
        mad::setup_screen_show(mad::SetupStage::NeedWifi);
    } else if (stored.server_url.empty()) {
        mad::setup_screen_show(mad::SetupStage::NeedServer);
    } else {
        mad::setup_screen_show(mad::SetupStage::ServerSet);
    }
}

// TEMPORARY (M2, with the PLUS rotation aid): logs each tap, to check that touch follows the
// rotation on the board.
void on_tap(lv_event_t*) {
    lv_point_t point;
    lv_indev_get_point(lv_indev_active(), &point);
    MAD_LOGI(kTag, "tap at %d,%d (rotation %d)", static_cast<int>(point.x),
             static_cast<int>(point.y), mad::display_rotation());
}

void factory_reset() {
    MAD_LOGW(kTag, "factory reset");
    mad::settings_erase_all();
    mad::display_sleep();
    delay(200);
    ESP.restart();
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
        factory_reset();
    }
    // TEMPORARY (M2, until polling applies display.rotation): PLUS turns the picture by 90
    // degrees, not saved, to check the four orientations and the touch on the board.
    if (event.button == Button::Plus && !is_long && g_display_ok) {
        mad::display_set_rotation((mad::display_rotation() + 90) % 360);
    }
}

void prepare_now_screen() {
    mad::now_screen_create();
    mad::Summary summary;
    const mad::ParseError error =
        mad::parse_summary(kSampleSummary, std::strlen(kSampleSummary), summary);
    if (error != mad::ParseError::None) {
        MAD_LOGE(kTag, "sample summary rejected: %s", mad::parse_error_name(error));
        return;
    }
    mad::now_screen_update(summary);
}

}  // namespace

void setup() {
    mad::power_init();  // First: keeps the board on when it runs on battery.

    Serial.begin(115200);
    MAD_LOGI(kTag, "MyAstroDisplay %s (API v%d)", MAD_FIRMWARE_VERSION, MAD_API_VERSION);

    mad::buttons_init(millis());
    mad::settings_begin();
    const mad::StoredSettings stored = mad::settings_load();
    mad::http_set_cf_access(stored.cf_client_id, stored.cf_client_secret);
    mad::http_set_language(stored.language);

    lv_init();
    lv_tick_set_cb(tick_ms);
    g_display_ok = mad::display_init();
    if (g_display_ok) {
        mad::display_set_rotation(stored.rotation);  // The last one received, before any frame.
        mad::touch_init();
        lv_obj_add_event_cb(mad::setup_screen_create(), on_tap, LV_EVENT_CLICKED, nullptr);
        prepare_now_screen();
        mad::setup_screen_show(stored.wifi_ssid.empty() ? mad::SetupStage::NeedWifi
                                                        : mad::SetupStage::ConnectingWifi);
        render_now();  // Draw the first frame before lighting the panel.
        apply_brightness(std::nullopt);
    } else {
        MAD_LOGE(kTag, "display init failed, nothing will be shown");
    }

    mad::wifi_begin();
    if (!stored.wifi_ssid.empty()) {
        mad::wifi_connect(stored.wifi_ssid, stored.wifi_password, kWifiTimeoutMs);
    }
    show_setup_state();
}

void loop() {
    mad::ButtonEvent event;
    if (mad::buttons_poll(millis(), event)) {
        handle(event);
    }
    const mad::SetupChanges changes = mad::serial_setup_poll();
    if (changes.wifi || changes.server) {
        show_setup_state();
    }
    render_now();
    delay(5);
}
