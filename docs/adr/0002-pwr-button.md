# ADR 0002: PWR button, sleep and power off

- Status: accepted. Verified on the board over USB on 2026-12-09 (sleep, wake-up, power off falling
  back to sleep); the battery path is not tested yet (no battery at hand).
- Date: 2026-12-09
- Adds to: the specification, which does not define the buttons.

## Context

On the Waveshare ESP32-S3-Touch-LCD-1.54, PWR closes the battery switch and the firmware keeps it
closed by holding BAT_EN high (see [hardware.md](../hardware.md#power)). On USB the board is always
powered. A battery is optional. In the dome enclosure, PWR is pressed through a mechanical cam, so
a tap and a long hold come from the same contact.

## Decision

| Button | Short press | Long press |
|---|---|---|
| PWR | Sleep: backlight and panel off, Wi-Fi off, deep sleep, PWR wakes it up | 3 s: power off (BAT_EN low) |
| BOOT | - | 10 s: factory reset (erases Wi-Fi, server, token, rotation) |
| PLUS | - | - |

- Sleep is deep sleep with BAT_EN frozen high, so it is sleep on battery too. Waking up is a reboot:
  the screen draws its last state again.
- **Power off needs no battery detection.** The firmware drives BAT_EN low and waits for PWR to be
  released. If it is still running a second later, the board is on USB: it goes to sleep instead.
  The battery cannot be detected reliably when USB is connected, so behaviour does not depend on it.
- The press that wakes the board is ignored until released, so it neither sleeps again nor powers
  off.
- A press is debounced (30 ms). Long presses fire when the time is reached, without waiting for
  the release; short presses fire on release.

## Consequences

- No configuration option for "battery present".
- On battery, power off then power on is a cold boot (PWR press).
- BOOT is a strap pin: holding it while plugging USB in enters the ROM download mode, as on any
  ESP32-S3. The 10 s reset only applies once the firmware runs.
- To confirm on the board: sleep current on battery, and that the power actually drops after the
  release on battery.
