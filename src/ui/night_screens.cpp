// MyAstroDisplay - the night screens: "Hour by hour", "Tonight" and "Plan". 240x240 each.
#include "night_screens.h"

#include <algorithm>
#include <string>
#include <vector>

#include "event_status.h"
#include "fonts.h"
#include "format.h"
#include "ui_style.h"

namespace mad {
namespace {

constexpr int32_t kWidth = 240;
constexpr int32_t kMargin = 8;
constexpr int32_t kContentWidth = kWidth - 2 * kMargin;

// --- Hour by hour ---------------------------------------------------------------------------

constexpr std::size_t kBars = 12;
constexpr int32_t kBarSlot = 19;  // 12 x 19 = 228 px.
constexpr int32_t kBarWidth = 13;
constexpr int32_t kBarsTop = 82;
constexpr int32_t kBarsHeight = 120;
constexpr int32_t kUnknownBarHeight = 3;
constexpr int32_t kNightStripHeight = 4;
constexpr int32_t kNightStripGap = 3;

struct Hourly {
    lv_obj_t* screen = nullptr;
    lv_obj_t* title = nullptr;
    lv_obj_t* tonight = nullptr;
    lv_obj_t* window = nullptr;
    lv_obj_t* marks[kBars] = {};  // Under each bar: night or day, the width of the bar.
    lv_obj_t* bars[kBars] = {};
    lv_obj_t* hours[kBars / 3] = {};  // One time label every 3 bars.
};

Hourly g_hourly;

// Left edge of bar i: the bars are centred on the screen, each in the middle of its slot.
int32_t bar_x(std::size_t i) {
    const int32_t first_slot = (kWidth - static_cast<int32_t>(kBars) * kBarSlot) / 2;
    return first_slot + static_cast<int32_t>(i) * kBarSlot + (kBarSlot - kBarWidth) / 2;
}

lv_obj_t* make_rect(lv_obj_t* parent) {
    lv_obj_t* rect = lv_obj_create(parent);
    lv_obj_remove_style_all(rect);
    lv_obj_set_style_bg_opa(rect, LV_OPA_COVER, 0);
    lv_obj_set_clickable(rect, false);
    return rect;
}

void create_hourly() {
    Hourly& h = g_hourly;
    h.screen = make_screen(kColorBackground);
    h.title = make_label(h.screen, &mad_font_14, kContentWidth, kColorMuted);
    lv_obj_align(h.title, LV_ALIGN_TOP_MID, 0, 8);
    h.tonight = make_label(h.screen, &mad_font_20, kContentWidth, kColorText);
    lv_obj_align(h.tonight, LV_ALIGN_TOP_MID, 0, 26);
    h.window = make_label(h.screen, &mad_font_14, kContentWidth, kColorMuted);
    lv_obj_align(h.window, LV_ALIGN_TOP_MID, 0, 52);

    for (std::size_t i = 0; i < kBars; ++i) {
        h.bars[i] = make_rect(h.screen);
        lv_obj_set_style_radius(h.bars[i], 2, 0);
        lv_obj_set_width(h.bars[i], kBarWidth);
        lv_obj_set_x(h.bars[i], bar_x(i));
    }
    for (std::size_t i = 0; i < kBars; ++i) {
        h.marks[i] = make_rect(h.screen);
        lv_obj_set_style_radius(h.marks[i], kNightStripHeight / 2, 0);
        lv_obj_set_size(h.marks[i], kBarWidth, kNightStripHeight);
        lv_obj_set_pos(h.marks[i], bar_x(i), kBarsTop + kBarsHeight + kNightStripGap);
    }

    // Each time label centred under its bar (every third one).
    constexpr int32_t kTickWidth = 3 * kBarSlot;
    for (std::size_t i = 0; i < kBars / 3; ++i) {
        h.hours[i] = make_label(h.screen, &mad_font_14, kTickWidth, kColorMuted);
        lv_obj_set_pos(h.hours[i], bar_x(i * 3) + kBarWidth / 2 - kTickWidth / 2,
                       kBarsTop + kBarsHeight + kNightStripGap + kNightStripHeight + 4);
    }
}

// "18:00" -> "18" in 24 h; the 12 h form keeps its suffix ("6 PM").
std::string hour_tick(const std::string& t, const std::string& time_format) {
    std::string text = format_time(t, time_format);
    if (time_format == "12h") {
        const std::size_t colon = text.find(':');
        if (colon != std::string::npos && colon + 3 <= text.size()) {
            text.erase(colon, 3);
        }
        return text;
    }
    return text.substr(0, 2);
}

// --- Tonight ----------------------------------------------------------------------------------

constexpr std::size_t kEventRows = 4;
constexpr int32_t kRowTop = 34;
constexpr int32_t kRowHeight = 50;
constexpr int32_t kDotSize = 10;
constexpr int32_t kStatusGap = 8;        // Between the time and the status.
constexpr int32_t kStatusMinWidth = 60;  // Even next to a long time.

struct EventRow {
    lv_obj_t* dot = nullptr;
    lv_obj_t* time = nullptr;
    lv_obj_t* status = nullptr;
    lv_obj_t* title = nullptr;
};

struct Tonight {
    lv_obj_t* screen = nullptr;
    lv_obj_t* title = nullptr;
    EventRow rows[kEventRows];
};

Tonight g_tonight;

void create_tonight() {
    Tonight& t = g_tonight;
    t.screen = make_screen(kColorBackground);
    t.title = make_label(t.screen, &mad_font_14, kContentWidth, kColorMuted);
    lv_obj_align(t.title, LV_ALIGN_TOP_MID, 0, 8);
    for (std::size_t i = 0; i < kEventRows; ++i) {
        EventRow& row = t.rows[i];
        const int32_t y = kRowTop + static_cast<int32_t>(i) * kRowHeight;
        row.dot = make_rect(t.screen);
        lv_obj_set_size(row.dot, kDotSize, kDotSize);
        lv_obj_set_style_radius(row.dot, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_pos(row.dot, kMargin + 2, y + 8);

        row.time = make_label(t.screen, &mad_font_20, 90, kColorText);
        lv_obj_set_width(row.time, LV_SIZE_CONTENT);  // The status takes the rest of the line.
        lv_obj_set_pos(row.time, kMargin + 20, y);

        // Width and position follow the time, once known; a status still too long scrolls.
        row.status = make_label(t.screen, &mad_font_14, kStatusMinWidth, kColorWarning);
        lv_obj_set_style_text_align(row.status, LV_TEXT_ALIGN_RIGHT, 0);
        lv_label_set_long_mode(row.status, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
        lv_obj_set_y(row.status, y + 4);

        row.title = make_label(t.screen, &mad_font_14, kContentWidth - 20, kColorText);
        lv_obj_set_style_text_align(row.title, LV_TEXT_ALIGN_LEFT, 0);
        // A long title scrolls slowly rather than losing its end.
        lv_label_set_long_mode(row.title, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
        lv_obj_set_pos(row.title, kMargin + 20, y + 24);
    }
}

// --- Plan -------------------------------------------------------------------------------------

struct PlanWidgets {
    lv_obj_t* screen = nullptr;
    lv_obj_t* title = nullptr;
    lv_obj_t* name = nullptr;
    lv_obj_t* target = nullptr;
    lv_obj_t* target_ends = nullptr;
    lv_obj_t* progress = nullptr;
    lv_obj_t* targets = nullptr;
    lv_obj_t* next = nullptr;
    lv_obj_t* ends = nullptr;
};

PlanWidgets g_plan;
std::string g_plan_target;  // The target shown, to notice the plan moving on.
lv_obj_t* g_plan_ring = nullptr;

void set_x_exec(void* var, int32_t v) {
    lv_obj_set_x(static_cast<lv_obj_t*>(var), v);
}

void plan_ring_exec(void* var, int32_t v) {
    auto* ring = static_cast<lv_obj_t*>(var);
    lv_obj_set_size(ring, v, v * 2 / 5);
    lv_obj_align_to(ring, g_plan.target, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_border_opa(ring, static_cast<lv_opa_t>(255 - (v - 60) * 255 / 160), 0);
}

// The plan moved on: the new target slides in from the right and a ring spreads around it.
void animate_next_target() {
    lv_anim_t slide;
    lv_anim_init(&slide);
    lv_anim_set_var(&slide, g_plan.target);
    lv_anim_set_exec_cb(&slide, set_x_exec);
    lv_anim_set_values(&slide, kWidth, 0);
    lv_anim_set_duration(&slide, 600);
    lv_anim_set_path_cb(&slide, lv_anim_path_ease_out);
    lv_anim_start(&slide);

    lv_anim_t ring;
    lv_anim_init(&ring);
    lv_anim_set_var(&ring, g_plan_ring);
    lv_anim_set_exec_cb(&ring, plan_ring_exec);
    lv_anim_set_values(&ring, 60, 220);
    lv_anim_set_duration(&ring, 1100);
    lv_anim_set_delay(&ring, 450);
    lv_anim_set_repeat_count(&ring, 2);
    lv_anim_start(&ring);
}

void create_plan() {
    PlanWidgets& p = g_plan;
    p.screen = make_screen(kColorBackground);
    p.title = make_label(p.screen, &mad_font_14, kContentWidth, kColorMuted);
    lv_obj_align(p.title, LV_ALIGN_TOP_MID, 0, 8);
    p.name = make_label(p.screen, &mad_font_14, kContentWidth, kColorText);
    lv_obj_align(p.name, LV_ALIGN_TOP_MID, 0, 28);
    p.target = make_label(p.screen, &mad_font_32, kContentWidth, 0xFFFFFF);
    lv_obj_align(p.target, LV_ALIGN_TOP_MID, 0, 56);
    g_plan_ring = lv_obj_create(p.screen);
    lv_obj_remove_style_all(g_plan_ring);
    lv_obj_set_style_radius(g_plan_ring, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(g_plan_ring, 2, 0);
    lv_obj_set_style_border_color(g_plan_ring, verdict_color(Verdict::Go), 0);
    lv_obj_set_style_border_opa(g_plan_ring, LV_OPA_TRANSP, 0);
    lv_obj_set_clickable(g_plan_ring, false);
    p.target_ends = make_label(p.screen, &mad_font_14, kContentWidth, kColorMuted);
    lv_obj_align(p.target_ends, LV_ALIGN_TOP_MID, 0, 98);

    p.progress = lv_bar_create(p.screen);
    lv_obj_set_size(p.progress, kContentWidth - 16, 10);
    lv_obj_align(p.progress, LV_ALIGN_TOP_MID, 0, 128);
    lv_bar_set_range(p.progress, 0, 100);
    lv_obj_set_style_bg_color(p.progress, lv_color_hex(kColorTrack), LV_PART_MAIN);
    lv_obj_set_style_bg_color(p.progress, verdict_color(Verdict::Go), LV_PART_INDICATOR);
    p.targets = make_label(p.screen, &mad_font_14, kContentWidth, kColorMuted);
    lv_obj_align(p.targets, LV_ALIGN_TOP_MID, 0, 144);

    p.next = make_label(p.screen, &mad_font_20, kContentWidth, kColorText);
    lv_obj_align(p.next, LV_ALIGN_TOP_MID, 0, 170);
    p.ends = make_label(p.screen, &mad_font_14, kContentWidth, kColorMuted);
    lv_obj_align(p.ends, LV_ALIGN_TOP_MID, 0, 204);
}

std::string or_unknown(const std::string& text) {
    return text.empty() ? std::string(kUnknownValue) : text;
}

}  // namespace

void night_screens_create(lv_event_cb_t on_input) {
    create_hourly();
    create_tonight();
    create_plan();
    for (lv_obj_t* screen : {g_hourly.screen, g_tonight.screen, g_plan.screen}) {
        lv_obj_add_event_cb(screen, on_input, LV_EVENT_ALL, nullptr);
    }
}

void hourly_screen_update(const Summary& summary) {
    Hourly& h = g_hourly;
    lv_label_set_text(h.title, summary.label("hourly", "Hour by hour"));
    const TonightConditions& tonight = summary.tonight;
    const std::string line =
        std::string(summary.label("tonight", "Tonight")) + "  " + format_number(tonight.score);
    lv_label_set_text(h.tonight, line.c_str());
    std::string window;
    if (!tonight.best_start.empty() && !tonight.best_end.empty()) {
        window = std::string(summary.label("best_window", "Best window")) + "  " +
                 format_time(tonight.best_start, summary.time_format) + "-" +
                 format_time(tonight.best_end, summary.time_format);
    }
    lv_label_set_text(h.window, window.c_str());

    for (std::size_t i = 0; i < kBars; ++i) {
        const bool present = i < summary.hourly.size();
        const HourlyBar bar = present ? summary.hourly[i] : HourlyBar();
        lv_obj_set_style_bg_opa(h.bars[i], bar.night ? LV_OPA_COVER : LV_OPA_40, 0);
        lv_obj_set_style_bg_color(h.marks[i], lv_color_hex(bar.night ? kColorNight : kColorDay), 0);
        lv_obj_set_hidden(h.marks[i], !present);
        const int32_t height =
            bar.score ? std::max<int32_t>(kUnknownBarHeight,
                                          std::clamp(*bar.score, 0, 100) * kBarsHeight / 100)
                      : kUnknownBarHeight;
        lv_obj_set_height(h.bars[i], height);
        lv_obj_set_y(h.bars[i], kBarsTop + kBarsHeight - height);
        lv_obj_set_style_bg_color(h.bars[i], verdict_color(verdict_of_score(bar.score)), 0);
        if (present) {
            lv_obj_set_hidden(h.bars[i], false);
        } else {
            lv_obj_set_hidden(h.bars[i], true);
        }
    }
    for (std::size_t i = 0; i < kBars / 3; ++i) {
        const std::size_t bar = i * 3;
        lv_label_set_text(h.hours[i],
                          bar < summary.hourly.size()
                              ? hour_tick(summary.hourly[bar].t, summary.time_format).c_str()
                              : "");
    }
}

void hourly_screen_show() {
    show_screen(g_hourly.screen);
}

void tonight_screen_update(const Summary& summary, std::optional<int64_t> now_unix) {
    Tonight& t = g_tonight;
    lv_label_set_text(t.title, summary.label("events", "Tonight's events"));

    // Past events give their row to the coming ones; they show only if nothing else is left.
    std::vector<const Event*> shown;
    for (const Event& event : summary.events) {
        if (event_status(event, now_unix).phase != EventPhase::Past) {
            shown.push_back(&event);
        }
    }
    for (auto it = summary.events.rbegin();
         it != summary.events.rend() && shown.size() < kEventRows; ++it) {
        if (event_status(*it, now_unix).phase == EventPhase::Past) {
            shown.insert(shown.begin(), &*it);
        }
    }

    for (std::size_t i = 0; i < kEventRows; ++i) {
        EventRow& row = t.rows[i];
        lv_obj_t* parts[] = {row.dot, row.time, row.status, row.title};
        if (i >= shown.size()) {
            for (lv_obj_t* part : parts) {
                lv_obj_set_hidden(part, true);
            }
            continue;
        }
        for (lv_obj_t* part : parts) {
            lv_obj_set_hidden(part, false);
        }
        const Event& event = *shown[i];
        const EventStatus status = event_status(event, now_unix);
        lv_obj_set_style_bg_color(row.dot, importance_color(event.importance), 0);
        lv_label_set_text(row.time, format_time(event.t, summary.time_format).c_str());
        lv_label_set_text(row.title, event.title.empty() ? kUnknownValue : event.title.c_str());

        std::string state;
        if (status.phase == EventPhase::Reminder) {
            state = fill_placeholder(summary.label("in_minutes", "in {n} min"), "n",
                                     std::to_string(status.minutes_left));
        } else if (status.phase == EventPhase::Happening) {
            state = summary.label("happening_now", "Happening now");
        }
        // "22:30" leaves more room than "10:30 PM": the status gets all of it.
        lv_obj_update_layout(row.time);
        const int32_t time_end = lv_obj_get_x(row.time) + lv_obj_get_width(row.time);
        const int32_t status_width =
            std::max(kStatusMinWidth, kWidth - kMargin - kStatusGap - time_end);
        lv_obj_set_width(row.status, status_width);
        lv_obj_set_x(row.status, kWidth - kMargin - status_width);
        lv_label_set_text(row.status, state.c_str());

        const lv_opa_t opa = status.phase == EventPhase::Past ? LV_OPA_40 : LV_OPA_COVER;
        for (lv_obj_t* part : parts) {
            lv_obj_set_style_opa(part, opa, 0);
        }
    }
}

void tonight_screen_show() {
    show_screen(g_tonight.screen);
}

void plan_screen_update(const Summary& summary) {
    PlanWidgets& p = g_plan;
    if (!summary.plan) {
        return;  // The deck does not show this screen without a plan.
    }
    const Plan& plan = *summary.plan;
    const bool running = plan.state == PlanState::InProgress;
    const std::string& tf = summary.time_format;

    std::string title = running ? summary.label("plan", "Plan in progress")
                                : summary.label("plan_upcoming", "Upcoming plan");
    if (plan.others > 0) {
        title += "  +" + std::to_string(plan.others);
    }
    lv_label_set_text(p.title, title.c_str());

    std::string name = or_unknown(plan.name);
    if (!plan.location_name.empty()) {
        name += " - " + plan.location_name;
    }
    lv_label_set_text(p.name, name.c_str());
    lv_label_set_text(p.target, or_unknown(plan.target).c_str());
    // A running plan whose target changed: it moved on.
    if (running && !g_plan_target.empty() && !plan.target.empty() && plan.target != g_plan_target) {
        animate_next_target();
    }
    g_plan_target = running ? plan.target : std::string();

    // Running: when the current target ends. Upcoming: when the plan starts.
    const std::string when =
        running
            ? std::string(summary.label("ends", "Ends")) + " " + format_time(plan.target_ends, tf)
            : std::string(summary.label("starts", "Starts")) + " " + format_time(plan.starts, tf);
    lv_label_set_text(p.target_ends, when.c_str());

    lv_bar_set_value(p.progress, std::clamp(plan.progress_pct.value_or(0), 0, 100), LV_ANIM_ON);
    if (plan.targets_done && plan.targets_total) {
        std::string targets = summary.label("targets", "{done}/{total} targets");
        targets = fill_placeholder(targets, "done", std::to_string(*plan.targets_done));
        targets = fill_placeholder(targets, "total", std::to_string(*plan.targets_total));
        lv_label_set_text(p.targets, targets.c_str());
    } else {
        lv_label_set_text(p.targets, kUnknownValue);
    }

    const std::string next = plan.next.empty()
                                 ? std::string()
                                 : std::string(summary.label("next", "Next")) + ": " + plan.next;
    lv_label_set_text(p.next, next.c_str());
    const std::string ends =
        std::string(summary.label("ends", "Ends")) + " " + format_time(plan.ends, tf);
    lv_label_set_text(p.ends, ends.c_str());
}

void plan_screen_show() {
    show_screen(g_plan.screen);
}

}  // namespace mad
