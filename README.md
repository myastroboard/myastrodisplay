# MyAstroDisplay

[![GitHub Release](https://img.shields.io/github/v/release/myastroboard/myastrodisplay)](https://github.com/myastroboard/myastrodisplay/releases)
[![CI](https://github.com/myastroboard/myastrodisplay/actions/workflows/ci.yml/badge.svg)](https://github.com/myastroboard/myastrodisplay/actions/workflows/ci.yml)
[![License: AGPL-3.0](https://img.shields.io/badge/License-AGPL--3.0--or--later-blue.svg)](LICENSE)
[![Documentation](https://img.shields.io/badge/docs-docs.myastroboard.org-blue)](https://docs.myastroboard.org/MYASTRODISPLAY.html)
[![Web installer](https://img.shields.io/badge/install-myastroboard.org%2Fmyastrodisplay-brightgreen)](https://myastroboard.org/myastrodisplay)
[![Requires MyAstroBoard](https://img.shields.io/badge/MyAstroBoard-1.9.3%2B-orange)](https://github.com/myastroboard/myastroboard)

A small desk screen that answers "is tonight worth it?" at a glance, and follows a running
Plan My Night from the house. Part of the [MyAstroBoard](https://github.com/myastroboard)
family.

## What you need

- A **MyAstroBoard server, 1.9.3 or later**, with the MyAstroDisplay connector enabled
  by an administrator (*App settings*, *Connectors*), reachable from the screen's Wi-Fi.
- A **[Waveshare ESP32-S3-Touch-LCD-1.54](https://www.waveshare.com/esp32-s3-lcd-1.54.htm)**: ESP32-S3R8 (8 MB PSRAM,
  16 MB flash), 240x240 IPS ST7789 display, CST816 touch, 6-axis IMU, 3 buttons, USB-C. No
  soldering, no other part.
- A USB-C cable and a 2.4 GHz Wi-Fi network; Chrome or Edge on a computer for the first install.
- Optional: a 3D-printed enclosure, see below.

## What it shows

<div align="center">
<table>
  <tr>
    <td><img src="docs/images/now.png" width="240" alt="Now: full night in Roswell, score 86 in a ring, GO, clouds 4%, Moon 22%"></td>
    <td><img src="docs/images/hourly.png" width="240" alt="Hour by hour: tonight 84, best window 21:00-04:30, twelve coloured bars"></td>
    <td><img src="docs/images/sky.png" width="240" alt="Sun and Moon: full night 18:21-05:43, the Sun and Moon altitude curves from noon to noon, Moon rise 10:52 and set 21:58"></td>
  </tr>
  <tr>
    <td><img src="docs/images/tonight.png" width="240" alt="Tonight's events: ISS pass in 12 min, Geminids peak, Moon and Jupiter"></td>
    <td><img src="docs/images/plan.png" width="240" alt="Plan running: M 42 until 23:10, 2/5 targets, next NGC 2264"></td>
    <td><img src="docs/images/event_iss.png" width="240" alt="Event animation: the ISS crossing the sky, in 12 min"></td>
  </tr>
  <tr>
    <td><img src="docs/images/weather.png" width="240" alt="Next hours: clouds, temperature, rain and wind for six hours, the colder ones marked with a dew risk"></td>
    <td><img src="docs/images/nights.png" width="240" alt="Next nights: next dark night Mon 14 tomorrow, 8.1 h dark, six bars of darkness with the Moon under each"></td>
    <td><img src="docs/images/moon.png" width="240" alt="Moon: a waxing crescent, 22%, rise 10:52 and set 21:58, full Moon Thu 24 in 11 d, new Moon Fri 8 in 26 d"></td>
  </tr>
  <tr>
    <td><img src="docs/images/targets.png" width="240" alt="Tonight's targets: M 42, M 45 and M 31 with their type, constellation, altitude, best time and magnitude"></td>
    <td><img src="docs/images/planets.png" width="240" alt="Planets: Saturn, Jupiter and Mars with their highest altitude, transit, rise and set"></td>
    <td><img src="docs/images/upcoming.png" width="240" alt="Coming up: December solstice in 8 d, full Moon in 11 d, Quadrantids peak in 21 d"></td>
  </tr>
  <tr>
    <td><img src="docs/images/event_moon.png" width="240" alt="Event animation: the crescent Moon beside Jupiter, at 02:10"></td>
    <td><img src="docs/images/event_occultation.png" width="240" alt="Event animation: the Moon about to hide Saturn, in 8 min"></td>
    <td><img src="docs/images/alert_clearing.png" width="240" alt="Sky alert: the clouds parting over the stars, sky clearing, GO 86"></td>
  </tr>
  <tr>
    <td><img src="docs/images/event_aurora.png" width="240" alt="Event animation: green and violet curtains of an aurora, Kp 8, happening now"></td>
    <td><img src="docs/images/event_eclipse.png" width="240" alt="Event animation: the Moon turned copper by a total eclipse, happening now"></td>
    <td><img src="docs/images/event_jupiter.png" width="240" alt="Event animation: Jupiter, its bands and its red spot, at opposition, at 23:40"></td>
  </tr>
</table>

<sub><i>Made-up data for Roswell, New Mexico, drawn on a computer by the firmware's own screens
(<code>tools/screenshots/</code>, see <a href="CONTRIBUTING.md">CONTRIBUTING.md</a>).</i></sub>
</div>

| Screen | Content | When |
|---|---|---|
| Now | Where the Sun is (day, civil / nautical / astronomical twilight, full night), the score in a ring that fills to it, GO / MAYBE / NO-GO as the background colour, clouds, Moon; behind them a sky with as many stars as the transparency allows and clouds drifting as the cover says; in rotation mode, each location for 10 s | Always, default |
| Next hours | The next 6 hours: clouds, temperature, rain probability, wind; full-night hours in blue, temperatures within 2 deg C of the dew point in amber (dew risk) | When the server sends the forecast |
| Hour by hour | 12 bars from 18:00, coloured by verdict, a mark under each (night or day); tonight's score and best window | Always |
| Next nights | The next dark night (two hours or more of moonless astronomical night), then 6 bars of darkness, a Moon under each as bright as it gets. From the Sun and the Moon only: no weather forecast reaches that far | When the server sends them |
| Sun and Moon | The 24 h from noon to noon, night in the middle: the sky coloured by the Sun's phase, the Sun's and the Moon's altitude curves across the horizon, a line at the present with both where they are now; full night (astronomical dusk to dawn) above, the Moon's next rise and set below | When the server sends the Sun and Moon track |
| Moon | The Moon at its phase (lit side as seen from the northern hemisphere), illumination, waxing or waning, next rise and set, the next new and full Moons with a countdown | When the server sends the next phases |
| Targets | SkyTonight's 3 best deep-sky objects for tonight: a small picture of the type, constellation, highest altitude and when, magnitude | When the location has SkyTonight results |
| Planets | The planets up tonight, by transit: highest altitude, transit, rise and set | When at least one rises above 10 deg |
| Coming up | The next 3 notable events after tonight's, within 60 days, with a countdown in days | When there is at least one |
| Tonight | Tonight's events, by time, 4 lines at most, with a countdown during the reminder | When there is at least one |
| Plan | Current target, progress, next target, end; or the start of an upcoming plan | While a plan is upcoming or running (the default while it runs) |

Swipe left or tap for the next screen, swipe right for the previous one (PLUS and MINUS do the
same); after a minute without input the default screen comes back. With the carousel turned on in
MyAstroBoard (*My screens*), the screens follow one another by themselves at the chosen interval; a
touch or a button pauses it for a minute. *Next hours*, *Next nights*, *Moon*, *Targets*,
*Planets*, *Coming up* and the carousel need a MyAstroBoard release that sends their data; with an
older server they simply do not appear.

Events show an animation drawn for their kind (satellite pass, transit, eclipse, occultation,
aurora, meteors, comet, planet, Moon...): critical and high ones from their reminder, medium ones
from their start.
It stays, with a live countdown, until the event is over (15 minutes after its start) or a tap
closes it, which brings the next one due. A more important event, or one starting while another
is only in its reminder, takes over the screen. A long press on *Tonight*
replays the next event's animation.

On nights without events, the screen still speaks up when the sky changes: *Sky clearing* when the
verdict turns GO, *Clouds coming* when it falls from GO to NO-GO, *Astronomical night* when full
night starts on a GO night. Only once the Sun is below -6 degrees, at most one an hour, for 45 s
(or until a tap); an event's animation always comes first.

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
`node scripts/gen_fonts.mjs` (Node.js), the Moon in `src/images/` from MyAstroBoard's texture
(`assets/moon/`) by `node scripts/gen_moon.mjs`, and the planets from its drawings (`assets/planets/`) by
`node scripts/gen_planets.mjs`. Pin assignments, with their Waveshare sources, are in
`include/board.h`.

Setup, checks and how dependencies are updated: [CONTRIBUTING.md](CONTRIBUTING.md).

## Enclosure

<p align="center">
  <img src="enclosure/docs/hero.png" width="640" alt="MyAstroDisplay in its 3D-printed lunar pebble enclosure, with an astronaut sitting on top">
</p>

A 3D-printed "lunar pebble" holds the module in its own case, without screws or glue: printed push
buttons on top, the whole touch screen free, the USB-C cable out underneath. Multicolor 3MF,
single-color STL, STEP and assembly steps: [enclosure/](enclosure/README.md).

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
| `assets/moon/` | Moon texture of the *Moon* screen and the event animations, copied from MyAstroBoard: cropped from NASA's [CGI Moon Kit](https://svs.gsfc.nasa.gov/4720/) colour map | NASA's Scientific Visualization Studio, [not copyrighted in the US](https://www.nasa.gov/nasa-brand-center/images-and-media/) |
| `assets/planets/` | Planet drawings of the event animations, copied from MyAstroBoard (`static/img/bodies/`) | AGPL-3.0 |
| `scripts/` | Developer scripts (font, Moon and planet image generation) | AGPL-3.0 |
| `test/` | Firmware tests and fixtures | AGPL-3.0 |
| `enclosure/` | 3D-printed "lunar pebble" enclosure: multicolor 3MF, STL (plain variant included), STEP, parametric Python source | CC BY-SA 4.0 |
| `docs/` | Firmware documentation: [hardware](docs/hardware.md), [decisions (ADR)](docs/adr/), [privacy](docs/PRIVACY.md) | AGPL-3.0 |

## Roadmap

Known gap: a server behind Cloudflare Access cannot be reached (the screen has no way to send a
service token).
Ideas and bugs: [issues](https://github.com/myastroboard/myastrodisplay/issues).

## Licence

Firmware and documentation: [GNU AGPL-3.0](LICENSE). Enclosure files: [CC BY-SA 4.0](enclosure/LICENSE).
