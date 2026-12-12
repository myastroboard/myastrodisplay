// MyAstroDisplay - where the Sun is: day, one of the three twilights, or full night.
//
// Worked out on the screen from the night's times ("HH:MM", location timezone) and the local
// time, so the phase changes without a new summary. The times are the next dusk and the next
// dawn, as wall-clock strings: they are read as points on a 24 h circle, never compared as
// numbers (the dawn is usually "earlier" than the dusk).
#pragma once

#include <optional>

#include "summary.h"

namespace mad {

enum class SkyPhase { Unknown, Day, Civil, Nautical, Astro, Night };

// The phase at a local time (minutes since midnight). A missing time is skipped (the Sun never
// gets that low: polar summer); without any time, or without the clock, the phase is unknown.
SkyPhase sky_phase(const Night& night, std::optional<int> local_minutes);

// Where the Sun is at that altitude (degrees): Day above the horizon, then the three twilights
// (down to -6, -12 and -18), then Night.
SkyPhase phase_of_sun_altitude(float degrees);

// The labels key of a phase ("sky_day"...), and its built-in English text.
const char* sky_phase_label_key(SkyPhase phase);
const char* sky_phase_fallback(SkyPhase phase);

}  // namespace mad
