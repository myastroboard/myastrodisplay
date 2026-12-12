// MyAstroDisplay - where the Sun is.
#include "sky_phase.h"

#include <string>

#include "display_settings.h"

namespace mad {
namespace {

constexpr int kDayMinutes = 24 * 60;

// Each time starts a phase, which lasts until the next time on the circle.
struct Boundary {
    const std::string Night::* time;
    SkyPhase starts;
};

constexpr Boundary kBoundaries[] = {
    {&Night::sunset, SkyPhase::Civil},        {&Night::civil_dusk, SkyPhase::Nautical},
    {&Night::nautical_dusk, SkyPhase::Astro}, {&Night::astro_dusk, SkyPhase::Night},
    {&Night::astro_dawn, SkyPhase::Astro},    {&Night::nautical_dawn, SkyPhase::Nautical},
    {&Night::civil_dawn, SkyPhase::Civil},    {&Night::sunrise, SkyPhase::Day},
};

}  // namespace

SkyPhase sky_phase(const Night& night, std::optional<int> local_minutes) {
    if (!local_minutes) {
        return SkyPhase::Unknown;
    }
    // The phase of the latest boundary at or before now, going back round the circle.
    SkyPhase phase = SkyPhase::Unknown;
    int closest = kDayMinutes;
    for (const Boundary& boundary : kBoundaries) {
        const std::optional<int> at = parse_hhmm((night.*boundary.time).c_str());
        if (!at) {
            continue;
        }
        const int since = ((*local_minutes - *at) % kDayMinutes + kDayMinutes) % kDayMinutes;
        if (since <= closest) {  // Equal times: the later boundary in the sequence wins.
            closest = since;
            phase = boundary.starts;
        }
    }
    return phase;
}

const char* sky_phase_label_key(SkyPhase phase) {
    switch (phase) {
        case SkyPhase::Day:
            return "sky_day";
        case SkyPhase::Civil:
            return "sky_civil";
        case SkyPhase::Nautical:
            return "sky_nautical";
        case SkyPhase::Astro:
            return "sky_astro";
        case SkyPhase::Night:
            return "sky_night";
        case SkyPhase::Unknown:
            break;
    }
    return "";
}

const char* sky_phase_fallback(SkyPhase phase) {
    switch (phase) {
        case SkyPhase::Day:
            return "Day";
        case SkyPhase::Civil:
            return "Civil twilight";
        case SkyPhase::Nautical:
            return "Nautical twilight";
        case SkyPhase::Astro:
            return "Astronomical twilight";
        case SkyPhase::Night:
            return "Full night";
        case SkyPhase::Unknown:
            break;
    }
    return "";
}

SkyPhase phase_of_sun_altitude(float degrees) {
    if (degrees >= 0.0f) {
        return SkyPhase::Day;
    }
    if (degrees >= -6.0f) {
        return SkyPhase::Civil;
    }
    if (degrees >= -12.0f) {
        return SkyPhase::Nautical;
    }
    if (degrees >= -18.0f) {
        return SkyPhase::Astro;
    }
    return SkyPhase::Night;
}

}  // namespace mad
