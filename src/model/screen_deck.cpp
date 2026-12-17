// MyAstroDisplay - screen navigation.
#include "screen_deck.h"

#include <algorithm>

namespace mad {
namespace {

bool elapsed(uint32_t now_ms, uint32_t since_ms, uint32_t duration_ms) {
    return now_ms - since_ms >= duration_ms;  // Unsigned: survives the millis() wrap.
}

}  // namespace

std::vector<ScreenId> available_screens(const Summary& summary) {
    std::vector<ScreenId> screens = {ScreenId::Now};
    if (!summary.weather.empty()) {
        screens.push_back(ScreenId::Weather);
    }
    if (!summary.hourly.empty()) {
        screens.push_back(ScreenId::Hourly);
    }
    if (!summary.nights.empty()) {
        screens.push_back(ScreenId::Nights);
    }
    if (summary.sky_track) {
        screens.push_back(ScreenId::Sky);
    }
    // An older server sends only the illumination: the Sun and Moon screen says enough then.
    if (summary.moon_phase_pct && (summary.next_new_moon || summary.next_full_moon)) {
        screens.push_back(ScreenId::Moon);
    }
    if (!summary.targets.empty()) {
        screens.push_back(ScreenId::Targets);
    }
    if (!summary.planets.empty()) {
        screens.push_back(ScreenId::Planets);
    }
    if (!summary.upcoming.empty()) {
        screens.push_back(ScreenId::Upcoming);
    }
    if (!summary.events.empty()) {
        screens.push_back(ScreenId::Tonight);
    }
    if (summary.plan) {
        screens.push_back(ScreenId::Plan);
    }
    return screens;
}

ScreenId default_screen(const Summary& summary) {
    if (summary.plan && summary.plan->state == PlanState::InProgress) {
        return ScreenId::Plan;
    }
    return ScreenId::Now;
}

DeckChange ScreenDeck::set_summary(const Summary& summary, uint32_t now_ms) {
    DeckChange change;
    screens_ = available_screens(summary);
    const ScreenId old_default = default_;
    default_ = default_screen(summary);

    const std::size_t locations = summary.rotation.size() >= 2 ? summary.rotation.size() : 0;
    if (locations != locations_) {
        locations_ = locations;
        location_index_ = 0;
        location_shown_ms_ = now_ms;
        change.location = true;
    }

    const bool still_there =
        std::find(screens_.begin(), screens_.end(), current_) != screens_.end();
    // A plan that starts takes the screen, unless the user is looking at another one.
    const bool take_default = !still_there || (default_ != old_default && !user_moved_);
    if (take_default && current_ != default_) {
        change.screen = show(default_, now_ms).screen;
    }
    return change;
}

DeckChange ScreenDeck::next(uint32_t now_ms) {
    return move(1, now_ms);
}

DeckChange ScreenDeck::previous(uint32_t now_ms) {
    return move(-1, now_ms);
}

void ScreenDeck::set_carousel(std::optional<int> interval_s) {
    carousel_ms_ = interval_s && *interval_s > 0 ? static_cast<uint32_t>(*interval_s) * 1000 : 0;
}

uint32_t ScreenDeck::carousel_dwell_ms() const {
    if (current_ == ScreenId::Now && locations_ >= 2) {
        return std::max(carousel_ms_, static_cast<uint32_t>(locations_) * kLocationStepMs);
    }
    return carousel_ms_;
}

DeckChange ScreenDeck::tick(uint32_t now_ms) {
    DeckChange change;
    const bool idle = !user_moved_ || elapsed(now_ms, last_input_ms_, kIdleReturnMs);
    if (carousel_ms_ == 0) {
        if (user_moved_ && idle) {
            user_moved_ = false;
            if (current_ != default_) {
                change = show(default_, now_ms);
            }
        }
    } else if (idle) {
        user_moved_ = false;
        if (screens_.size() >= 2 && elapsed(now_ms, screen_shown_ms_, carousel_dwell_ms())) {
            const auto found = std::find(screens_.begin(), screens_.end(), current_);
            const std::size_t index =
                found == screens_.end() ? 0 : static_cast<std::size_t>(found - screens_.begin());
            change = show(screens_[(index + 1) % screens_.size()], now_ms);
        }
    }
    if (current_ == ScreenId::Now && locations_ >= 2 &&
        elapsed(now_ms, location_shown_ms_, kLocationStepMs)) {
        location_index_ = (location_index_ + 1) % locations_;
        location_shown_ms_ = now_ms;
        change.location = true;
    }
    return change;
}

DeckChange ScreenDeck::move(int step, uint32_t now_ms) {
    last_input_ms_ = now_ms;
    user_moved_ = true;
    const auto found = std::find(screens_.begin(), screens_.end(), current_);
    const int count = static_cast<int>(screens_.size());
    const int index = found == screens_.end() ? 0 : static_cast<int>(found - screens_.begin());
    return show(screens_[static_cast<std::size_t>((index + step + count) % count)], now_ms);
}

DeckChange ScreenDeck::show(ScreenId screen, uint32_t now_ms) {
    DeckChange change;
    if (screen != current_) {
        current_ = screen;
        screen_shown_ms_ = now_ms;
        change.screen = true;
        if (screen == ScreenId::Now) {
            location_shown_ms_ = now_ms;  // A full step on the first location shown.
        }
    }
    return change;
}

}  // namespace mad
