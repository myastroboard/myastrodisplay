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
    if (!summary.hourly.empty()) {
        screens.push_back(ScreenId::Hourly);
    }
    if (summary.sky_track) {
        screens.push_back(ScreenId::Sky);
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
        current_ = default_;
        change.screen = true;
    }
    return change;
}

DeckChange ScreenDeck::next(uint32_t now_ms) {
    return move(1, now_ms);
}

DeckChange ScreenDeck::previous(uint32_t now_ms) {
    return move(-1, now_ms);
}

DeckChange ScreenDeck::tick(uint32_t now_ms) {
    DeckChange change;
    if (user_moved_ && elapsed(now_ms, last_input_ms_, kIdleReturnMs)) {
        user_moved_ = false;
        if (current_ != default_) {
            change = show(default_, now_ms);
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
        change.screen = true;
        if (screen == ScreenId::Now) {
            location_shown_ms_ = now_ms;  // A full step on the first location shown.
        }
    }
    return change;
}

}  // namespace mad
