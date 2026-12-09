// MyAstroDisplay - the /summary payload (API v1), as far as the firmware uses it.
//
// Contract: MyAstroBoard docs/MYASTRODISPLAY.md. A JSON null or a missing value stays empty
// (std::nullopt) and is shown as "-", never as 0. Unknown fields are ignored.
// M0 reads what the "Now" screen shows; later milestones add the other blocks.
#pragma once

#include <cstddef>
#include <map>
#include <optional>
#include <string>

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

struct Summary {
    int api = 0;
    std::optional<int> next_poll_s;
    std::string language;
    std::string time_format;  // "auto", "12h" or "24h".
    Location location;
    NowConditions now;
    std::optional<int> moon_phase_pct;
    std::map<std::string, std::string> labels;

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
