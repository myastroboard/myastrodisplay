# ADR 0008: Screens between events: carousel, sky alerts, the nights and sky ahead

- Status: accepted
- Date: 2026-12-17

## Context

Events are rare: on most nights the screen shows a score that barely moves, and it gets forgotten.
Idea behind to have more to look at (the weather of the coming hours above all) and for the
screens to follow one another by themselves, switched on or off in MyAstroBoard. The server added
the data to the v1 summary (`weather`, `nights`, `targets`, `planets`, `upcoming`, `night.moon`
next phases, `display.carousel`; MyAstroBoard docs/MYASTRODISPLAY_API.md).

## Decision

- **Six screens**, each existing only when its block is not empty (as *Tonight* and *Plan*):
  *Next hours*, *Next nights*, *Moon*, *Targets*, *Planets*, *Coming up*, ordered from the hours
  ahead to the weeks ahead (`screen_deck.h`).
- **Carousel**: `display.carousel.interval_s` (10 to 300 s) moves to the next screen while nobody
  touches the screen. A touch or a button pauses it for the usual minute; it then goes on from the
  screen chosen, instead of going back to the default one. *Now* in rotation mode stays until every
  location was shown. An invalid value rejects the whole `display` block, like the other settings.
- **Sky alerts**, drawn by the firmware from the data it already has, no server change: *Sky
  clearing* (MAYBE or NO-GO to GO), *Clouds coming* (GO to NO-GO; GO to MAYBE is left to the
  verdict's pulse on *Now*), *Astronomical night* (the phase seen changing to full night, on a GO
  night). Only below -6 degrees of Sun, at most one an hour (a verdict hovering at a threshold
  would flash every poll), 45 s on screen. They use the event overlay as the least important
  reminder, so any event due takes over; they are dropped, not queued, when an event is on screen.
- **Thresholds the firmware applies**, so the screen says nothing it cannot back:
  - dew risk: temperature within 2 deg C of the dew point (`kDewRiskSpreadC`);
  - next dark night: the first night whose darkness score reaches 60, the GO threshold of every
    score (two hours or more of moonless astronomical night).
- **The Moon** is drawn lit on the right while waxing, as seen from the northern hemisphere: the
  summary carries no coordinates (privacy), so the hemisphere is unknown. Without `waxing` the
  disc is drawn whole, dimmed to its illumination, rather than guessing a side. The texture, the
  terminator (half an ellipse) and the shadow are those of MyAstroBoard (`createMoonPhaseSvg`).
- **"in n days"** is counted by the firmware from its local date (`clock_local_day()`), so the
  countdowns move at midnight without a new summary.

## Consequences

- With every block present the deck has eleven screens; the carousel makes them seen without
  swiping through them.
- *Next nights* is about darkness, not weather: no MyAstroBoard cache scores the weather beyond
  tonight. Extending the forecast is a server decision; the screen would then read a new field.
- A screen in the southern hemisphere shows the Moon's lit side mirrored.
- Eleven screens of LVGL widgets no longer fit the internal RAM next to a TLS handshake: with the
  standard malloc, every block under 4 KB went there, and after the first summary the largest free
  block fell to about 31 KB (the update check failed with "SSL - Memory allocation failed"). LVGL
  now allocates from its own 1 MB pool in PSRAM (`include/lv_conf.h`): about 165 KB of internal
  RAM stays free after a summary, 116 KB in one block (measured on the board, `log_heap()` at debug
  level).
