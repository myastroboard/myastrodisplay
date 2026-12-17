// MyAstroDisplay - "Targets", "Planets" and "Coming up". 240x240 each.
#include "sky_objects_screens.h"

#include <string>

#include "fonts.h"
#include "format.h"
#include "ui_style.h"

namespace mad {
namespace {

constexpr int32_t kWidth = 240;
constexpr int32_t kMargin = 8;
constexpr int32_t kContentWidth = kWidth - 2 * kMargin;
constexpr const char* kDot = "  \xC2\xB7  ";  // U+00B7 between two parts of a line.

lv_obj_t* make_left_label(lv_obj_t* parent, const lv_font_t* font, int32_t width, uint32_t color) {
    lv_obj_t* label = make_label(parent, font, width, color);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_LEFT, 0);
    return label;
}

void glow(lv_obj_t* obj, uint32_t color, int32_t width) {
    lv_obj_set_style_shadow_width(obj, width, 0);
    lv_obj_set_style_shadow_color(obj, lv_color_hex(color), 0);
    lv_obj_set_style_shadow_opa(obj, LV_OPA_60, 0);
}

lv_obj_t* place(lv_obj_t* obj, int32_t cx, int32_t cy) {
    lv_obj_set_pos(obj, cx - lv_obj_get_style_width(obj, LV_PART_MAIN) / 2,
                   cy - lv_obj_get_style_height(obj, LV_PART_MAIN) / 2);
    return obj;
}

lv_obj_t* ring(lv_obj_t* parent, int32_t size, int32_t width, uint32_t color) {
    lv_obj_t* obj = make_disc(parent, size, color);
    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(obj, width, 0);
    lv_obj_set_style_border_color(obj, lv_color_hex(color), 0);
    return obj;
}

// --- Targets ----------------------------------------------------------------------------------

constexpr std::size_t kTargetRows = 3;
constexpr int32_t kTargetTop = 30;
constexpr int32_t kTargetRowHeight = 68;
constexpr int32_t kIconSize = 30;
constexpr int32_t kTextX = kMargin + kIconSize + 8;
constexpr int32_t kTextWidth = kWidth - kMargin - kTextX;
constexpr int32_t kMagnitudeWidth = 72;

struct TargetRow {
    lv_obj_t* icon = nullptr;  // Rebuilt for each target: its children draw the type.
    lv_obj_t* name = nullptr;
    lv_obj_t* magnitude = nullptr;
    lv_obj_t* kind = nullptr;
    lv_obj_t* detail = nullptr;
};

struct TargetsWidgets {
    lv_obj_t* screen = nullptr;
    lv_obj_t* title = nullptr;
    TargetRow rows[kTargetRows];
};

TargetsWidgets g_targets;

// A small picture of the object's type, in a kIconSize box; an unknown type gets a plain ring.
void draw_target_icon(lv_obj_t* box, const std::string& type) {
    lv_obj_clean(box);
    constexpr int32_t c = kIconSize / 2;
    if (type == "galaxy" || type == "galaxy_group") {
        const bool group = type == "galaxy_group";
        lv_obj_t* arms = make_disc(box, group ? 16 : 28, 0xC9B8FF);
        lv_obj_set_height(arms, group ? 7 : 10);
        lv_obj_set_style_bg_opa(arms, LV_OPA_70, 0);
        glow(arms, 0x9C86FF, 10);
        place(arms, group ? c - 5 : c, group ? c - 5 : c);
        place(make_disc(box, 5, 0xFFFFFF), group ? c - 5 : c, group ? c - 5 : c);
        if (group) {
            lv_obj_t* other = make_disc(box, 14, 0xC9B8FF);
            lv_obj_set_height(other, 6);
            lv_obj_set_style_bg_opa(other, LV_OPA_70, 0);
            place(other, c + 6, c + 7);
        }
    } else if (type == "nebula" || type == "cluster_nebula") {
        lv_obj_t* cloud = make_disc(box, 22, 0xE06C9F);
        lv_obj_set_style_bg_opa(cloud, LV_OPA_50, 0);
        glow(cloud, 0xE06C9F, 16);
        place(cloud, c, c);
        if (type == "cluster_nebula") {
            const int32_t stars[][2] = {{-5, -4}, {4, -2}, {-1, 5}, {6, 6}};
            for (const auto& star : stars) {
                place(make_disc(box, 3, 0xFFFFFF), c + star[0], c + star[1]);
            }
        }
    } else if (type == "dark_nebula") {
        lv_obj_t* cloud = make_disc(box, 22, 0x2A2F3D);
        lv_obj_set_style_border_width(cloud, 1, 0);
        lv_obj_set_style_border_color(cloud, lv_color_hex(0x6A7284), 0);
        place(cloud, c, c);
    } else if (type == "planetary_nebula") {
        lv_obj_t* shell = ring(box, 20, 3, 0x5FE0C8);
        glow(shell, 0x5FE0C8, 10);
        place(shell, c, c);
        place(make_disc(box, 4, 0xFFFFFF), c, c);
    } else if (type == "supernova_remnant") {
        lv_obj_t* shell = ring(box, 24, 2, 0xFF8A5C);
        glow(shell, 0xFF8A5C, 8);
        place(shell, c, c);
    } else if (type == "open_cluster") {
        const int32_t stars[][2] = {{-8, -6}, {2, -9}, {9, -2}, {-3, 2}, {6, 8}, {-9, 7}};
        for (const auto& star : stars) {
            place(make_disc(box, 4, 0xCFE3FF), c + star[0], c + star[1]);
        }
    } else if (type == "globular_cluster") {
        lv_obj_t* ball = make_disc(box, 16, 0xFFE7B0);
        glow(ball, 0xFFD27A, 14);
        place(ball, c, c);
    } else if (type == "star") {
        lv_obj_t* star = make_disc(box, 7, 0xFFFFFF);
        glow(star, 0xFFFFFF, 14);
        place(star, c, c);
    } else {
        place(ring(box, 18, 2, kColorMuted), c, c);
    }
}

void create_targets() {
    TargetsWidgets& t = g_targets;
    t.screen = make_screen(kColorBackground);
    t.title = make_label(t.screen, &mad_font_14, kContentWidth, kColorMuted);
    lv_obj_align(t.title, LV_ALIGN_TOP_MID, 0, 8);
    for (std::size_t i = 0; i < kTargetRows; ++i) {
        TargetRow& row = t.rows[i];
        const int32_t y = kTargetTop + static_cast<int32_t>(i) * kTargetRowHeight;
        row.icon = lv_obj_create(t.screen);
        lv_obj_remove_style_all(row.icon);
        lv_obj_set_size(row.icon, kIconSize, kIconSize);
        lv_obj_set_pos(row.icon, kMargin, y + 4);
        lv_obj_set_clickable(row.icon, false);
        row.name =
            make_left_label(t.screen, &mad_font_20, kTextWidth - kMagnitudeWidth, kColorText);
        lv_obj_set_pos(row.name, kTextX, y);
        row.magnitude = make_label(t.screen, &mad_font_14, kMagnitudeWidth, kColorMuted);
        lv_obj_set_style_text_align(row.magnitude, LV_TEXT_ALIGN_RIGHT, 0);
        lv_obj_set_pos(row.magnitude, kWidth - kMargin - kMagnitudeWidth, y + 4);
        row.kind = make_left_label(t.screen, &mad_font_14, kTextWidth, kColorMuted);
        lv_obj_set_pos(row.kind, kTextX, y + 24);
        row.detail = make_left_label(t.screen, &mad_font_14, kTextWidth, kColorText);
        lv_obj_set_pos(row.detail, kTextX, y + 42);
    }
}

// --- Planets ----------------------------------------------------------------------------------

constexpr std::size_t kPlanetRows = 4;
constexpr int32_t kPlanetTop = 32;
constexpr int32_t kPlanetRowHeight = 48;
constexpr int32_t kPlanetDisc = 18;
constexpr int32_t kAltitudeWidth = 56;

struct PlanetRow {
    lv_obj_t* disc = nullptr;
    lv_obj_t* name = nullptr;
    lv_obj_t* altitude = nullptr;
    lv_obj_t* times = nullptr;
};

struct PlanetsWidgets {
    lv_obj_t* screen = nullptr;
    lv_obj_t* title = nullptr;
    PlanetRow rows[kPlanetRows];
};

PlanetsWidgets g_planets;

// The colour a planet shows in a telescope, roughly; a key the firmware does not know is grey.
uint32_t planet_color(const std::string& key) {
    static const struct {
        const char* key;
        uint32_t color;
    } kColors[] = {{"mercury", 0xB5B0A8}, {"venus", 0xFFF1C9},  {"mars", 0xE0704A},
                   {"jupiter", 0xE0B98A}, {"saturn", 0xE8D08F}, {"uranus", 0x9FE3E8},
                   {"neptune", 0x6F8CFF}};
    for (const auto& entry : kColors) {
        if (key == entry.key) {
            return entry.color;
        }
    }
    return kColorMuted;
}

void create_planets() {
    PlanetsWidgets& p = g_planets;
    p.screen = make_screen(kColorBackground);
    p.title = make_label(p.screen, &mad_font_14, kContentWidth, kColorMuted);
    lv_obj_align(p.title, LV_ALIGN_TOP_MID, 0, 8);
    for (std::size_t i = 0; i < kPlanetRows; ++i) {
        PlanetRow& row = p.rows[i];
        const int32_t y = kPlanetTop + static_cast<int32_t>(i) * kPlanetRowHeight;
        row.disc = make_disc(p.screen, kPlanetDisc, kColorMuted);
        lv_obj_set_pos(row.disc, kMargin, y + 3);
        constexpr int32_t kNameX = kMargin + kPlanetDisc + 10;
        row.name = make_left_label(p.screen, &mad_font_20,
                                   kWidth - kMargin - kNameX - kAltitudeWidth, kColorText);
        lv_obj_set_pos(row.name, kNameX, y);
        row.altitude = make_label(p.screen, &mad_font_20, kAltitudeWidth, kColorText);
        lv_obj_set_style_text_align(row.altitude, LV_TEXT_ALIGN_RIGHT, 0);
        lv_obj_set_pos(row.altitude, kWidth - kMargin - kAltitudeWidth, y);
        row.times = make_left_label(p.screen, &mad_font_14, kWidth - kMargin - kNameX, kColorMuted);
        lv_obj_set_pos(row.times, kNameX, y + 25);
    }
}

// --- Coming up --------------------------------------------------------------------------------

constexpr std::size_t kUpcomingRows = 3;
constexpr int32_t kUpcomingTop = 34;
constexpr int32_t kUpcomingRowHeight = 64;
constexpr int32_t kUpcomingTextX = kMargin + 20;
constexpr int32_t kCountdownWidth = 80;

struct UpcomingRow {
    lv_obj_t* dot = nullptr;
    lv_obj_t* when = nullptr;
    lv_obj_t* countdown = nullptr;
    lv_obj_t* title = nullptr;
};

struct UpcomingWidgets {
    lv_obj_t* screen = nullptr;
    lv_obj_t* title = nullptr;
    UpcomingRow rows[kUpcomingRows];
};

UpcomingWidgets g_upcoming;

void create_upcoming() {
    UpcomingWidgets& u = g_upcoming;
    u.screen = make_screen(kColorBackground);
    u.title = make_label(u.screen, &mad_font_14, kContentWidth, kColorMuted);
    lv_obj_align(u.title, LV_ALIGN_TOP_MID, 0, 8);
    for (std::size_t i = 0; i < kUpcomingRows; ++i) {
        UpcomingRow& row = u.rows[i];
        const int32_t y = kUpcomingTop + static_cast<int32_t>(i) * kUpcomingRowHeight;
        row.dot = make_disc(u.screen, 10, kColorMuted);
        lv_obj_set_pos(row.dot, kMargin + 2, y + 8);
        row.when = make_left_label(u.screen, &mad_font_20,
                                   kWidth - kMargin - kUpcomingTextX - kCountdownWidth, kColorText);
        lv_obj_set_pos(row.when, kUpcomingTextX, y);
        row.countdown = make_label(u.screen, &mad_font_14, kCountdownWidth, kColorWarning);
        lv_obj_set_style_text_align(row.countdown, LV_TEXT_ALIGN_RIGHT, 0);
        lv_obj_set_pos(row.countdown, kWidth - kMargin - kCountdownWidth, y + 4);
        row.title =
            make_left_label(u.screen, &mad_font_14, kWidth - kMargin - kUpcomingTextX, kColorText);
        // A long title scrolls slowly rather than losing its end.
        lv_label_set_long_mode(row.title, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
        lv_obj_set_pos(row.title, kUpcomingTextX, y + 26);
    }
}

}  // namespace

void sky_objects_screens_create(lv_event_cb_t on_input) {
    create_targets();
    create_planets();
    create_upcoming();
    for (lv_obj_t* screen : {g_targets.screen, g_planets.screen, g_upcoming.screen}) {
        lv_obj_add_event_cb(screen, on_input, LV_EVENT_ALL, nullptr);
    }
}

void targets_screen_update(const Summary& summary) {
    TargetsWidgets& t = g_targets;
    lv_label_set_text(t.title, summary.label("targets_title", "Tonight's targets"));
    for (std::size_t i = 0; i < kTargetRows; ++i) {
        TargetRow& row = t.rows[i];
        const bool present = i < summary.targets.size();
        for (lv_obj_t* part : {row.icon, row.name, row.magnitude, row.kind, row.detail}) {
            lv_obj_set_hidden(part, !present);
        }
        if (!present) {
            continue;
        }
        const Target& target = summary.targets[i];
        draw_target_icon(row.icon, target.type);
        lv_label_set_text(row.name, target.name.c_str());
        std::string kind = target.type_label;
        if (!target.constellation.empty()) {
            kind += (kind.empty() ? "" : kDot) + target.constellation;
        }
        lv_label_set_text(row.kind, kind.c_str());
        std::string detail = format_degrees(target.max_alt);
        if (!target.best_time.empty()) {
            detail += kDot + fill_placeholder(summary.label("best_at", "best {time}"), "time",
                                              format_time(target.best_time, summary.time_format));
        }
        lv_label_set_text(row.detail, detail.c_str());
        const std::string magnitude =
            target.magnitude ? "mag " + format_decimal(target.magnitude, 1, summary.labels) : "";
        lv_label_set_text(row.magnitude, magnitude.c_str());
    }
}

void targets_screen_show() {
    show_screen(g_targets.screen);
}

void planets_screen_update(const Summary& summary) {
    PlanetsWidgets& p = g_planets;
    lv_label_set_text(p.title, summary.label("planets", "Planets"));
    const std::string& tf = summary.time_format;
    for (std::size_t i = 0; i < kPlanetRows; ++i) {
        PlanetRow& row = p.rows[i];
        const bool present = i < summary.planets.size();
        for (lv_obj_t* part : {row.disc, row.name, row.altitude, row.times}) {
            lv_obj_set_hidden(part, !present);
        }
        if (!present) {
            continue;
        }
        const Planet& planet = summary.planets[i];
        const uint32_t color = planet_color(planet.key);
        lv_obj_set_style_bg_color(row.disc, lv_color_hex(color), 0);
        glow(row.disc, color, 8);
        lv_label_set_text(row.name, planet.name.c_str());
        lv_label_set_text(row.altitude, format_degrees(planet.max_alt).c_str());
        const std::string times = std::string(summary.label("transit", "Transit")) + " " +
                                  format_time(planet.transit, tf) + kDot +
                                  format_time(planet.rise, tf) + " - " +
                                  format_time(planet.set, tf);
        lv_label_set_text(row.times, times.c_str());
    }
}

void planets_screen_show() {
    show_screen(g_planets.screen);
}

void upcoming_screen_update(const Summary& summary, std::optional<int64_t> today) {
    UpcomingWidgets& u = g_upcoming;
    lv_label_set_text(u.title, summary.label("upcoming", "Coming up"));
    for (std::size_t i = 0; i < kUpcomingRows; ++i) {
        UpcomingRow& row = u.rows[i];
        const bool present = i < summary.upcoming.size();
        for (lv_obj_t* part : {row.dot, row.when, row.countdown, row.title}) {
            lv_obj_set_hidden(part, !present);
        }
        if (!present) {
            continue;
        }
        const UpcomingEvent& event = summary.upcoming[i];
        lv_obj_set_style_bg_color(row.dot, importance_color(event.importance), 0);
        lv_label_set_text(row.when, event.day.day.c_str());
        lv_label_set_text(row.countdown, format_in_days(today, event.day.date, summary).c_str());
        // The time, when there is one, opens the title's line.
        std::string title = event.title.empty() ? std::string(kUnknownValue) : event.title;
        if (!event.t.empty()) {
            title = format_time(event.t, summary.time_format) + kDot + title;
        }
        lv_label_set_text(row.title, title.c_str());
    }
}

void upcoming_screen_show() {
    show_screen(g_upcoming.screen);
}

}  // namespace mad
