// MyAstroDisplay firmware entry point.
//
// M2 in progress: Wi-Fi by Improv Serial and the server address by the MAD1 line protocol, both
// from the installer page (ADR 0003); then pairing and the summary (server_link.h), shown on the
// "Now" screen. See README.md for the milestones.

#include <Arduino.h>
#include <lvgl.h>

#include "buttons.h"
#include "config.h"
#include "display.h"
#include "http.h"
#include "labels.h"
#include "log.h"
#include "now_screen.h"
#include "power.h"
#include "serial_setup.h"
#include "server_link.h"
#include "server_url.h"
#include "settings_store.h"
#include "setup_screen.h"
#include "summary.h"
#include "touch.h"
#include "wall_clock.h"
#include "wifi_link.h"

namespace {

constexpr const char* kTag = "main";
constexpr uint32_t kWifiTimeoutMs = 15000;
constexpr uint32_t kBrightnessCheckMs = 20000;  // The dimming window is in whole minutes.

bool g_display_ok = false;

// The server conversation, active once an address is stored.
mad::ServerLink g_link;
mad::ServerUrl g_server;
bool g_link_active = false;

mad::Labels g_labels;  // Last labels received (summary or /info), else empty: English.
std::optional<mad::DisplaySettings> g_display_settings;
int g_brightness = -1;
uint32_t g_brightness_checked_ms = 0;

uint32_t tick_ms() {
    return millis();
}

void render_now() {
    if (g_display_ok) {
        lv_timer_handler();
    }
}

const char* label(const char* key, const char* fallback) {
    return mad::label_or(g_labels, key, fallback);
}

// The backlight level for now: the dimming window needs the clock, else the day level applies.
void update_brightness() {
    if (!g_display_ok) {
        return;
    }
    const int level =
        mad::brightness_at(g_display_settings, mad::clock_local_minutes().value_or(12 * 60));
    if (level != g_brightness) {
        g_brightness = level;
        mad::display_set_brightness(static_cast<uint8_t>(level));
    }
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

const char* problem_text(mad::LinkProblem problem, bool pairing) {
    switch (problem) {
        case mad::LinkProblem::Unreachable:
            return label("server_unreachable", "Server unreachable");
        case mad::LinkProblem::Disabled:
            return label("connector_disabled", "MyAstroDisplay is disabled on this server");
        case mad::LinkProblem::Expired:
            return label("pairing_expired", "Code expired, getting a new one...");
        case mad::LinkProblem::Busy:
            // A paired screen keeps its last summary quietly; a pairing one says why it waits.
            return pairing ? label("server_unreachable", "Server unreachable") : nullptr;
        case mad::LinkProblem::None:
            break;
    }
    return nullptr;
}

// Shows the pairing code, or the summary once paired.
void show_link_state() {
    if (!g_display_ok || !g_link_active) {
        return;
    }
    if (g_link.stage() == mad::LinkStage::Paired) {
        mad::now_screen_set_problem(problem_text(g_link.problem(), false));
        mad::now_screen_show();
        return;
    }
    mad::setup_screen_show_pairing(
        label("pairing_title", "Pairing code"), mad::format_pairing_code(g_link.code()),
        label("pairing_hint", "Enter this code in MyAstroBoard: My settings > My screens"),
        problem_text(g_link.problem(), true));
}

// Starts talking to the stored server, from the stored token (none: pairing).
void start_link() {
    const mad::StoredSettings stored = mad::settings_load();
    g_labels = stored.labels;
    g_link_active = !stored.server_url.empty() &&
                    mad::parse_server_url(stored.server_url, g_server) == mad::UrlError::None;
    if (g_link_active) {
        g_link.begin(stored.token, millis());
        if (g_display_ok && !stored.token.empty()) {
            mad::now_screen_update(mad::Summary());  // Every value "-" until the first summary.
        }
        show_link_state();
    }
}

// Applies a new summary: its labels, display settings, timezone, then the screen.
void accept_summary(const std::string& body) {
    mad::Summary summary;
    const mad::ParseError error = mad::parse_summary(body.c_str(), body.size(), summary);
    if (error != mad::ParseError::None) {
        MAD_LOGW(kTag, "summary rejected: %s", mad::parse_error_name(error));
        g_link.summary_accepted(std::nullopt, millis());
        return;
    }
    g_link.summary_accepted(summary.next_poll_s, millis());

    if (!summary.labels.empty()) {
        g_labels = summary.labels;
        mad::settings_save_labels(summary.labels);
    }
    mad::clock_set_timezone(summary.location.tz_posix);
    if (summary.display) {
        g_display_settings = summary.display;
        if (g_display_ok && summary.display->rotation != mad::display_rotation()) {
            mad::display_set_rotation(summary.display->rotation);
        }
        mad::settings_save_rotation(summary.display->rotation);
    }
    update_brightness();
    if (g_display_ok) {
        mad::now_screen_update(summary);
    }
}

// Sends the request that is due, if any, and acts on the answer. Blocks for the request's length.
void poll_link() {
    if (!g_link_active || !mad::wifi_connected()) {
        return;
    }
    const mad::LinkRequest request = g_link.next_request(millis());
    if (request == mad::LinkRequest::None) {
        return;
    }
    const mad::HttpResponse response = mad::http_send(g_server, g_link.build(request));
    mad::clock_set_from_http_date(response.date);

    switch (g_link.on_response(request, response, millis())) {
        case mad::LinkEvent::Paired:
            MAD_LOGI(kTag, "paired");
            mad::settings_save_token(g_link.token());
            if (g_display_ok) {
                mad::now_screen_update(mad::Summary());  // Every value "-" until the summary.
            }
            break;
        case mad::LinkEvent::Revoked:
            MAD_LOGW(kTag, "token refused (revoked): pairing again");
            mad::settings_clear_token();
            break;
        case mad::LinkEvent::NewSummary:
            accept_summary(response.body);
            break;
        case mad::LinkEvent::Changed:
            MAD_LOGI(kTag, "link: stage %d, problem %d (HTTP %d)", static_cast<int>(g_link.stage()),
                     static_cast<int>(g_link.problem()), response.status);
            break;
        case mad::LinkEvent::None:
            return;
    }
    show_link_state();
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
        mad::setup_screen_create();
        mad::now_screen_create();
        mad::setup_screen_show(stored.wifi_ssid.empty() ? mad::SetupStage::NeedWifi
                                                        : mad::SetupStage::ConnectingWifi);
        render_now();  // Draw the first frame before lighting the panel.
        update_brightness();
    } else {
        MAD_LOGE(kTag, "display init failed, nothing will be shown");
    }

    mad::wifi_begin();
    if (!stored.wifi_ssid.empty()) {
        mad::wifi_connect(stored.wifi_ssid, stored.wifi_password, kWifiTimeoutMs);
    }
    show_setup_state();
    if (mad::wifi_connected()) {
        start_link();
    }
}

void loop() {
    mad::ButtonEvent event;
    if (mad::buttons_poll(millis(), event)) {
        handle(event);
    }
    const mad::SetupChanges changes = mad::serial_setup_poll();
    if (changes.wifi || changes.server) {
        show_setup_state();
        if (mad::wifi_connected()) {
            start_link();
        }
    }
    poll_link();
    if (millis() - g_brightness_checked_ms >= kBrightnessCheckMs) {
        g_brightness_checked_ms = millis();
        update_brightness();
    }
    render_now();
    delay(5);
}
