# MyAstroDisplay

A small desk screen that answers "is tonight worth it?" at a glance, and follows a running
Plan My Night from the house. Part of the [MyAstroBoard](https://github.com/myastroboard)
family: it needs a MyAstroBoard server with the MyAstroDisplay connector enabled (the first release that ships it is planned as 1.9.3).

> **Status: M3 done, M4 next.** Tested on the board (2026-12-10): setup over USB (Wi-Fi, server
> address) or through the Wi-Fi portal, pairing, the four screens polled from the server with
> display settings, translations, location rotation, event animations and the plan's states. The
> server side (M1) is done in MyAstroBoard. Releases, the web installer and updates over the air
> work (0.2.0 installed itself over the air and was confirmed); the rollback of a failed update
> is not tested yet.

## Hardware

[Waveshare ESP32-S3-Touch-LCD-1.54](https://www.waveshare.com/): ESP32-S3R8 (8 MB PSRAM, 16 MB flash),
240x240 IPS ST7789 display, CST816 touch, 6-axis IMU, 3 buttons, USB-C. Powered over USB-C on a desk,
on the home Wi-Fi.

## What it shows

<table>
  <tr>
    <td><img src="docs/images/now.png" width="240" alt="Now: full night in Roswell, score 86 in a ring, GO, clouds 4%, Moon 22%"></td>
    <td><img src="docs/images/hourly.png" width="240" alt="Hour by hour: tonight 84, best window 21:00-04:30, twelve coloured bars"></td>
    <td><img src="docs/images/tonight.png" width="240" alt="Tonight's events: ISS pass in 12 min, Geminids peak, Moon and Jupiter"></td>
  </tr>
  <tr>
    <td><img src="docs/images/plan.png" width="240" alt="Plan running: M 42 until 23:10, 2/5 targets, next NGC 2264"></td>
    <td><img src="docs/images/event_iss.png" width="240" alt="Event animation: the ISS crossing the sky, in 12 min"></td>
    <td><img src="docs/images/event_moon.png" width="240" alt="Event animation: the crescent Moon beside Jupiter, at 02:10"></td>
  </tr>
</table>

*Made-up data for Roswell, New Mexico, drawn on a computer by the firmware's own screens
(`tools/screenshots/`, see [CONTRIBUTING.md](CONTRIBUTING.md)).*

| Screen | Content | When |
|---|---|---|
| Now | Where the Sun is (day, civil / nautical / astronomical twilight, full night), the score in a ring that fills to it, GO / MAYBE / NO-GO as the background colour, clouds, Moon; behind them a sky with as many stars as the transparency allows and clouds drifting as the cover says; in rotation mode, each location for 10 s | Always, default |
| Hour by hour | 12 bars from 18:00, coloured by verdict, a mark under each (night or day); tonight's score and best window | Always |
| Tonight | Tonight's events, by time, 4 lines at most, with a countdown during the reminder | When there is at least one |
| Plan | Current target, progress, next target, end; or the start of an upcoming plan | While a plan is upcoming or running (the default while it runs) |

Swipe left or tap for the next screen, swipe right for the previous one (PLUS and MINUS do the
same); after a minute without input the default screen comes back.

Events show an animation drawn for their kind (satellite pass, transit, eclipse, aurora, meteors,
comet, planet, Moon...): critical and high ones from their reminder, medium ones from their start.
It stays, with a live countdown, until the event is over (15 minutes after its start) or a tap
closes it, which brings the next one due. A more important event, or one starting while another
is only in its reminder, takes over the screen. A long press on *Tonight*
replays the next event's animation.

## Installing

Open [myastroboard.org/myastrodisplay](https://myastroboard.org/myastrodisplay) in Chrome or Edge
on a computer and plug the screen in over USB-C. The page installs the latest release, sets up the
Wi-Fi and sends your MyAstroBoard address; the screen then shows a code to type in MyAstroBoard,
*My settings*, *My screens*. Nothing to install on the computer.

Without Chrome or Edge, a screen that is already installed can be set up from a phone: hold PLUS
for 3 s (or wait two minutes without Wi-Fi), join the `MyAstroDisplay-xxxx` network it shows and
fill in the page that opens.

The step-by-step guide, with the settings in *My screens* and a troubleshooting table, is in
MyAstroBoard's documentation: [MyAstroDisplay user guide](https://docs.myastroboard.org/MYASTRODISPLAY.html).

Once installed, the screen updates itself: it looks for a new release soon after it starts, then
once a day, and restarts into it when no plan is running and no event is on screen (at once when
found right after a start: unplug it and plug it back in to update now). A new version that cannot
reach the server within two minutes is replaced by the previous one
([ADR 0007](docs/adr/0007-ota-updates.md)).

Each release also has its images on [GitHub Releases](https://github.com/myastroboard/myastrodisplay/releases)
(`-full.bin` at offset 0 for `esptool`, `-ota.bin` for an update), with their SHA-256 sums.
How the page talks to the screen: [docs/setup-protocol.md](docs/setup-protocol.md); where the
firmware is published: [ADR 0006](docs/adr/0006-firmware-on-github-pages.md).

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

Setup, checks and how dependencies are updated: [CONTRIBUTING.md](CONTRIBUTING.md).

## Buttons

| Button | Short press | Long press |
|---|---|---|
| PWR | Sleep (press again to wake up) | 3 s: power off on battery, sleep on USB |
| PLUS | Next screen | 3 s: open the Wi-Fi portal to change the network or the server (again: close it) |
| BOOT (MINUS) | Previous screen | 10 s: factory reset |

Why, and how it works on battery: [docs/adr/0002-pwr-button.md](docs/adr/0002-pwr-button.md).

## Server contract

The screen polls one pre-computed summary from `/api/myastrodisplay/v1/`. The contract - pairing
protocol, status codes, rate limits, payload field by field - is documented in MyAstroBoard:
[docs/MYASTRODISPLAY_API.md](https://github.com/myastroboard/myastroboard/blob/main/docs/MYASTRODISPLAY_API.md).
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
| `docs/` | Firmware documentation: [hardware](docs/hardware.md), [decisions (ADR)](docs/adr/), [privacy](docs/PRIVACY.md) | AGPL-3.0 |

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
