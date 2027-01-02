// MyAstroDisplay firmware entry point.
//
// Wi-Fi by Improv Serial and the server address by the MAD1 line protocol, both from the installer
// page (ADR 0003), or through the captive portal; then pairing and the summary (server_link.h),
// shown on the screens of the deck (screen_deck.h); updates over the air (ADR 0007). See README.md
// for the milestones.

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <lvgl.h>

#include "buttons.h"
#include "captive_portal.h"
#include "config.h"
#include "display.h"
#include "event_animation.h"
#include "event_status.h"
#include "forecast_screens.h"
#include "format.h"
#include "http.h"
#include "http_worker.h"
#include "labels.h"
#include "log.h"
#include "night_screens.h"
#include "now_screen.h"
#include "ota.h"
#include "ota_plan.h"
#include "power.h"
#include "screen_deck.h"
#include "serial_setup.h"
#include "server_link.h"
#include "server_url.h"
#include "settings_store.h"
#include "setup_screen.h"
#include "sky_alert.h"
#include "sky_objects_screens.h"
#include "sky_screen.h"
#include "summary.h"
#include "touch.h"
#include "wall_clock.h"
#include "wifi_link.h"
#include "wifi_retry.h"

namespace {

constexpr const char* kTag = "main";
constexpr uint32_t kWifiTimeoutMs = 15000;
// The start screen, with the firmware version, stays at least this long.
constexpr uint32_t kBootScreenMs = 2000;
constexpr uint32_t kBrightnessCheckMs = 20000;   // The dimming window is in whole minutes.
constexpr uint32_t kCountdownRefreshMs = 15000;  // Countdowns (whole minutes), the sky's present.
constexpr uint32_t kAlertCheckMs = 1000;
constexpr uint32_t kReplayMs = 20000;    // A replay of an event that is not near yet.
constexpr uint32_t kSkyAlertMs = 45000;  // A sky alert has no end time: it closes by itself.
constexpr const char* kSkyAlertKeyPrefix = "sky|";
// Wi-Fi lost for this long opens the portal (a router restarting takes a minute or two).
constexpr uint32_t kPortalAfterOfflineMs = 120000;
// A portal opened by hand (PLUS held) closes by itself after this long without a phone.
constexpr uint32_t kManualPortalMs = 600000;

bool g_display_ok = false;
uint32_t g_offline_since_ms = 0;  // 0 while connected.
const char* g_portal_title = "Wi-Fi setup";
bool g_portal_manual = false;   // Opened by hand while everything worked: stays until used.
uint32_t g_portal_used_ms = 0;  // Last time a phone was on the portal (or it opened).
mad::WifiRetry g_wifi_retry;
bool g_wifi_was_connected = false;

// The server conversation, active once an address is stored.
mad::ServerLink g_link;
mad::ServerUrl g_server;
bool g_link_active = false;
// The request the HTTP task is sending, and the link generation it belongs to: an answer from
// before start_link() (new server, new pairing) is dropped.
mad::LinkRequest g_in_flight = mad::LinkRequest::None;
uint32_t g_generation = 0;

mad::Summary g_summary;  // The last one received; empty until then (every value "-").
mad::ScreenDeck g_deck;
uint32_t g_countdown_refreshed_ms = 0;
mad::AlertTracker g_alerts;
uint32_t g_alert_checked_ms = 0;
mad::ShownAlert g_shown;  // The event on the animation overlay; key empty when none.
mad::SkyWatch g_sky_watch;
uint32_t g_shown_since_ms = 0;
mad::Labels g_labels;  // Last labels received (summary or /info), else empty: English.
std::optional<mad::DisplaySettings> g_display_settings;
int g_brightness = -1;
uint32_t g_brightness_checked_ms = 0;

// Updates over the air (ADR 0007).
mad::OtaSchedule g_ota_schedule;
bool g_ota_looking = false;
bool g_ota_first_look = false;  // The look in progress is the first since boot.
std::string g_update_ready;     // A new version written and set to boot; empty: none.
bool g_update_at_once = false;  // Found by the first look since boot: no waiting.

uint32_t tick_ms() {
    return millis();
}

void render_now() {
    if (g_display_ok) {
        lv_timer_handler();
    }
}

// Internal RAM left, total and largest block: TLS needs a large block of it for every handshake.
void log_heap(const char* when) {
    MAD_LOGD(kTag, "heap %s: internal %u free, largest %u; PSRAM %u free", when,
             static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)),
             static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL)),
             static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));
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

bool paired_and_shown() {
    return g_display_ok && g_link_active && g_link.stage() == mad::LinkStage::Paired &&
           !mad::portal_active();
}

// Shows the deck's current screen, refreshed from the last summary.
void show_current_screen() {
    if (!paired_and_shown()) {
        return;
    }
    switch (g_deck.current()) {
        case mad::ScreenId::Now:
            mad::now_screen_update(g_summary, g_deck.location_index());
            mad::now_screen_show();
            break;
        case mad::ScreenId::Hourly:
            mad::hourly_screen_show();
            break;
        case mad::ScreenId::Sky:
            mad::sky_screen_update(g_summary, mad::clock_now_unix());
            mad::sky_screen_show();
            break;
        case mad::ScreenId::Tonight:
            mad::tonight_screen_update(g_summary, mad::clock_now_unix());
            mad::tonight_screen_show();
            break;
        case mad::ScreenId::Plan:
            mad::plan_screen_show();
            break;
        case mad::ScreenId::Weather:
            mad::weather_screen_show();
            break;
        case mad::ScreenId::Nights:
            mad::nights_screen_update(g_summary, mad::clock_local_day());  // "in n d" moves.
            mad::nights_screen_show();
            break;
        case mad::ScreenId::Moon:
            mad::moon_screen_update(g_summary, mad::clock_local_day());
            mad::moon_screen_show();
            break;
        case mad::ScreenId::Targets:
            mad::targets_screen_show();
            break;
        case mad::ScreenId::Planets:
            mad::planets_screen_show();
            break;
        case mad::ScreenId::Upcoming:
            mad::upcoming_screen_update(g_summary, mad::clock_local_day());
            mad::upcoming_screen_show();
            break;
    }
}

void apply(const mad::DeckChange& change) {
    if (change.screen || change.location) {
        show_current_screen();
    }
}

// Shows a sky alert (sky_alert.h) unless an event animation is on screen: the event matters more,
// and the sky alert would be stale by the time it ends. Any event due takes over from it.
void play_sky_alert(mad::SkyAlert alert) {
    const char* kind = mad::sky_alert_kind(alert);
    if (kind == nullptr || !g_display_ok) {
        return;
    }
    if (mad::event_animation_playing()) {
        MAD_LOGI(kTag, "sky alert %s skipped: an event is on screen", kind);
        return;
    }
    MAD_LOGI(kTag, "sky alert: %s", kind);
    const mad::Verdict verdict = g_summary.now.verdict;
    std::string moment =
        g_summary.label(mad::verdict_label_key(verdict), mad::verdict_fallback(verdict));
    if (g_summary.now.score) {
        moment += " " + std::to_string(*g_summary.now.score);
    }
    mad::event_animation_play(
        kind, mad::Importance::Medium,
        g_summary.label(mad::sky_alert_label_key(alert), mad::sky_alert_fallback(alert)), moment);
    // Shown as the least important reminder: any event due takes over.
    g_shown = {std::string(kSkyAlertKeyPrefix) + kind, mad::Importance::Low,
               mad::EventPhase::Reminder, false};
    g_shown_since_ms = millis();
}

// Fills every screen from a summary; the deck then picks the one to show.
void use_summary(const mad::Summary& summary) {
    const mad::Verdict before = g_summary.now.verdict;
    g_summary = summary;
    if (g_display_ok) {
        mad::hourly_screen_update(g_summary);
        mad::plan_screen_update(g_summary);
        mad::weather_screen_update(g_summary);
        mad::targets_screen_update(g_summary);
        mad::planets_screen_update(g_summary);
    }
    g_deck.set_summary(g_summary, millis());
    show_current_screen();
    // A change of verdict between two known values is worth a glance.
    const mad::Verdict after = g_summary.now.verdict;
    if (g_display_ok && before != mad::Verdict::Unknown && after != mad::Verdict::Unknown &&
        before != after) {
        MAD_LOGI(kTag, "verdict changed");
        mad::now_screen_pulse_verdict();
    }
    play_sky_alert(
        g_sky_watch.on_summary(g_summary, mad::clock_local_minutes(), mad::clock_now_unix()));
}

// The moment under an event's animation, as the server words it.
std::string moment_text(const mad::Event& event, const mad::EventStatus& status) {
    if (status.phase == mad::EventPhase::Reminder) {
        return mad::fill_placeholder(g_summary.label("in_minutes", "in {n} min"), "n",
                                     std::to_string(status.minutes_left));
    }
    if (status.phase == mad::EventPhase::Happening) {
        return g_summary.label("happening_now", "Happening now");
    }
    return mad::format_time(event.t, g_summary.time_format);
}

void play_event(const mad::Event& event, const mad::EventStatus& status, bool replay) {
    const std::string moment = moment_text(event, status);
    MAD_LOGI(kTag, "event animation: %s (%s)", event.kind.c_str(), moment.c_str());
    mad::event_animation_play(event.kind, event.importance, event.title, moment, event.bodies);
    g_shown = {mad::event_key(event), event.importance, status.phase, replay};
    g_shown_since_ms = millis();
}

// Keeps the shown animation in step with its event: live countdown, closed once it is over.
void update_shown_event(std::optional<int64_t> now) {
    if (!mad::event_animation_playing()) {
        if (!g_shown.key.empty()) {
            MAD_LOGI(kTag, "event animation closed by a tap: %s", g_shown.key.c_str());
            g_shown.key.clear();
        }
        return;
    }
    if (g_shown.key.rfind(kSkyAlertKeyPrefix, 0) == 0) {
        if (millis() - g_shown_since_ms >= kSkyAlertMs) {
            mad::event_animation_close();
            g_shown.key.clear();
        }
        return;
    }
    const mad::Event* shown = nullptr;
    for (const mad::Event& event : g_summary.events) {
        if (mad::event_key(event) == g_shown.key) {
            shown = &event;
        }
    }
    const mad::EventStatus status =
        shown != nullptr ? mad::event_status(*shown, now) : mad::EventStatus();
    const bool live =
        status.phase == mad::EventPhase::Reminder || status.phase == mad::EventPhase::Happening;
    // A replayed event that is not near yet closes by itself after a while.
    const bool replay_over = g_shown.replay && !live && millis() - g_shown_since_ms >= kReplayMs;
    if (shown == nullptr || status.phase == mad::EventPhase::Past || (!g_shown.replay && !live) ||
        replay_over) {
        MAD_LOGI(kTag, "event animation closed: %s (%s)", g_shown.key.c_str(),
                 shown == nullptr ? "no longer in the summary" : "over");
        mad::event_animation_close();
        g_shown.key.clear();
        return;
    }
    g_shown.phase = status.phase;
    mad::event_animation_set_moment(moment_text(*shown, status));
}

// An event reaching its reminder or its start shows its animation, which stays until the event is
// over or a tap closes it. A newly due moment replaces the one shown.
void check_alerts() {
    const std::optional<int64_t> now = mad::clock_now_unix();
    update_shown_event(now);  // First: a finished event frees the screen.
    const std::optional<mad::EventAlert> alert = g_alerts.poll(g_summary.events, now);
    if (!alert) {
        play_sky_alert(g_sky_watch.on_clock(g_summary, mad::clock_local_minutes(), now));
        return;
    }
    const mad::Event& event = g_summary.events[alert->index];
    if (mad::event_animation_playing() && !mad::takes_over(g_shown, event, alert->phase)) {
        return;  // Waits for the screen to be free.
    }
    g_alerts.played(event, alert->phase);
    play_event(event, mad::event_status(event, now), false);
}

// Long press on "Tonight": replays the animation of the next event (or the last one).
void replay_next_event() {
    const std::optional<int64_t> now = mad::clock_now_unix();
    const mad::Event* chosen = nullptr;
    for (const mad::Event& event : g_summary.events) {
        chosen = &event;
        if (mad::event_status(event, now).phase != mad::EventPhase::Past) {
            break;
        }
    }
    if (chosen != nullptr) {
        play_event(*chosen, mad::event_status(*chosen, now), true);
    }
}

// Touch: swipe left or tap for the next screen, swipe right for the previous one.
void on_screen_input(lv_event_t* event) {
    if (!paired_and_shown()) {
        return;
    }
    const lv_event_code_t code = lv_event_get_code(event);
    if (code == LV_EVENT_GESTURE) {
        const lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_active());
        if (dir == LV_DIR_LEFT) {
            apply(g_deck.next(millis()));
        } else if (dir == LV_DIR_RIGHT) {
            apply(g_deck.previous(millis()));
        }
        lv_indev_wait_release(lv_indev_active());  // No click after the swipe.
    } else if (code == LV_EVENT_SHORT_CLICKED) {
        apply(g_deck.next(millis()));
    } else if (code == LV_EVENT_LONG_PRESSED && g_deck.current() == mad::ScreenId::Tonight) {
        replay_next_event();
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
    if (!g_display_ok || !g_link_active || mad::portal_active()) {
        return;
    }
    if (g_link.stage() == mad::LinkStage::Paired) {
        mad::now_screen_set_problem(problem_text(g_link.problem(), false));
        show_current_screen();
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
    ++g_generation;
    g_in_flight = mad::LinkRequest::None;
    if (g_link_active) {
        g_link.begin(stored.token, millis());
        use_summary(mad::Summary());  // Every value "-" until the first summary.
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
    g_deck.set_carousel(g_display_settings ? g_display_settings->carousel_s : std::nullopt);
    update_brightness();
    use_summary(summary);
    log_heap("after summary");
}

// Hands the due request to the HTTP task, then acts on its answer when it comes back.
void poll_link() {
    mad::HttpResponse response;
    uint32_t generation = 0;
    if (!mad::http_worker_take(response, generation)) {
        if (g_in_flight == mad::LinkRequest::None && g_link_active && mad::wifi_connected()) {
            const mad::LinkRequest request = g_link.next_request(millis());
            if (request != mad::LinkRequest::None &&
                mad::http_worker_submit(g_server, g_link.build(request), g_generation)) {
                g_in_flight = request;
            }
        }
        return;
    }
    const mad::LinkRequest request = g_in_flight;
    g_in_flight = mad::LinkRequest::None;
    mad::clock_set_from_http_date(response.date);
    if (response.status >= 200 && response.status < 500) {
        mad::ota_confirm();  // The server answered: a version just installed is kept.
    }
    if (generation != g_generation || request == mad::LinkRequest::None) {
        return;  // Sent before start_link(): it belongs to the previous server or pairing.
    }

    switch (g_link.on_response(request, response, millis())) {
        case mad::LinkEvent::Paired:
            MAD_LOGI(kTag, "paired");
            mad::settings_save_token(g_link.token());
            use_summary(mad::Summary());  // Every value "-" until the first summary.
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

// --- Captive portal (ADR 0003 fallback) ------------------------------------------------------

void show_portal(const char* status) {
    if (g_display_ok) {
        mad::setup_screen_show_portal(g_portal_title, mad::portal_ssid(), mad::portal_password(),
                                      status);
    }
}

// The portal's progress, drawn at once: the work that follows blocks the loop.
void portal_progress(const char* text) {
    show_portal(text);
    render_now();
}

void open_portal(const char* title, bool manual = false) {
    g_portal_title = title;
    g_portal_manual = manual;
    g_portal_used_ms = millis();
    mad::event_animation_close();  // On the top layer: it would hide the portal.
    g_shown.key.clear();
    mad::portal_start(portal_progress);
    show_portal(nullptr);
}

// Opens the portal when the screen has no working Wi-Fi or no server, and closes it once both
// work: after a good form, or when the known network comes back with no phone on the portal.
void update_portal() {
    const bool connected = mad::wifi_connected();
    if (!mad::portal_active()) {
        if (connected) {
            g_offline_since_ms = 0;
            return;
        }
        if (g_offline_since_ms == 0) {
            g_offline_since_ms = millis() | 1;
        }
        if (millis() - g_offline_since_ms >= kPortalAfterOfflineMs) {
            MAD_LOGW(kTag, "Wi-Fi lost for %u s",
                     static_cast<unsigned>(kPortalAfterOfflineMs / 1000));
            open_portal("Wi-Fi lost");
        }
        return;
    }
    const mad::PortalResult result = mad::portal_poll();
    if (result.server) {
        start_link();  // The new address.
    }
    const bool submitted = result.wifi || result.server;
    if (mad::portal_has_client()) {
        g_portal_used_ms = millis();
    }
    const bool manual_waiting =
        g_portal_manual && !submitted && millis() - g_portal_used_ms < kManualPortalMs;
    if (!mad::wifi_connected() || !g_link_active || result.server_failed || manual_waiting ||
        (!submitted && mad::portal_has_client())) {
        if (submitted) {
            show_portal(nullptr);  // The page says what is missing.
        }
        return;
    }
    mad::portal_stop();
    g_offline_since_ms = 0;
    g_portal_manual = false;
    show_link_state();
}

// Asks the stored network again while it is lost, portal open or not: the core's auto-reconnect
// can give up, and the portal closes only once the network answers.
void keep_wifi() {
    const bool connected = mad::wifi_connected();
    if (connected && !g_wifi_was_connected && !g_link_active) {
        start_link();  // Wi-Fi missing at boot: the server link starts now, so the portal closes.
    }
    g_wifi_was_connected = connected;
    if (!g_wifi_retry.due(connected, mad::portal_has_client(), millis())) {
        return;
    }
    const mad::StoredSettings stored = mad::settings_load();
    if (!stored.wifi_ssid.empty()) {
        mad::wifi_reconnect(stored.wifi_ssid, stored.wifi_password);
    }
}

// PLUS held: opens the portal to change the Wi-Fi or the server; held again, closes it.
void toggle_portal() {
    if (!mad::portal_active()) {
        open_portal("Change Wi-Fi or server", true);
    } else if (g_portal_manual && mad::wifi_connected() && g_link_active) {
        mad::portal_stop();
        g_portal_manual = false;
        show_link_state();
    }
}

// --- Updates over the air (ADR 0007) ---------------------------------------------------------

// A restart now would not cut anything short: no plan running, no event on screen, no portal.
bool update_moment() {
    const bool plan_running =
        g_summary.plan.has_value() && g_summary.plan->state == mad::PlanState::InProgress;
    return !plan_running && !mad::event_animation_playing() && !mad::portal_active();
}

void restart_into_update() {
    MAD_LOGI(kTag, "restarting into %s", g_update_ready.c_str());
    if (g_display_ok) {
        mad::event_animation_close();  // On the top layer: it would hide the message.
        mad::setup_screen_show_update(label("update_title", "Updating"), g_update_ready,
                                      label("update_restarting", "Restarting..."));
        render_now();
        delay(1500);
    }
    ESP.restart();
}

// Looks for an update once a day (soon after boot first), then restarts into it: at once when the
// first look since boot found it (unplugging the screen forces an update), else at a quiet moment.
void update_ota() {
    mad::OtaResult result;
    if (mad::ota_poll(result)) {
        g_ota_looking = false;
        g_ota_schedule.checked(millis(), result.reached);
        if (result.ready) {
            g_update_ready = result.version;
            g_update_at_once = g_ota_first_look;
        }
    }
    if (!g_update_ready.empty()) {
        if (g_update_at_once || update_moment()) {
            restart_into_update();
        }
        return;
    }
    if (g_ota_looking || !g_link_active || !mad::wifi_connected() || mad::portal_active() ||
        mad::ota_pending_verify() || !g_ota_schedule.due(millis())) {
        return;
    }
    g_ota_first_look = g_ota_schedule.first();
    g_ota_looking = mad::ota_start(g_server);
    if (!g_ota_looking) {
        g_ota_schedule.checked(millis(), false);
    }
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
    if (event.button == Button::Plus && is_long) {
        toggle_portal();
    }
    // PLUS and MINUS step through the screens, like a swipe.
    if (!is_long && paired_and_shown()) {
        if (event.button == Button::Plus) {
            apply(g_deck.next(millis()));
        } else if (event.button == Button::Minus) {
            apply(g_deck.previous(millis()));
        }
    }
}

}  // namespace

void setup() {
    mad::power_init();  // First: keeps the board on when it runs on battery.

    Serial.begin(115200);
    MAD_LOGI(kTag, "MyAstroDisplay %s (API v%d)", MAD_FIRMWARE_VERSION, MAD_API_VERSION);

    mad::buttons_init(millis());
    mad::settings_begin();
    const bool rolled_back = mad::ota_begin(millis());
    g_ota_schedule = mad::OtaSchedule(millis(), rolled_back);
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
        lv_obj_add_event_cb(mad::now_screen_create(), on_screen_input, LV_EVENT_ALL, nullptr);
        mad::night_screens_create(on_screen_input);
        mad::sky_screen_create(on_screen_input);
        mad::forecast_screens_create(on_screen_input);
        mad::sky_objects_screens_create(on_screen_input);
        mad::setup_screen_show(stored.wifi_ssid.empty() ? mad::SetupStage::NeedWifi
                                                        : mad::SetupStage::ConnectingWifi);
        render_now();  // Draw the first frame before lighting the panel.
        update_brightness();
    } else {
        MAD_LOGE(kTag, "display init failed, nothing will be shown");
    }
    log_heap("screens built");

    mad::wifi_begin();
    mad::http_worker_begin();
    if (!stored.wifi_ssid.empty()) {
        mad::wifi_connect(stored.wifi_ssid, stored.wifi_password, kWifiTimeoutMs);
    }
    show_setup_state();
    render_now();
    while (g_display_ok && millis() < kBootScreenMs) {  // Time to read the version.
        render_now();
        delay(20);
    }
    if (mad::wifi_connected()) {
        start_link();
    }
    if (!mad::wifi_connected()) {
        open_portal(stored.wifi_ssid.empty() ? "Wi-Fi setup" : "Wi-Fi not found");
    } else if (!g_link_active) {
        open_portal("MyAstroBoard address");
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
    keep_wifi();
    update_portal();
    poll_link();
    mad::ota_check_rollback(millis());
    update_ota();
    if (paired_and_shown()) {
        apply(g_deck.tick(millis()));
        if (millis() - g_alert_checked_ms >= kAlertCheckMs) {
            g_alert_checked_ms = millis();
            check_alerts();
        }
        if (millis() - g_countdown_refreshed_ms >= kCountdownRefreshMs) {
            g_countdown_refreshed_ms = millis();
            if (g_deck.current() == mad::ScreenId::Tonight) {
                mad::tonight_screen_update(g_summary, mad::clock_now_unix());
            } else if (g_deck.current() == mad::ScreenId::Sky) {
                mad::sky_screen_update(g_summary, mad::clock_now_unix());  // The present moves.
            }
        }
    }
    if (millis() - g_brightness_checked_ms >= kBrightnessCheckMs) {
        g_brightness_checked_ms = millis();
        update_brightness();
    }
    render_now();
    delay(5);
}
