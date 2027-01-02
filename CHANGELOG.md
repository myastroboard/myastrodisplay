# Changelog

All notable changes to MyAstroDisplay are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project aims to
adhere to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Features

- None.

### Fixes

- None.

### Breaking changes

- None.

## 0.5.0 (2027-01-02)

### Features

- Events: a planet or a bright star hidden by the Moon has its own animation, the Moon sliding over it.
  MyAstroBoard announces them from 1.11 on.
- Event animations: the real Moon, with its phases and its copper eclipse, and each planet as MyAstroBoard draws it,
  instead of plain discs. Naming the planet needs MyAstroBoard 1.11; before, it stays a plain disc.

### Fixes

- Meteor shower animation: the meteors are full streaks, not small dashes.

### Breaking changes

- None.

## 0.4.2 (2026-12-19)

### Features

- None.

### Fixes

- *Next nights* screen: "No dark night ahead" wraps on two lines instead of being cut short in French
  and other languages.

### Breaking changes

- None.

## 0.4.1 (2026-12-18)

### Features

- None.

### Fixes

- *Moon* screen: the phase has its true shape, on the same Moon texture as MyAstroBoard (the shadow
  was a shifted disc, wrong at every phase but new and full).
- *Moon* screen: the names of the next new and full Moons are no longer cut short in French.

### Breaking changes

- None.

## 0.4.0 (2026-12-17)

### Features

- Six new screens, each shown only when MyAstroBoard sends its data: *Next hours* (weather, dew
  risk), *Next nights* (darkness), *Moon*, *Targets* (SkyTonight), *Planets* and *Coming up* (README).
- Carousel: the screens follow one another by themselves, turned on per screen in MyAstroBoard.
- Sky alerts on nights without events: sky clearing, clouds coming, astronomical night (README).

### Fixes

- After a rolled-back update, the screen now waits a day before trying that release again, as
  [ADR 0007](docs/adr/0007-ota-updates.md) says, instead of 30 s later.

### Breaking changes

- None.

## 0.3.0 (2026-12-13)

### Features

- A 3D-printed enclosure, the "lunar pebble": multicolor 3MF, STL, STEP and assembly steps in
  [enclosure/](enclosure/README.md).
- A *Sun and Moon* screen, after *Hour by hour*: their altitude from noon to noon, the sky coloured
  by twilight, full night and the Moon's rise and set (needs MyAstroBoard's `sky_track`, README).

### Fixes

- Changing the MyAstroBoard address (portal or installer page) now forgets the old pairing at
  once, so the old server's device token is never sent to the new one.
- The screen now finds its Wi-Fi network again by itself after losing it, instead of staying on
  the setup portal's QR code until restarted ([ADR 0003](docs/adr/0003-setup-flow.md)).
- The screen no longer restarts when the server stalls in the middle of an answer (a task
  watchdog reset, seen through an HTTPS proxy).
- Long texts are no longer cut: an event's status ("Happening now") uses the room the time
  leaves, and the title of the *Now* screen scrolls (a "disabled on this server" message).

### Breaking changes

- None.

## 0.2.0 (2026-12-10)

### Features

- Updates over the air: the screen looks for a new release once a day and installs it when no
  plan is running, going back to the previous version if the new one cannot reach the server
  ([ADR 0007](docs/adr/0007-ota-updates.md)).
- The installer page is live at [myastroboard.org/myastrodisplay](https://myastroboard.org/myastrodisplay);
  the README says how to install, and [docs/PRIVACY.md](docs/PRIVACY.md) lists what the screen keeps and sends.
- The firmware version is shown at the bottom of the start and setup screens, for at least 2 s
  at start.

### Fixes

- None.

### Breaking changes

- None.

## 0.1.0 (2026-12-10)

### Features

- M0: the *Now* screen (score, verdict colour, clouds, Moon) drawn with LVGL 9 on the Waveshare
  ESP32-S3-Touch-LCD-1.54 from the sample summary; pins and sources in `docs/hardware.md`.
- M0: touch, buttons, and PWR sleep / power off ([ADR 0002](docs/adr/0002-pwr-button.md)).
- Setup over USB from the installer page: Wi-Fi by Improv Serial, server address checked against
  `/info` ([docs/setup-protocol.md](docs/setup-protocol.md)); BOOT 10 s erases all settings.
- Display settings from MyAstroBoard (brightness, dimming window, rotation with touch following
  it); the rotation is kept across restarts.
- Translations from MyAstroBoard: `MAD1 LANG` sets the language, the server's labels are kept for
  pairing and offline use, decimals follow the language, fonts cover Latin Extended-A
  ([ADR 0004](docs/adr/0004-translations.md)).
- Pairing (6-digit code on screen, renewed when it expires) and the *Now* screen polled from
  `/summary` with ETag, `Retry-After` and revocation back to pairing; the clock comes from the
  server's `Date` header, no NTP ([ADR 0005](docs/adr/0005-clock-from-server.md)).
- The *Hour by hour*, *Tonight* and *Plan* screens (the last two only when they have something
  to show), location rotation on *Now*, touch and button navigation, and event animations by
  kind ([README](README.md#what-it-shows)).
- The Wi-Fi portal: without Chrome or Edge, after a Wi-Fi loss, or PLUS held 3 s, the screen opens
  `MyAstroDisplay-xxxx` (password and QR code on screen) to set the network and the server address
  ([ADR 0003](docs/adr/0003-setup-flow.md)).
- A livelier *Now* screen: the Sun's phase from the server's twilight times, a score ring that
  fills on each change, and a sky of stars and clouds drawn from the current conditions.

### Fixes

- None.

### Breaking changes

- None.
