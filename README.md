# MyAstroDisplay

A small desk screen that answers "is tonight worth it?" at a glance, and follows a running
Plan My Night from the house. Part of the [MyAstroBoard](https://github.com/myastroboard)
family: it needs a MyAstroBoard server with the MyAstroDisplay connector enabled (the first release that ships it is planned as 1.10).

> **Status: M2 in progress.** On the board: setup over USB (Wi-Fi, server address), pairing, and
> the *Now* screen polled from the server with its display settings and translations. The other
> screens, the captive portal and animations come next. The server side (M1) is done in
> MyAstroBoard.

## Hardware

[Waveshare ESP32-S3-Touch-LCD-1.54](https://www.waveshare.com/): ESP32-S3R8 (8 MB PSRAM, 16 MB flash),
240x240 IPS ST7789 display, CST816 touch, 6-axis IMU, 3 buttons, USB-C. Powered over USB-C on a desk,
on the home Wi-Fi.

## What it shows

| Screen | Content | When |
|---|---|---|
| Now | Big score, GO / MAYBE / NO-GO as the background colour, clouds, Moon | Always, default |
| Hour by hour | 12 bars from 18:00 to 06:00, astronomical night highlighted | Always |
| Tonight | Tonight's events, by time, 4 lines at most | When there is at least one |
| Plan in progress | Plan name, current target, end, next target, progress bar | While a plan is active (then the default) |

Short animations react to a verdict change, an event about to start, and the plan moving on.

## Building

Needs [PlatformIO Core](https://platformio.org/) (`requirements-dev.txt` pins the version).

```bash
pio run                      # build
pio run -t upload            # flash over USB-C
pio device monitor           # serial log
pio test -e native           # host tests, needs g++ on the PATH
```

The fonts in `src/fonts/` are generated from Montserrat (`assets/fonts/`, SIL OFL 1.1) by
`node scripts/gen_fonts.mjs` (Node.js). Pin assignments, with their Waveshare sources, are in
`include/board.h`.

## Buttons

| Button | Short press | Long press |
|---|---|---|
| PWR | Sleep (press again to wake up) | 3 s: power off on battery, sleep on USB |
| BOOT | - | 10 s: factory reset (from M2) |

Why, and how it works on battery: [docs/adr/0002-pwr-button.md](docs/adr/0002-pwr-button.md).

## Server contract

The screen polls one pre-computed summary from `/api/myastrodisplay/v1/`. The contract - pairing
protocol, status codes, rate limits, payload field by field - is documented in MyAstroBoard:
[docs/MYASTRODISPLAY.md](https://github.com/myastroboard/myastroboard/blob/main/docs/MYASTRODISPLAY.md).
That page is the source of truth; `test/fixtures/summary_v1.json` is a sample payload for offline work.

## Layout

| Path | Content | Licence |
|---|---|---|
| `src/`, `include/` | Firmware (PlatformIO, Arduino-ESP32 + LVGL 9) | AGPL-3.0 |
| `partitions.csv` | Flash layout: two OTA slots with rollback | AGPL-3.0 |
| `assets/fonts/` | Montserrat TTF files the firmware fonts are generated from | SIL OFL 1.1 |
| `scripts/` | Developer scripts (font generation) | AGPL-3.0 |
| `test/` | Firmware tests and fixtures | AGPL-3.0 |
| `enclosure/` | Observatory-dome enclosure: STEP + 3MF per colour, and a plain variant | CC BY-SA 4.0 |
| `docs/` | Firmware documentation: [hardware](docs/hardware.md), [decisions (ADR)](docs/adr/) | AGPL-3.0 |

## Milestones

1. **M0, proof of concept**: LVGL on the board, the *Now* screen from a static JSON.
2. **M1, server**: connector, pairing, `/summary` v1 (in MyAstroBoard).
3. **M2, firmware**: four screens, polling with ETag, captive portal, pairing.
4. **M3, distribution**: PlatformIO CI, GitHub Releases, web installer on
   [myastroboard.org/myastrodisplay](https://myastroboard.org/myastrodisplay) (ESP Web Tools,
   [ADR 0003](docs/adr/0003-setup-flow.md)), OTA with rollback.
5. **M4, polish**: animations, dome enclosure, documentation, announcement.

## Licence

Firmware and documentation: [GNU AGPL-3.0](LICENSE). Enclosure files: [CC BY-SA 4.0](enclosure/LICENSE).
