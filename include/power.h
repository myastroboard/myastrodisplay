// MyAstroDisplay - power: keeping the battery switch on, sleep, power off.
//
// Behaviour and hardware reasoning: docs/adr/0002-pwr-button.md and docs/hardware.md.
#pragma once

namespace mad {

// First thing in setup(): holds BAT_EN high (stays on when running on battery), releases the
// pins a previous sleep had frozen, and logs why the chip started.
void power_init();

// Deep sleep until PWR is pressed. Waits for PWR to be released first. Does not return: the
// wake-up is a reboot.
[[noreturn]] void power_sleep();

// Cuts the battery switch. On USB power the board keeps running, so it sleeps instead.
// Does not return.
[[noreturn]] void power_off();

}  // namespace mad
