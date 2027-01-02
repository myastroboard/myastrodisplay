// MyAstroDisplay - event phases.
#include "event_status.h"

#include <iterator>

namespace mad {

EventStatus event_status(const Event& event, std::optional<int64_t> now_unix) {
    EventStatus status;
    if (!now_unix || !event.at) {
        return status;
    }
    const int64_t left_s = *event.at - *now_unix;
    if (left_s <= -kHappeningS) {
        status.phase = EventPhase::Past;
    } else if (left_s <= 0) {
        status.phase = EventPhase::Happening;
    } else if (event.alert_min && *event.alert_min > 0 &&
               left_s <= static_cast<int64_t>(*event.alert_min) * 60) {
        status.phase = EventPhase::Reminder;
        status.minutes_left = static_cast<int>((left_s + 59) / 60);
    } else {
        status.phase = EventPhase::Later;
    }
    return status;
}

std::string event_key(const Event& event) {
    return event.kind + "|" + std::to_string(event.at.value_or(0));
}

AnimationFamily animation_family(const std::string& kind) {
    const auto starts = [&kind](const char* prefix) { return kind.rfind(prefix, 0) == 0; };
    const auto ends = [&kind](const char* suffix) {
        const std::string tail = suffix;
        return kind.size() >= tail.size() &&
               kind.compare(kind.size() - tail.size(), tail.size(), tail) == 0;
    };
    if (kind == "iss_pass" || kind == "css_pass") {
        return AnimationFamily::Satellite;
    }
    if ((starts("iss_") || starts("css_")) && ends("_transit")) {
        return AnimationFamily::Transit;
    }
    if (kind == "solar_eclipse") {
        return AnimationFamily::SolarEclipse;
    }
    if (kind == "lunar_eclipse") {
        return AnimationFamily::LunarEclipse;
    }
    if (starts("moon_")) {
        return AnimationFamily::Moon;
    }
    if (kind == "lunar_occultation") {
        return AnimationFamily::Occultation;
    }
    if (kind == "planetary_conjunction") {
        return AnimationFamily::Conjunction;
    }
    if (starts("planetary_")) {
        return AnimationFamily::Planet;
    }
    if (kind == "aurora") {
        return AnimationFamily::Aurora;
    }
    if (kind == "meteor_shower") {
        return AnimationFamily::Meteors;
    }
    if (starts("comet")) {
        return AnimationFamily::Comet;
    }
    if (kind == "sky_clearing") {
        return AnimationFamily::Clearing;
    }
    if (kind == "sky_clouds") {
        return AnimationFamily::Clouds;
    }
    if (kind == "milky_way_core_visibility" || kind == "zodiacal_light_window" ||
        kind == "sky_dark") {
        return AnimationFamily::Sky;
    }
    if (kind == "equinox" || kind == "solstice") {
        return AnimationFamily::Season;
    }
    return AnimationFamily::Generic;
}

bool alert_wanted(Importance importance, EventPhase phase) {
    switch (importance) {
        case Importance::Critical:
        case Importance::High:
            return phase == EventPhase::Reminder || phase == EventPhase::Happening;
        case Importance::Medium:
            return phase == EventPhase::Happening;
        case Importance::Low:
            break;
    }
    return false;
}

std::optional<EventAlert> AlertTracker::poll(const std::vector<Event>& events,
                                             std::optional<int64_t> now_unix) {
    std::optional<EventAlert> best;
    std::set<std::string> current;
    for (std::size_t i = 0; i < events.size(); ++i) {
        const Event& event = events[i];
        const EventPhase phase = event_status(event, now_unix).phase;
        const std::string base = event_key(event) + "|";
        current.insert(base + "r");
        current.insert(base + "h");
        if (!alert_wanted(event.importance, phase)) {
            continue;
        }
        const std::string key = base + (phase == EventPhase::Reminder ? "r" : "h");
        if (played_.count(key) != 0) {
            continue;
        }
        // Critical first (lowest enum value), then the soonest (list order).
        if (!best || event.importance < events[best->index].importance) {
            best = EventAlert{i, phase};
        }
    }
    // Forget events the server no longer sends, so the set stays small.
    for (auto it = played_.begin(); it != played_.end();) {
        it = current.count(*it) == 0 ? played_.erase(it) : std::next(it);
    }
    return best;
}

bool takes_over(const ShownAlert& shown, const Event& event, EventPhase phase) {
    if (shown.replay || event_key(event) == shown.key) {
        return true;
    }
    if (phase == EventPhase::Happening && shown.phase == EventPhase::Reminder) {
        return true;
    }
    return event.importance < shown.importance;  // Critical is the lowest value.
}

void AlertTracker::played(const Event& event, EventPhase phase) {
    played_.insert(event_key(event) + "|" + (phase == EventPhase::Reminder ? "r" : "h"));
}

}  // namespace mad
