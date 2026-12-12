// MyAstroDisplay - which screen is shown, and which location the "Now" screen shows.
//
// Screens, in order: Now, Hour by hour, Sun and Moon (only with the server's sky track), Tonight
// (only with events), Plan (only with a plan, upcoming or in progress): a screen with nothing to
// show does not exist. The default screen is Plan while a plan runs, else Now; the screen goes
// back to it after a minute without a touch or a button. In rotation mode the "Now" screen steps
// through the locations every 10 s.
// Hardware-free, so it runs in host tests.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "summary.h"

namespace mad {

enum class ScreenId { Now, Hourly, Sky, Tonight, Plan };

// The screens the summary has something for, in order.
std::vector<ScreenId> available_screens(const Summary& summary);

ScreenId default_screen(const Summary& summary);

struct DeckChange {
    bool screen = false;    // Another screen is current.
    bool location = false;  // The "Now" screen shows another location.
};

class ScreenDeck {
  public:
    static constexpr uint32_t kIdleReturnMs = 60000;
    static constexpr uint32_t kLocationStepMs = 10000;

    // A new summary: the current screen stays if it still exists, else the default is shown.
    DeckChange set_summary(const Summary& summary, uint32_t now_ms);
    // The user moves (button or swipe); wraps around.
    DeckChange next(uint32_t now_ms);
    DeckChange previous(uint32_t now_ms);
    // Time passing: back to the default screen when idle, the next location in rotation mode.
    DeckChange tick(uint32_t now_ms);

    ScreenId current() const {
        return current_;
    }
    // The rotation entry the "Now" screen shows; 0 without rotation.
    std::size_t location_index() const {
        return location_index_;
    }

  private:
    DeckChange move(int step, uint32_t now_ms);
    DeckChange show(ScreenId screen, uint32_t now_ms);

    std::vector<ScreenId> screens_ = {ScreenId::Now};
    ScreenId default_ = ScreenId::Now;
    ScreenId current_ = ScreenId::Now;
    std::size_t locations_ = 0;
    std::size_t location_index_ = 0;
    uint32_t last_input_ms_ = 0;
    uint32_t location_shown_ms_ = 0;
    bool user_moved_ = false;  // Since the last return to the default screen.
};

}  // namespace mad
