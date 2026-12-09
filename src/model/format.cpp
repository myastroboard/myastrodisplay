// MyAstroDisplay - formatting rules.
#include "format.h"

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

}  // namespace mad
