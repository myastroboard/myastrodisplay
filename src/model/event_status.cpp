// MyAstroDisplay - event phases.
#include "event_status.h"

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

}  // namespace mad
