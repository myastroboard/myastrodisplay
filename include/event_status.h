// MyAstroDisplay - where an event stands against the clock: later, reminder on, happening, past.
// Drives the countdown on the "Tonight" screen and the event animations. Hardware-free.
#pragma once

#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <vector>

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

// Identifies an event across summaries: its kind and its time.
std::string event_key(const Event& event);

// The drawing an event's animation uses, from its kind. The list of kinds grows on the server:
// an unknown kind gets Generic.
enum class AnimationFamily {
    Satellite,  // ISS / CSS pass: a dot crossing the sky.
    Transit,    // ISS / CSS in front of the Sun or the Moon.
    SolarEclipse,
    LunarEclipse,
    Moon,         // Moon phase, conjunction with the Moon.
    Occultation,  // The Moon hiding a planet or a bright star.
    Conjunction,  // Two planets drawing close.
    Planet,       // Opposition, elongation, retrograde.
    Aurora,
    Meteors,
    Comet,
    Sky,       // Milky Way core, zodiacal light: the sky itself.
    Season,    // Equinox, solstice.
    Clearing,  // Firmware alert "sky_clearing": the clouds part over the stars.
    Clouds,    // Firmware alert "sky_clouds": clouds drifting over the stars.
    Generic,
};

AnimationFamily animation_family(const std::string& kind);

// Which moments of an event deserve an animation: critical and high at the reminder and at the
// start, medium at the start only, low never (the "Tonight" list is enough).
bool alert_wanted(Importance importance, EventPhase phase);

struct EventAlert {
    std::size_t index = 0;  // In the events list.
    EventPhase phase = EventPhase::Reminder;
};

// Shows each (event, moment) once: an event seen for the first time already in its reminder or
// under way still gets its animation.
// What the screen shows right now, to decide whether a new moment takes over.
struct ShownAlert {
    std::string key;  // event_key() of the event shown.
    Importance importance = Importance::Low;
    EventPhase phase = EventPhase::Unknown;
    bool replay = false;  // Opened by hand: anything due takes over.
};

// A new moment takes over the one on screen if it is the same event moving on, an event starting
// while the shown one is only a reminder, or a more important one. Otherwise it waits: a tap on
// the one shown brings the next.
bool takes_over(const ShownAlert& shown, const Event& event, EventPhase phase);

class AlertTracker {
  public:
    // The moment to show now, the most important first, or nothing. It stays due until played():
    // a moment that has to wait (a more important one is on screen) is not lost.
    std::optional<EventAlert> poll(const std::vector<Event>& events,
                                   std::optional<int64_t> now_unix);
    // The caller showed it.
    void played(const Event& event, EventPhase phase);

  private:
    std::set<std::string> played_;
};

}  // namespace mad
