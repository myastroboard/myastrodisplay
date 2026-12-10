// MyAstroDisplay - where an event stands against the clock: later, reminder on, happening, past.
// Drives the countdown on the "Tonight" screen and the event animations. Hardware-free.
#pragma once

#include <cstdint>
#include <optional>

#include "summary.h"

namespace mad {

enum class EventPhase {
    Unknown,    // No clock yet, or no readable time: shown as sent, no countdown.
    Later,      // Before its reminder (or no reminder).
    Reminder,   // Within alert_min minutes before it.
    Happening,  // Started less than kHappeningS ago (events carry no duration).
    Past,
};

// How long an event counts as happening after its start.
constexpr int64_t kHappeningS = 15 * 60;

struct EventStatus {
    EventPhase phase = EventPhase::Unknown;
    int minutes_left = 0;  // Reminder: whole minutes to the start, rounded up (1 at least).
};

EventStatus event_status(const Event& event, std::optional<int64_t> now_unix);

}  // namespace mad
