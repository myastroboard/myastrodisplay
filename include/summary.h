// MyAstroDisplay - the /summary payload (API v1), as far as the firmware uses it.
//
// Contract: MyAstroBoard docs/MYASTRODISPLAY_API.md. A JSON null or a missing value stays empty
// (std::nullopt) and is shown as "-", never as 0. Unknown fields are ignored.
// Times the screen shows stay as the server wrote them ("HH:MM", 24 h, location timezone).
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "display_settings.h"
#include "labels.h"
#include "sky_track.h"

namespace mad {

enum class Verdict { Go, Bof, NoGo, Unknown };

struct Location {
    std::string id;
    std::string name;
    std::string tz;        // IANA name, informative.
    std::string tz_posix;  // POSIX TZ rule for setenv("TZ"); empty when the server sends null.
};

struct NowConditions {
    std::optional<int> score;  // 0-100.
    Verdict verdict = Verdict::Unknown;
    std::optional<int> clouds_pct;
    std::optional<float> seeing;        // Pickering, 1 (worst) to 10 (best).
    std::optional<float> transparency;  // 0 (opaque) to 100 (perfect).
};

struct TonightConditions {
    std::optional<int> score;
    Verdict verdict = Verdict::Unknown;
    std::string best_start;  // "HH:MM", empty when unknown.
    std::string best_end;
};

// The next dusk and the next dawn, "HH:MM", empty when unknown or when the Sun does not get that
// low (polar summer).
struct Night {
    std::string sunset;
    std::string civil_dusk;
    std::string nautical_dusk;
    std::string astro_dusk;
    std::string astro_dawn;
    std::string nautical_dawn;
    std::string civil_dawn;
    std::string sunrise;
    std::string moon_rise;
    std::string moon_set;
};

struct HourlyBar {
    std::string t;             // "HH:MM".
    std::optional<int> score;  // 0-100; unknown for an hour without forecast.
    bool night = false;        // Between astronomical dusk and dawn.
};

// Rotation mode: one entry per location, the main one first.
struct RotationEntry {
    Location location;
    NowConditions now;
    TonightConditions tonight;
    Night night;  // The location's own times (no Moon times).
};

enum class Importance { Critical, High, Medium, Low };

struct Event {
    std::string t;              // "HH:MM".
    std::optional<int64_t> at;  // Unix seconds, from "at"; unknown when unreadable.
    std::string kind;           // Snake case ("iss_pass"...); unknown kinds are kept.
    std::string title;          // In the user's language.
    Importance importance = Importance::Low;
    std::optional<int> alert_min;  // Reminder this many minutes before "at".
};

enum class PlanState { Upcoming, InProgress };

struct Plan {
    PlanState state = PlanState::Upcoming;
    std::string name;  // The equipment combination.
    std::string location_name;
    std::string target;
    std::string starts;       // "HH:MM", when the server sends it (upcoming plans).
    std::string target_ends;  // "HH:MM".
    std::string next;
    std::string ends;  // "HH:MM".
    std::optional<int> progress_pct;
    std::optional<int> targets_total;
    std::optional<int> targets_done;
    int others = 0;  // Other plans tonight ("+1").
};

struct Summary {
    int api = 0;
    std::optional<int> next_poll_s;
    std::string language;
    std::string time_format;  // "auto", "12h" or "24h".
    Location location;
    NowConditions now;
    TonightConditions tonight;
    Night night;
    std::optional<int> moon_phase_pct;
    // Sun and Moon altitudes, top-level location only; empty from an older server.
    std::optional<SkyTrack> sky_track;
    std::vector<HourlyBar> hourly;
    std::vector<RotationEntry> rotation;  // Empty unless the screen rotates between locations.
    std::vector<Event> events;            // Soonest first.
    std::optional<Plan> plan;             // Empty: no plan tonight, the Plan screen is hidden.
    Labels labels;
    // Empty when the server sent no valid "display" block: firmware defaults apply.
    std::optional<DisplaySettings> display;

    // The translated label for key, or fallback (English) when the server did not send it.
    const char* label(const char* key, const char* fallback) const;
};

enum class ParseError { None, InvalidJson, NotAnObject, UnsupportedApi };

// The API version this parser reads.
constexpr int kSummaryApi = 1;

// Parses a /summary body into out. On error, out is left unchanged.
ParseError parse_summary(const char* json, std::size_t length, Summary& out);

const char* parse_error_name(ParseError error);

}  // namespace mad
