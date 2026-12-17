// MyAstroDisplay - alerts drawn from the data itself, for the nights without events: the sky
// clearing, clouds coming back, the start of the astronomical night on a good night.
//
// Compared summary to summary (the main location's "now" verdict) and minute to minute (the
// sky phase), so the server knows nothing about them. Only while the Sun is below -6 degrees
// (nautical twilight or darker): in daylight they would be noise. At most one an hour, so a
// verdict hovering at a threshold does not flash every poll. Hardware-free.
#pragma once

#include <cstdint>
#include <optional>

#include "sky_phase.h"
#include "summary.h"

namespace mad {

enum class SkyAlert {
    None,
    Clearing,  // MAYBE or NO-GO turned GO.
    Clouds,    // GO turned NO-GO.
    Dark,      // The astronomical night starts, and the verdict is GO.
};

// The kind given to the event animation of an alert ("sky_clearing"...); nullptr for None.
// Firmware-only kinds: the server never sends them.
const char* sky_alert_kind(SkyAlert alert);

// The labels key of an alert's title, and its built-in English text.
const char* sky_alert_label_key(SkyAlert alert);
const char* sky_alert_fallback(SkyAlert alert);

class SkyWatch {
  public:
    static constexpr int64_t kCooldownS = 60 * 60;

    // A new summary: the verdict moving between two known values may raise Clearing or Clouds.
    SkyAlert on_summary(const Summary& summary, std::optional<int> local_minutes,
                        std::optional<int64_t> now_unix);
    // Time passing: the astronomical night starting on a GO night raises Dark.
    SkyAlert on_clock(const Summary& summary, std::optional<int> local_minutes,
                      std::optional<int64_t> now_unix);

  private:
    SkyAlert raise(SkyAlert alert, std::optional<int64_t> now_unix);

    Verdict last_verdict_ = Verdict::Unknown;
    SkyPhase last_phase_ = SkyPhase::Unknown;
    std::optional<int64_t> last_alert_at_;
};

}  // namespace mad
