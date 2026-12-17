// MyAstroDisplay - formatting rules.
#include "format.h"

#include <cstdio>

#include "display_settings.h"
#include "timestamps.h"

namespace mad {

std::string format_number(std::optional<int> value) {
    if (!value) {
        return kUnknownValue;
    }
    return std::to_string(*value);
}

std::string format_percent(std::optional<int> value) {
    if (!value) {
        return kUnknownValue;
    }
    return std::to_string(*value) + "%";
}

const char* verdict_label_key(Verdict verdict) {
    switch (verdict) {
        case Verdict::Go:
            return "verdict_go";
        case Verdict::Bof:
            return "verdict_bof";
        case Verdict::NoGo:
            return "verdict_nogo";
        case Verdict::Unknown:
            break;
    }
    return "verdict_unknown";
}

const char* verdict_fallback(Verdict verdict) {
    switch (verdict) {
        case Verdict::Go:
            return "GO";
        case Verdict::Bof:
            return "MAYBE";
        case Verdict::NoGo:
            return "NO-GO";
        case Verdict::Unknown:
            break;
    }
    return "?";
}

Verdict verdict_of_score(std::optional<int> score) {
    if (!score) {
        return Verdict::Unknown;
    }
    if (*score >= 60) {
        return Verdict::Go;
    }
    return *score >= 40 ? Verdict::Bof : Verdict::NoGo;
}

std::string format_time(const std::string& hhmm, const std::string& time_format) {
    if (hhmm.empty()) {
        return kUnknownValue;
    }
    const std::optional<int> minutes = parse_hhmm(hhmm.c_str());
    if (!minutes || time_format != "12h") {
        return hhmm;
    }
    const int hour = *minutes / 60;
    const int minute = *minutes % 60;
    const int hour12 = hour % 12 == 0 ? 12 : hour % 12;
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%d:%02d %s", hour12, minute, hour < 12 ? "AM" : "PM");
    return buffer;
}

std::string fill_placeholder(std::string text, const char* name, const std::string& value) {
    const std::string placeholder = std::string("{") + name + "}";
    for (std::size_t at = text.find(placeholder); at != std::string::npos;
         at = text.find(placeholder, at + value.size())) {
        text.replace(at, placeholder.size(), value);
    }
    return text;
}

std::string format_in_days(std::optional<int64_t> today, const std::string& date,
                           const Summary& summary) {
    const std::optional<int64_t> day = parse_iso_date(date);
    if (!today || !day || *day < *today) {
        return kUnknownValue;
    }
    const int64_t days = days_until(*today, *day);
    if (days == 0) {
        return summary.label("today", "today");
    }
    if (days == 1) {
        return summary.label("tomorrow", "tomorrow");
    }
    return fill_placeholder(summary.label("in_days", "in {n} d"), "n", std::to_string(days));
}

std::string format_degrees(std::optional<int> value) {
    if (!value) {
        return kUnknownValue;
    }
    return std::to_string(*value) + "\xC2\xB0";  // U+00B0, in UTF-8.
}

bool dew_risk(const WeatherHour& hour) {
    return hour.temp_c && hour.dew_point_c && *hour.temp_c - *hour.dew_point_c <= kDewRiskSpreadC;
}

std::optional<std::size_t> next_dark_night(const std::vector<DarkNight>& nights) {
    for (std::size_t i = 0; i < nights.size(); ++i) {
        if (verdict_of_score(nights[i].dark_score) == Verdict::Go) {
            return i;
        }
    }
    return std::nullopt;
}

std::pair<std::string, std::string> split_day(const std::string& day) {
    const std::size_t space = day.rfind(' ');
    if (space == std::string::npos) {
        return {day, std::string()};
    }
    return {day.substr(0, space), day.substr(space + 1)};
}

}  // namespace mad
