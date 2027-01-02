// Tests for src/model/summary.cpp: reading a /summary body (API v1).
#include <unity.h>

#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

#include "summary.h"

using mad::ParseError;
using mad::Summary;
using mad::Verdict;

namespace {

// Unity compares integers; enum class values need a cast.
template <typename E>
int as_int(E value) {
    return static_cast<int>(value);
}

// PlatformIO runs host tests from the project root.
std::string read_fixture() {
    std::ifstream file("test/fixtures/summary_v1.json", std::ios::binary);
    std::stringstream content;
    content << file.rdbuf();
    return content.str();
}

ParseError parse(const std::string& json, Summary& out) {
    return mad::parse_summary(json.c_str(), json.size(), out);
}

}  // namespace

void setUp() {}
void tearDown() {}

/** The sample payload is read field by field, accented labels intact. */
void test_sample_payload_is_read() {
    const std::string json = read_fixture();
    TEST_ASSERT_FALSE_MESSAGE(json.empty(), "test/fixtures/summary_v1.json not found");
    Summary summary;
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::None), as_int(parse(json, summary)));

    TEST_ASSERT_EQUAL(1, summary.api);
    TEST_ASSERT_EQUAL(300, summary.next_poll_s.value());
    TEST_ASSERT_EQUAL_STRING("fr", summary.language.c_str());
    TEST_ASSERT_EQUAL_STRING("24h", summary.time_format.c_str());
    TEST_ASSERT_EQUAL_STRING("a1b2c3d4", summary.location.id.c_str());
    TEST_ASSERT_EQUAL_STRING("Jardin", summary.location.name.c_str());
    TEST_ASSERT_EQUAL_STRING("Europe/Paris", summary.location.tz.c_str());
    TEST_ASSERT_EQUAL_STRING("CET-1CEST,M3.5.0,M10.5.0/3", summary.location.tz_posix.c_str());
    TEST_ASSERT_EQUAL(78, summary.now.score.value());
    TEST_ASSERT_EQUAL_INT(as_int(Verdict::Go), as_int(summary.now.verdict));
    TEST_ASSERT_EQUAL(12, summary.now.clouds_pct.value());
    TEST_ASSERT_EQUAL_FLOAT(6.0f, summary.now.seeing.value());
    TEST_ASSERT_EQUAL_FLOAT(72.0f, summary.now.transparency.value());
    TEST_ASSERT_EQUAL(61, summary.moon_phase_pct.value());
    TEST_ASSERT_EQUAL_STRING("Maintenant", summary.label("now", "Now"));
    TEST_ASSERT_EQUAL_STRING("Cr\xC3\xA9puscule", summary.label("dusk", "Dusk"));
}

/** The screens' blocks (weather, nights, targets, planets, Moon, upcoming) are read; nulls stay
 * unknown and an entry with an unreadable date is left out. */
void test_screen_blocks_read() {
    Summary summary;
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::None), as_int(parse(read_fixture(), summary)));

    TEST_ASSERT_EQUAL_UINT(2, summary.weather.size());
    TEST_ASSERT_EQUAL_STRING("21:00", summary.weather[0].t.c_str());
    TEST_ASSERT_EQUAL(12, summary.weather[0].clouds_pct.value());
    TEST_ASSERT_EQUAL_FLOAT(4.5f, summary.weather[0].temp_c.value());
    TEST_ASSERT_EQUAL_FLOAT(2.1f, summary.weather[0].dew_point_c.value());
    TEST_ASSERT_EQUAL(10, summary.weather[0].precip_pct.value());
    TEST_ASSERT_EQUAL_FLOAT(8.0f, summary.weather[0].wind_kmh.value());
    TEST_ASSERT_TRUE(summary.weather[0].night);
    TEST_ASSERT_FALSE(summary.weather[1].clouds_pct.has_value());
    TEST_ASSERT_FALSE(summary.weather[1].wind_kmh.has_value());

    TEST_ASSERT_EQUAL_UINT(1, summary.nights.size());
    TEST_ASSERT_EQUAL_STRING("2026-12-10", summary.nights[0].day.date.c_str());
    TEST_ASSERT_EQUAL_STRING("jeu. 10", summary.nights[0].day.day.c_str());
    TEST_ASSERT_EQUAL(80, summary.nights[0].dark_score.value());
    TEST_ASSERT_EQUAL_FLOAT(4.8f, summary.nights[0].dark_h.value());
    TEST_ASSERT_EQUAL(70, summary.nights[0].moon_pct.value());

    TEST_ASSERT_EQUAL_UINT(2, summary.targets.size());
    TEST_ASSERT_EQUAL_STRING("M 42", summary.targets[0].name.c_str());
    TEST_ASSERT_EQUAL_STRING("nebula", summary.targets[0].type.c_str());
    TEST_ASSERT_EQUAL_STRING("Orion", summary.targets[0].constellation.c_str());
    TEST_ASSERT_EQUAL_FLOAT(4.0f, summary.targets[0].magnitude.value());
    TEST_ASSERT_EQUAL(52, summary.targets[0].max_alt.value());
    TEST_ASSERT_EQUAL_STRING("23:40", summary.targets[0].best_time.c_str());
    TEST_ASSERT_TRUE(summary.targets[1].constellation.empty());
    TEST_ASSERT_FALSE(summary.targets[1].magnitude.has_value());
    TEST_ASSERT_TRUE(summary.targets[1].best_time.empty());

    TEST_ASSERT_EQUAL_UINT(1, summary.planets.size());
    TEST_ASSERT_EQUAL_STRING("jupiter", summary.planets[0].key.c_str());
    TEST_ASSERT_EQUAL_STRING("00:02", summary.planets[0].transit.c_str());
    TEST_ASSERT_EQUAL_FLOAT(-2.7f, summary.planets[0].magnitude.value());

    TEST_ASSERT_TRUE(summary.moon_waxing.value());
    TEST_ASSERT_EQUAL_STRING("2026-12-20", summary.next_new_moon->date.c_str());
    TEST_ASSERT_EQUAL_STRING("dim. 3", summary.next_full_moon->day.c_str());

    TEST_ASSERT_EQUAL_UINT(2, summary.upcoming.size());
    TEST_ASSERT_EQUAL_STRING("meteor_shower", summary.upcoming[0].kind.c_str());
    TEST_ASSERT_EQUAL_INT(as_int(mad::Importance::High), as_int(summary.upcoming[0].importance));
    TEST_ASSERT_TRUE(summary.upcoming[1].t.empty());

    TEST_ASSERT_EQUAL(20, summary.display->carousel_s.value());
}

/** An older server sends none of the screens' blocks: they stay empty. */
void test_screen_blocks_absent() {
    Summary summary;
    TEST_ASSERT_EQUAL_INT(
        as_int(ParseError::None),
        as_int(parse(R"({"api": 1, "night": {"moon": {"phase_pct": 40, "waxing": null,
                         "next_new": null, "next_full": {"date": "soon"}}}})",
                     summary)));
    TEST_ASSERT_TRUE(summary.weather.empty());
    TEST_ASSERT_TRUE(summary.nights.empty());
    TEST_ASSERT_TRUE(summary.targets.empty());
    TEST_ASSERT_TRUE(summary.planets.empty());
    TEST_ASSERT_TRUE(summary.upcoming.empty());
    TEST_ASSERT_FALSE(summary.moon_waxing.has_value());
    TEST_ASSERT_FALSE(summary.next_new_moon.has_value());
    TEST_ASSERT_FALSE(summary.next_full_moon.has_value());
}

/** Nulls stay unknown: a stale server cache sends every "now" field as null. */
void test_null_values_stay_unknown() {
    Summary summary;
    const std::string json =
        R"({"api": 1, "next_poll_s": null,
            "location": {"id": "x", "name": "Site", "tz": "Etc/Unknown", "tz_posix": null},
            "now": {"score": null, "verdict": "unknown", "clouds_pct": null,
                    "seeing": null, "transparency": null},
            "night": {"moon": {"phase_pct": null}}})";
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::None), as_int(parse(json, summary)));

    TEST_ASSERT_FALSE(summary.next_poll_s.has_value());
    TEST_ASSERT_TRUE(summary.location.tz_posix.empty());
    TEST_ASSERT_FALSE(summary.now.score.has_value());
    TEST_ASSERT_EQUAL_INT(as_int(Verdict::Unknown), as_int(summary.now.verdict));
    TEST_ASSERT_FALSE(summary.now.clouds_pct.has_value());
    TEST_ASSERT_FALSE(summary.now.seeing.has_value());
    TEST_ASSERT_FALSE(summary.now.transparency.has_value());
    TEST_ASSERT_FALSE(summary.moon_phase_pct.has_value());
}

/** A zero is a real value, not an unknown one. */
void test_zero_is_kept() {
    Summary summary;
    const std::string json = R"({"api": 1, "now": {"score": 0, "clouds_pct": 0}})";
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::None), as_int(parse(json, summary)));
    TEST_ASSERT_EQUAL(0, summary.now.score.value());
    TEST_ASSERT_EQUAL(0, summary.now.clouds_pct.value());
}

/** Missing blocks read as unknown, without an error. */
void test_missing_blocks_are_unknown() {
    Summary summary;
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::None), as_int(parse(R"({"api": 1})", summary)));
    TEST_ASSERT_TRUE(summary.location.name.empty());
    TEST_ASSERT_FALSE(summary.now.score.has_value());
    TEST_ASSERT_EQUAL_INT(as_int(Verdict::Unknown), as_int(summary.now.verdict));
    TEST_ASSERT_FALSE(summary.moon_phase_pct.has_value());
    TEST_ASSERT_TRUE(summary.labels.empty());
}

/** Fields the firmware does not know are ignored (v1 only grows). */
void test_unknown_fields_are_ignored() {
    Summary summary;
    const std::string json =
        R"({"api": 1, "future_block": {"a": [1, 2]},
            "now": {"score": 55, "verdict": "bof", "new_metric": 3}})";
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::None), as_int(parse(json, summary)));
    TEST_ASSERT_EQUAL(55, summary.now.score.value());
    TEST_ASSERT_EQUAL_INT(as_int(Verdict::Bof), as_int(summary.now.verdict));
}

/** Each verdict string maps to its value; anything else is unknown. */
void test_verdicts() {
    struct Case {
        const char* json;
        Verdict expected;
    };
    const Case cases[] = {
        {R"({"api": 1, "now": {"verdict": "go"}})", Verdict::Go},
        {R"({"api": 1, "now": {"verdict": "bof"}})", Verdict::Bof},
        {R"({"api": 1, "now": {"verdict": "nogo"}})", Verdict::NoGo},
        {R"({"api": 1, "now": {"verdict": "unknown"}})", Verdict::Unknown},
        {R"({"api": 1, "now": {"verdict": "great"}})", Verdict::Unknown},
        {R"({"api": 1, "now": {"verdict": 1}})", Verdict::Unknown},
    };
    for (const Case& c : cases) {
        Summary summary;
        TEST_ASSERT_EQUAL_INT(as_int(ParseError::None),
                              as_int(mad::parse_summary(c.json, std::strlen(c.json), summary)));
        TEST_ASSERT_EQUAL_INT_MESSAGE(as_int(c.expected), as_int(summary.now.verdict), c.json);
    }
}

/** A number sent with decimals is rounded for integer fields; a string is not a number. */
void test_number_types() {
    Summary summary;
    const std::string json = R"({"api": 1, "now": {"score": 77.6, "clouds_pct": "12"}})";
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::None), as_int(parse(json, summary)));
    TEST_ASSERT_EQUAL(78, summary.now.score.value());
    TEST_ASSERT_FALSE(summary.now.clouds_pct.has_value());
}

/** Invalid bodies are rejected and leave the previous summary untouched. */
void test_rejected_bodies_keep_previous_summary() {
    Summary summary;
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::None),
                          as_int(parse(R"({"api": 1, "now": {"score": 42}})", summary)));

    TEST_ASSERT_EQUAL_INT(as_int(ParseError::InvalidJson), as_int(parse("{\"api\": 1,", summary)));
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::NotAnObject), as_int(parse("[1, 2]", summary)));
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::UnsupportedApi),
                          as_int(parse(R"({"api": 2})", summary)));
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::UnsupportedApi),
                          as_int(parse(R"({"now": {"score": 1}})", summary)));

    TEST_ASSERT_EQUAL(42, summary.now.score.value());
}

/** Labels fall back to the built-in text when missing, empty or not a string. */
void test_label_fallback() {
    Summary summary;
    const std::string json = R"({"api": 1, "labels": {"now": "Ahora", "moon": "", "clouds": 5}})";
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::None), as_int(parse(json, summary)));
    TEST_ASSERT_EQUAL_STRING("Ahora", summary.label("now", "Now"));
    TEST_ASSERT_EQUAL_STRING("Moon", summary.label("moon", "Moon"));
    TEST_ASSERT_EQUAL_STRING("Clouds", summary.label("clouds", "Clouds"));
    TEST_ASSERT_EQUAL_STRING("Dawn", summary.label("dawn", "Dawn"));
}

/** The display block is read: day brightness and a dimming window crossing midnight. */
void test_display_settings_read() {
    const std::string json = read_fixture();
    Summary summary;
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::None), as_int(parse(json, summary)));
    TEST_ASSERT_TRUE(summary.display.has_value());
    TEST_ASSERT_EQUAL_INT(80, summary.display->brightness_pct);
    TEST_ASSERT_TRUE(summary.display->dim.has_value());
    TEST_ASSERT_EQUAL_INT(22 * 60, summary.display->dim->start_min);
    TEST_ASSERT_EQUAL_INT(7 * 60, summary.display->dim->end_min);
    TEST_ASSERT_EQUAL_INT(10, summary.display->dim->brightness_pct);
    TEST_ASSERT_EQUAL_INT(0, summary.display->rotation);
}

/** A rotation is read when valid; an older server without one means 0. */
void test_display_rotation() {
    Summary summary;
    std::string json =
        R"({"api": 1, "display": {"brightness_pct": 80, "dim": null, "rotation": 270}})";
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::None), as_int(parse(json, summary)));
    TEST_ASSERT_EQUAL_INT(270, summary.display->rotation);

    json = R"({"api": 1, "display": {"brightness_pct": 80, "dim": null}})";
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::None), as_int(parse(json, summary)));
    TEST_ASSERT_EQUAL_INT(0, summary.display->rotation);
}

/** The carousel interval is read when valid; null or missing means the carousel is off. */
void test_display_carousel() {
    Summary summary;
    std::string json =
        R"({"api": 1, "display": {"brightness_pct": 80, "dim": null, "carousel": {"interval_s": 20}}})";
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::None), as_int(parse(json, summary)));
    TEST_ASSERT_TRUE(summary.display->carousel_s.has_value());
    TEST_ASSERT_EQUAL_INT(20, *summary.display->carousel_s);

    json = R"({"api": 1, "display": {"brightness_pct": 80, "dim": null, "carousel": null}})";
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::None), as_int(parse(json, summary)));
    TEST_ASSERT_FALSE(summary.display->carousel_s.has_value());

    json = R"({"api": 1, "display": {"brightness_pct": 80, "dim": null}})";
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::None), as_int(parse(json, summary)));
    TEST_ASSERT_FALSE(summary.display->carousel_s.has_value());
}

/** A null dim means no dimming; a missing block means firmware defaults. */
void test_display_settings_optional_parts() {
    Summary summary;
    std::string json = R"({"api": 1, "display": {"brightness_pct": 55, "dim": null}})";
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::None), as_int(parse(json, summary)));
    TEST_ASSERT_EQUAL_INT(55, summary.display->brightness_pct);
    TEST_ASSERT_FALSE(summary.display->dim.has_value());

    json = R"({"api": 1})";
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::None), as_int(parse(json, summary)));
    TEST_ASSERT_FALSE(summary.display.has_value());
}

/** A display block the firmware cannot read falls back to defaults as a whole. */
void test_display_settings_invalid() {
    const char* cases[] = {
        R"({"api": 1, "display": {"brightness_pct": 4}})",
        R"({"api": 1, "display": {"brightness_pct": 101}})",
        R"({"api": 1, "display": {"brightness_pct": "80"}})",
        R"({"api": 1, "display": {"dim": null}})",
        R"({"api": 1, "display": {"brightness_pct": 80,
            "dim": {"start": "22:00", "end": "22:00", "brightness_pct": 10}}})",
        R"({"api": 1, "display": {"brightness_pct": 80,
            "dim": {"start": "25:00", "end": "07:00", "brightness_pct": 10}}})",
        R"({"api": 1, "display": {"brightness_pct": 80,
            "dim": {"start": "22:00", "end": "07:00", "brightness_pct": 0}}})",
        R"({"api": 1, "display": "bright"})",
        R"({"api": 1, "display": {"brightness_pct": 80, "rotation": 45}})",
        R"({"api": 1, "display": {"brightness_pct": 80, "rotation": "90"}})",
        R"({"api": 1, "display": {"brightness_pct": 80, "carousel": {"interval_s": 9}}})",
        R"({"api": 1, "display": {"brightness_pct": 80, "carousel": {"interval_s": 301}}})",
        R"({"api": 1, "display": {"brightness_pct": 80, "carousel": {}}})",
        R"({"api": 1, "display": {"brightness_pct": 80, "carousel": true}})",
    };
    for (const char* json : cases) {
        Summary summary;
        TEST_ASSERT_EQUAL_INT_MESSAGE(as_int(ParseError::None),
                                      as_int(mad::parse_summary(json, std::strlen(json), summary)),
                                      json);
        TEST_ASSERT_FALSE_MESSAGE(summary.display.has_value(), json);
    }
}

/** The night blocks of the sample payload: tonight, night times, hourly bars, events, plan. */
void test_night_blocks_read() {
    Summary summary;
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::None), as_int(parse(read_fixture(), summary)));

    TEST_ASSERT_EQUAL(82, summary.tonight.score.value());
    TEST_ASSERT_EQUAL_INT(as_int(Verdict::Go), as_int(summary.tonight.verdict));
    TEST_ASSERT_EQUAL_STRING("22:00", summary.tonight.best_start.c_str());
    TEST_ASSERT_EQUAL_STRING("03:30", summary.tonight.best_end.c_str());
    TEST_ASSERT_EQUAL_STRING("16:55", summary.night.sunset.c_str());
    TEST_ASSERT_EQUAL_STRING("18:05", summary.night.nautical_dusk.c_str());
    TEST_ASSERT_EQUAL_STRING("18:41", summary.night.astro_dusk.c_str());
    TEST_ASSERT_EQUAL_STRING("07:28", summary.night.nautical_dawn.c_str());
    TEST_ASSERT_EQUAL_STRING("08:38", summary.night.sunrise.c_str());
    TEST_ASSERT_EQUAL_STRING("23:58", summary.night.moon_set.c_str());

    TEST_ASSERT_EQUAL_UINT(12, summary.hourly.size());
    TEST_ASSERT_EQUAL_STRING("18:00", summary.hourly[0].t.c_str());
    TEST_ASSERT_FALSE(summary.hourly[0].score.has_value());
    TEST_ASSERT_FALSE(summary.hourly[0].night);
    TEST_ASSERT_EQUAL(64, summary.hourly[2].score.value());
    TEST_ASSERT_TRUE(summary.hourly[2].night);

    TEST_ASSERT_TRUE(summary.rotation.empty());

    TEST_ASSERT_EQUAL_UINT(2, summary.events.size());
    const mad::Event& iss = summary.events[0];
    TEST_ASSERT_EQUAL_STRING("iss_pass", iss.kind.c_str());
    TEST_ASSERT_EQUAL_STRING("22:42", iss.t.c_str());
    TEST_ASSERT_EQUAL_INT64(1796852520, iss.at.value());  // 2026-12-09 21:42 UTC.
    TEST_ASSERT_EQUAL_INT(as_int(mad::Importance::High), as_int(iss.importance));
    TEST_ASSERT_EQUAL(10, iss.alert_min.value());
    TEST_ASSERT_FALSE(summary.events[1].alert_min.has_value());
    TEST_ASSERT_EQUAL_STRING("G\xc3\xa9minides", summary.events[1].title.c_str());

    TEST_ASSERT_TRUE(summary.plan.has_value());
    TEST_ASSERT_EQUAL_INT(as_int(mad::PlanState::InProgress), as_int(summary.plan->state));
    TEST_ASSERT_EQUAL_STRING("M 42", summary.plan->target.c_str());
    TEST_ASSERT_EQUAL(35, summary.plan->progress_pct.value());
    TEST_ASSERT_EQUAL(4, summary.plan->targets_total.value());
    TEST_ASSERT_EQUAL(0, summary.plan->others);
}

/** Rotation entries carry their own location, now, tonight and night times. */
void test_rotation_read() {
    const char* json = R"({"api": 1, "rotation": [
        {"location": {"id": "a", "name": "Jardin"}, "now": {"score": 70, "verdict": "go"},
         "tonight": {"score": 80, "verdict": "go"}},
        {"location": {"id": "b", "name": "Montagne"}, "now": {"score": null, "verdict": "unknown"},
         "tonight": {"score": 30, "verdict": "nogo"},
         "night": {"sunset": "17:02", "astro_dusk": null}}]})";
    Summary summary;
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::None), as_int(parse(json, summary)));
    TEST_ASSERT_EQUAL_UINT(2, summary.rotation.size());
    TEST_ASSERT_EQUAL_STRING("Montagne", summary.rotation[1].location.name.c_str());
    TEST_ASSERT_FALSE(summary.rotation[1].now.score.has_value());
    TEST_ASSERT_EQUAL_INT(as_int(Verdict::NoGo), as_int(summary.rotation[1].tonight.verdict));
    TEST_ASSERT_EQUAL_STRING("17:02", summary.rotation[1].night.sunset.c_str());
    TEST_ASSERT_TRUE(summary.rotation[1].night.astro_dusk.empty());
    TEST_ASSERT_TRUE(summary.rotation[0].night.sunset.empty());
}

/** No plan, or a plan in a state the firmware does not know, hides the Plan screen. */
void test_plan_absent_or_unknown() {
    Summary summary;
    TEST_ASSERT_EQUAL_INT(as_int(ParseError::None),
                          as_int(parse(R"({"api": 1, "plan": null})", summary)));
    TEST_ASSERT_FALSE(summary.plan.has_value());
    parse(R"({"api": 1, "plan": {"state": "finished", "name": "x"}})", summary);
    TEST_ASSERT_FALSE(summary.plan.has_value());
    parse(R"({"api": 1, "plan": {"state": "upcoming", "name": "x", "progress_pct": null}})",
          summary);
    TEST_ASSERT_TRUE(summary.plan.has_value());
    TEST_ASSERT_EQUAL_INT(as_int(mad::PlanState::Upcoming), as_int(summary.plan->state));
    TEST_ASSERT_FALSE(summary.plan->progress_pct.has_value());
}

/** The planets of an event are read by key, unknown ones included; none from an older server. */
void test_event_bodies_read() {
    Summary summary;
    parse(R"({"api": 1, "events": [
              {"kind": "planetary_conjunction", "bodies": ["venus", 7, null, "planet_x"]},
              {"kind": "iss_pass", "bodies": []},
              {"kind": "planetary_opposition"},
              {"kind": "planetary_opposition", "bodies": null},
              {"kind": "planetary_opposition", "bodies": "mars"}]})",
          summary);
    TEST_ASSERT_EQUAL_UINT(5, summary.events.size());
    TEST_ASSERT_EQUAL_UINT(2, summary.events[0].bodies.size());
    TEST_ASSERT_EQUAL_STRING("venus", summary.events[0].bodies[0].c_str());
    TEST_ASSERT_EQUAL_STRING("planet_x", summary.events[0].bodies[1].c_str());
    for (std::size_t i = 1; i < summary.events.size(); ++i) {
        TEST_ASSERT_TRUE(summary.events[i].bodies.empty());
    }

    parse(R"({"api": 1, "events": [{"kind": "planetary_conjunction",
              "bodies": ["mars", "mars", "mars", "mars", "mars", "mars"]}]})",
          summary);
    TEST_ASSERT_EQUAL_UINT(4, summary.events[0].bodies.size());
}

/** Lists are capped, and an event without a readable time keeps its other fields. */
void test_lists_capped() {
    std::string events;
    for (int i = 0; i < 10; ++i) {
        events +=
            std::string(i ? "," : "") +
            R"({"t": "22:00", "at": "bad", "kind": "aurora", "title": "A", "importance": "critical"})";
    }
    Summary summary;
    parse(std::string(R"({"api": 1, "events": [)") + events + "]}", summary);
    TEST_ASSERT_EQUAL_UINT(6, summary.events.size());
    TEST_ASSERT_FALSE(summary.events[0].at.has_value());
    TEST_ASSERT_EQUAL_STRING("aurora", summary.events[0].kind.c_str());
    TEST_ASSERT_EQUAL_INT(as_int(mad::Importance::Critical), as_int(summary.events[0].importance));
}

/** Titles escaped as \uXXXX (as Flask sends them) arrive as UTF-8, oe ligature included. */
void test_escaped_titles_decoded() {
    Summary summary;
    parse(R"({"api": 1, "events": [{"t": "22:00", "kind": "comet", "importance": "high",)"
          R"( "title": "\u00c9v\u00e9nement \u0153il"}]})",
          summary);
    TEST_ASSERT_EQUAL_UINT(1, summary.events.size());
    TEST_ASSERT_EQUAL_STRING("\xc3\x89v\xc3\xa9nement \xc5\x93il", summary.events[0].title.c_str());
}

/** The Sun and Moon altitudes are read with their timing; a null sample stays unknown. */
void test_sky_track_read() {
    Summary summary;
    TEST_ASSERT_EQUAL_INT(
        as_int(ParseError::None),
        as_int(parse(R"({"api": 1, "sky_track": {"start": "2026-12-12T12:00:00+01:00",)"
                     R"( "step_min": 30, "sun": [18, 17.6, -5], "moon": [null, -12, 95]}})",
                     summary)));
    TEST_ASSERT_TRUE(summary.sky_track.has_value());
    const mad::SkyTrack& track = *summary.sky_track;
    TEST_ASSERT_EQUAL_INT64(1797073200, track.start_at);
    TEST_ASSERT_EQUAL_INT(30, track.step_min);
    TEST_ASSERT_EQUAL_UINT(3, track.sun.size());
    TEST_ASSERT_EQUAL_INT(18, *track.sun[0]);
    TEST_ASSERT_EQUAL_INT(18, *track.sun[1]);  // Rounded to whole degrees.
    TEST_ASSERT_EQUAL_INT(-5, *track.sun[2]);
    TEST_ASSERT_FALSE(track.moon[0].has_value());
    TEST_ASSERT_EQUAL_INT(-12, *track.moon[1]);
    TEST_ASSERT_FALSE(track.moon[2].has_value());  // Out of range: not an altitude.
}

/** Without a usable sky_track (older server, data not ready, bad timing), there is none. */
void test_sky_track_absent_or_invalid() {
    const char* bodies[] = {
        R"({"api": 1})",
        R"({"api": 1, "sky_track": null})",
        R"({"api": 1, "sky_track": {"step_min": 30, "sun": [1, 2]}})",
        R"({"api": 1, "sky_track": {"start": "nope", "step_min": 30, "sun": [1, 2]}})",
        R"({"api": 1, "sky_track": {"start": "2026-12-12T12:00:00Z", "step_min": 0,)"
        R"( "sun": [1, 2]}})",
        R"({"api": 1, "sky_track": {"start": "2026-12-12T12:00:00Z", "step_min": 30,)"
        R"( "sun": [1]}})",
    };
    for (const char* body : bodies) {
        Summary summary;
        TEST_ASSERT_EQUAL_INT(as_int(ParseError::None), as_int(parse(body, summary)));
        TEST_ASSERT_FALSE_MESSAGE(summary.sky_track.has_value(), body);
    }
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_sky_track_read);
    RUN_TEST(test_sky_track_absent_or_invalid);
    RUN_TEST(test_sample_payload_is_read);
    RUN_TEST(test_null_values_stay_unknown);
    RUN_TEST(test_zero_is_kept);
    RUN_TEST(test_missing_blocks_are_unknown);
    RUN_TEST(test_unknown_fields_are_ignored);
    RUN_TEST(test_verdicts);
    RUN_TEST(test_number_types);
    RUN_TEST(test_rejected_bodies_keep_previous_summary);
    RUN_TEST(test_label_fallback);
    RUN_TEST(test_display_settings_read);
    RUN_TEST(test_display_settings_optional_parts);
    RUN_TEST(test_display_rotation);
    RUN_TEST(test_display_carousel);
    RUN_TEST(test_screen_blocks_read);
    RUN_TEST(test_screen_blocks_absent);
    RUN_TEST(test_display_settings_invalid);
    RUN_TEST(test_night_blocks_read);
    RUN_TEST(test_rotation_read);
    RUN_TEST(test_plan_absent_or_unknown);
    RUN_TEST(test_event_bodies_read);
    RUN_TEST(test_lists_capped);
    RUN_TEST(test_escaped_titles_decoded);
    return UNITY_END();
}
