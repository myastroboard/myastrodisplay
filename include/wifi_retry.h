// MyAstroDisplay - when to ask the stored Wi-Fi network again after it is lost.
//
// The core's auto-reconnect gives up after some disconnect reasons (AUTH_FAIL, ASSOC_LEAVE, a
// failed first retry): the screen would then stay offline, its portal open, until restarted. So
// the firmware asks again by itself, every kRetryMs while the network is lost, also while the
// portal is open, which then closes once the network answers (ADR 0003). Not while a phone is on
// the portal: an attempt makes the radio leave the portal's channel for a few seconds.
//
// Takes the time as a millisecond counter, so it runs in host tests. Hardware-free.
#pragma once

#include <cstdint>

namespace mad {

class WifiRetry {
  public:
    // The first attempt leaves the core's own reconnect this long to work.
    static constexpr uint32_t kRetryMs = 30 * 1000;

    // Called on every loop: true when a new attempt is due now. `hold`: a phone is on the portal.
    bool due(bool connected, bool hold, uint32_t now_ms) {
        if (connected) {
            offline_ = false;
            return false;
        }
        if (!offline_ || hold) {
            offline_ = true;
            last_ms_ = now_ms;  // A full wait from the loss, or from when the phone leaves.
            return false;
        }
        if (now_ms - last_ms_ < kRetryMs) {
            return false;
        }
        last_ms_ = now_ms;
        return true;
    }

  private:
    bool offline_ = false;
    uint32_t last_ms_ = 0;
};

}  // namespace mad
