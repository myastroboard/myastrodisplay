// MyAstroDisplay - formatting rules.
#include "format.h"

#include <cstdio>

#include "display_settings.h"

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

}  // namespace mad
