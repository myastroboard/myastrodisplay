// MyAstroDisplay - /summary parser.
#include "summary.h"

#include <ArduinoJson.h>

#include <cmath>
#include <cstring>
#include <utility>

#include "timestamps.h"

namespace mad {
namespace {

std::optional<int> opt_int(JsonVariantConst value) {
    if (value.is<long>()) {
        return static_cast<int>(value.as<long>());
    }
    if (value.is<double>()) {
        return static_cast<int>(std::lround(value.as<double>()));
    }
    return std::nullopt;
}

std::optional<float> opt_float(JsonVariantConst value) {
    if (value.is<double>() || value.is<long>()) {
        return value.as<float>();
    }
    return std::nullopt;
}

std::string str(JsonVariantConst value) {
    const char* text = value.as<const char*>();
    return text != nullptr ? std::string(text) : std::string();
}

// The most entries read from a list: more than the screens show, so a server bug cannot exhaust
// the memory.
constexpr std::size_t kMaxHourly = 24;
constexpr std::size_t kMaxRotation = 4;
constexpr std::size_t kMaxEvents = 6;
constexpr std::size_t kMaxBodies = 4;
constexpr std::size_t kMaxWeather = 12;
constexpr std::size_t kMaxNights = 7;
constexpr std::size_t kMaxTargets = 5;
constexpr std::size_t kMaxPlanets = 8;
constexpr std::size_t kMaxUpcoming = 5;

Verdict parse_verdict(JsonVariantConst value);

std::vector<std::optional<int>> parse_altitudes(JsonVariantConst list) {
    std::vector<std::optional<int>> samples;
    for (JsonVariantConst value : list.as<JsonArrayConst>()) {
        if (samples.size() == kMaxTrackSamples) {
            break;
        }
        const std::optional<int> degrees = opt_int(value);
        samples.push_back(degrees && *degrees >= -90 && *degrees <= 90 ? degrees : std::nullopt);
    }
    return samples;
}

// Empty when the block is missing (older server, data not ready) or unusable.
std::optional<SkyTrack> parse_sky_track(JsonObjectConst block) {
    if (block.isNull()) {
        return std::nullopt;
    }
    SkyTrack track;
    const std::optional<int64_t> start = parse_iso_datetime(str(block["start"]));
    const std::optional<int> step = opt_int(block["step_min"]);
    if (!start || !step || *step <= 0 || *step > 180) {
        return std::nullopt;
    }
    track.start_at = *start;
    track.step_min = *step;
    track.sun = parse_altitudes(block["sun"]);
    track.moon = parse_altitudes(block["moon"]);
    if (track.sun.size() < 2) {
        return std::nullopt;
    }
    return track;
}

Location parse_location(JsonObjectConst block) {
    Location location;
    location.id = str(block["id"]);
    location.name = str(block["name"]);
    location.tz = str(block["tz"]);
    location.tz_posix = str(block["tz_posix"]);
    return location;
}

NowConditions parse_now(JsonObjectConst block) {
    NowConditions now;
    now.score = opt_int(block["score"]);
    now.verdict = parse_verdict(block["verdict"]);
    now.clouds_pct = opt_int(block["clouds_pct"]);
    now.seeing = opt_float(block["seeing"]);
    now.transparency = opt_float(block["transparency"]);
    return now;
}

Night parse_night(JsonObjectConst block) {
    Night night;
    night.sunset = str(block["sunset"]);
    night.civil_dusk = str(block["civil_dusk"]);
    night.nautical_dusk = str(block["nautical_dusk"]);
    night.astro_dusk = str(block["astro_dusk"]);
    night.astro_dawn = str(block["astro_dawn"]);
    night.nautical_dawn = str(block["nautical_dawn"]);
    night.civil_dawn = str(block["civil_dawn"]);
    night.sunrise = str(block["sunrise"]);
    return night;
}

TonightConditions parse_tonight(JsonObjectConst block) {
    TonightConditions tonight;
    tonight.score = opt_int(block["score"]);
    tonight.verdict = parse_verdict(block["verdict"]);
    tonight.best_start = str(block["best_start"]);
    tonight.best_end = str(block["best_end"]);
    return tonight;
}

Importance parse_importance(const std::string& value) {
    if (value == "critical") {
        return Importance::Critical;
    }
    if (value == "high") {
        return Importance::High;
    }
    if (value == "medium") {
        return Importance::Medium;
    }
    return Importance::Low;
}

// A date the firmware cannot read is no date: nothing.
std::optional<DayRef> parse_day(JsonVariantConst value) {
    DayRef day{str(value["date"]), str(value["day"])};
    if (!parse_iso_date(day.date)) {
        return std::nullopt;
    }
    return day;
}

std::optional<bool> opt_bool(JsonVariantConst value) {
    if (value.is<bool>()) {
        return value.as<bool>();
    }
    return std::nullopt;
}

// Reads up to max entries of a list with read(entry, out), which returns false to skip one.
template <typename T, typename Read>
std::vector<T> parse_list(JsonVariantConst list, std::size_t max, Read read) {
    std::vector<T> out;
    for (JsonObjectConst entry : list.as<JsonArrayConst>()) {
        if (out.size() == max) {
            break;
        }
        T item;
        if (!entry.isNull() && read(entry, item)) {
            out.push_back(std::move(item));
        }
    }
    return out;
}

void parse_new_blocks(JsonObjectConst root, Summary& parsed) {
    parsed.weather = parse_list<WeatherHour>(root["weather"], kMaxWeather,
                                             [](JsonObjectConst e, WeatherHour& h) {
                                                 h.t = str(e["t"]);
                                                 h.clouds_pct = opt_int(e["clouds_pct"]);
                                                 h.temp_c = opt_float(e["temp_c"]);
                                                 h.dew_point_c = opt_float(e["dew_point_c"]);
                                                 h.precip_pct = opt_int(e["precip_pct"]);
                                                 h.wind_kmh = opt_float(e["wind_kmh"]);
                                                 h.night = e["night"] == true;
                                                 return true;
                                             });
    parsed.nights =
        parse_list<DarkNight>(root["nights"], kMaxNights, [](JsonObjectConst e, DarkNight& n) {
            const std::optional<DayRef> day = parse_day(e);
            if (!day) {
                return false;
            }
            n.day = *day;
            n.dark_score = opt_int(e["dark_score"]);
            n.dark_h = opt_float(e["dark_h"]);
            n.moon_pct = opt_int(e["moon_pct"]);
            return true;
        });
    parsed.targets =
        parse_list<Target>(root["targets"], kMaxTargets, [](JsonObjectConst e, Target& t) {
            t.name = str(e["name"]);
            t.type = str(e["type"]);
            t.type_label = str(e["type_label"]);
            t.constellation = str(e["constellation"]);
            t.magnitude = opt_float(e["magnitude"]);
            t.max_alt = opt_int(e["max_alt"]);
            t.best_time = str(e["best_time"]);
            return !t.name.empty();
        });
    parsed.planets =
        parse_list<Planet>(root["planets"], kMaxPlanets, [](JsonObjectConst e, Planet& p) {
            p.name = str(e["name"]);
            p.key = str(e["key"]);
            p.rise = str(e["rise"]);
            p.transit = str(e["transit"]);
            p.set = str(e["set"]);
            p.best_time = str(e["best_time"]);
            p.max_alt = opt_int(e["max_alt"]);
            p.magnitude = opt_float(e["magnitude"]);
            return !p.name.empty();
        });
    parsed.upcoming = parse_list<UpcomingEvent>(
        root["upcoming"], kMaxUpcoming, [](JsonObjectConst e, UpcomingEvent& u) {
            const std::optional<DayRef> day = parse_day(e);
            if (!day) {
                return false;
            }
            u.day = *day;
            u.t = str(e["t"]);
            u.kind = str(e["kind"]);
            u.title = str(e["title"]);
            u.importance = parse_importance(str(e["importance"]));
            return true;
        });

    JsonObjectConst moon = root["night"]["moon"];
    parsed.moon_waxing = opt_bool(moon["waxing"]);
    parsed.next_new_moon = parse_day(moon["next_new"]);
    parsed.next_full_moon = parse_day(moon["next_full"]);
}

// A plan in a state the firmware does not know is not shown: no guessed state.
std::optional<Plan> parse_plan(JsonVariantConst value) {
    JsonObjectConst block = value.as<JsonObjectConst>();
    if (block.isNull()) {
        return std::nullopt;
    }
    Plan plan;
    const std::string state = str(block["state"]);
    if (state == "in_progress") {
        plan.state = PlanState::InProgress;
    } else if (state == "upcoming") {
        plan.state = PlanState::Upcoming;
    } else {
        return std::nullopt;
    }
    plan.name = str(block["name"]);
    plan.location_name = str(block["location_name"]);
    plan.target = str(block["target"]);
    plan.starts = str(block["starts"]);
    plan.target_ends = str(block["target_ends"]);
    plan.next = str(block["next"]);
    plan.ends = str(block["ends"]);
    plan.progress_pct = opt_int(block["progress_pct"]);
    plan.targets_total = opt_int(block["targets_total"]);
    plan.targets_done = opt_int(block["targets_done"]);
    plan.others = opt_int(block["others"]).value_or(0);
    return plan;
}

Verdict parse_verdict(JsonVariantConst value) {
    const char* text = value.as<const char*>();
    if (text == nullptr) {
        return Verdict::Unknown;
    }
    if (std::strcmp(text, "go") == 0) {
        return Verdict::Go;
    }
    if (std::strcmp(text, "bof") == 0) {
        return Verdict::Bof;
    }
    if (std::strcmp(text, "nogo") == 0) {
        return Verdict::NoGo;
    }
    return Verdict::Unknown;
}

std::optional<int> brightness(JsonVariantConst value) {
    std::optional<int> pct = opt_int(value);
    if (!pct || *pct < kMinBrightnessPct || *pct > kMaxBrightnessPct) {
        return std::nullopt;
    }
    return pct;
}

// The "display" block, all or nothing: a part the firmware cannot read means firmware defaults,
// never a guessed value. A null "dim" is valid (no dimming), a null "carousel" too (off).
std::optional<DisplaySettings> parse_display(JsonVariantConst value) {
    JsonObjectConst block = value.as<JsonObjectConst>();
    if (block.isNull()) {
        return std::nullopt;
    }
    DisplaySettings settings;
    const std::optional<int> day = brightness(block["brightness_pct"]);
    if (!day) {
        return std::nullopt;
    }
    settings.brightness_pct = *day;

    JsonVariantConst dim = block["dim"];
    if (!dim.isNull()) {
        const std::optional<int> start = parse_hhmm(dim["start"].as<const char*>());
        const std::optional<int> end = parse_hhmm(dim["end"].as<const char*>());
        const std::optional<int> level = brightness(dim["brightness_pct"]);
        if (!start || !end || !level || *start == *end) {
            return std::nullopt;
        }
        settings.dim = DimWindow{*start, *end, *level};
    }

    JsonVariantConst rotation = block["rotation"];
    if (!rotation.isNull()) {  // Missing: an older server, 0.
        const std::optional<int> degrees = opt_int(rotation);
        if (!degrees || !is_valid_rotation(*degrees)) {
            return std::nullopt;
        }
        settings.rotation = *degrees;
    }

    JsonVariantConst carousel = block["carousel"];
    if (!carousel.isNull()) {  // Missing or null: off.
        const std::optional<int> interval = opt_int(carousel["interval_s"]);
        if (!interval || *interval < kMinCarouselS || *interval > kMaxCarouselS) {
            return std::nullopt;
        }
        settings.carousel_s = *interval;
    }
    return settings;
}

}  // namespace

const char* Summary::label(const char* key, const char* fallback) const {
    return label_or(labels, key, fallback);
}

ParseError parse_summary(const char* json, std::size_t length, Summary& out) {
    JsonDocument doc;
    if (deserializeJson(doc, json, length) != DeserializationError::Ok) {
        return ParseError::InvalidJson;
    }
    JsonObjectConst root = doc.as<JsonObjectConst>();
    if (root.isNull()) {
        return ParseError::NotAnObject;
    }
    std::optional<int> api = opt_int(root["api"]);
    if (!api || *api != kSummaryApi) {
        return ParseError::UnsupportedApi;
    }

    Summary parsed;
    parsed.api = *api;
    parsed.next_poll_s = opt_int(root["next_poll_s"]);
    parsed.language = str(root["language"]);
    parsed.time_format = str(root["time_format"]);

    parsed.location = parse_location(root["location"]);
    parsed.now = parse_now(root["now"]);
    parsed.tonight = parse_tonight(root["tonight"]);

    JsonObjectConst night = root["night"];
    parsed.night = parse_night(night);
    parsed.night.moon_rise = str(night["moon"]["rise"]);
    parsed.night.moon_set = str(night["moon"]["set"]);
    parsed.moon_phase_pct = opt_int(night["moon"]["phase_pct"]);

    for (JsonObjectConst bar : root["hourly"].as<JsonArrayConst>()) {
        if (parsed.hourly.size() == kMaxHourly) {
            break;
        }
        parsed.hourly.push_back({str(bar["t"]), opt_int(bar["score"]), bar["night"] == true});
    }
    for (JsonObjectConst entry : root["rotation"].as<JsonArrayConst>()) {
        if (parsed.rotation.size() == kMaxRotation) {
            break;
        }
        parsed.rotation.push_back({parse_location(entry["location"]), parse_now(entry["now"]),
                                   parse_tonight(entry["tonight"]), parse_night(entry["night"])});
    }
    for (JsonObjectConst item : root["events"].as<JsonArrayConst>()) {
        if (parsed.events.size() == kMaxEvents) {
            break;
        }
        Event event;
        event.t = str(item["t"]);
        event.at = parse_iso_datetime(str(item["at"]));
        event.kind = str(item["kind"]);
        event.title = str(item["title"]);
        event.importance = parse_importance(str(item["importance"]));
        event.alert_min = opt_int(item["alert_min"]);
        for (JsonVariantConst body : item["bodies"].as<JsonArrayConst>()) {
            if (event.bodies.size() < kMaxBodies && body.is<const char*>()) {
                event.bodies.push_back(str(body));
            }
        }
        parsed.events.push_back(std::move(event));
    }
    parse_new_blocks(root, parsed);
    parsed.plan = parse_plan(root["plan"]);
    parsed.sky_track = parse_sky_track(root["sky_track"]);

    parsed.display = parse_display(root["display"]);

    for (JsonPairConst pair : root["labels"].as<JsonObjectConst>()) {
        if (pair.value().is<const char*>()) {
            parsed.labels[pair.key().c_str()] = pair.value().as<const char*>();
        }
    }

    out = std::move(parsed);
    return ParseError::None;
}

const char* parse_error_name(ParseError error) {
    switch (error) {
        case ParseError::None:
            return "none";
        case ParseError::InvalidJson:
            return "invalid JSON";
        case ParseError::NotAnObject:
            return "not a JSON object";
        case ParseError::UnsupportedApi:
            return "unsupported api version";
    }
    return "unknown";
}

}  // namespace mad
