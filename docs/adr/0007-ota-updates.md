# ADR 0007: Updates over the air

- Status: accepted
- Date: 2026-12-10
- Implements: decision D6 of the specification (OTA from this repository's releases, two OTA
  slots, automatic rollback), with the changes below.

## Context

A screen sits on a desk for years, often far from a computer, so it must update itself. The
specification asked for:
- a daily check of an `ota.json` published with each release;
- an install only when the release is newer and the server speaks its API;
- an install at night, outside an active plan;
- a rollback when the new version does not reach the server within two minutes.

Night is when the screen is used: an unplanned observing session is not an "active plan", and
the screen would go blank in the middle of it.

## Decision

**Where.** The `Publish firmware` workflow ([ADR 0006](0006-firmware-on-github-pages.md))
publishes the following on GitHub Pages, next to the installer manifest:
- `firmware/ota.json`: `version`, `api`, `url`, `size`, `sha256` and `notes` of the latest release;
- `firmware/myastrodisplay-X.Y.Z-ota.bin`: the image that `ota.json` points to.

`api` is `MAD_API_VERSION` read from `include/config.h` at the release tag. The firmware refuses
an `ota.json` whose image is not under that same `firmware/` folder over HTTPS, is larger than one
OTA slot, or has no valid SHA-256 (`src/model/ota_plan.cpp`).

**When.** The screen looks for an update 30 s after it starts, then once a day (an hour later
after a failed look). It installs a release when all of these hold:
- the release is newer than the running version;
- the server's `/info` lists its `api` in `api_versions`;
- it has not already rolled back twice.

The image downloads in the background while the screen keeps working, into the other OTA slot,
with its SHA-256 checked before it is set to boot. The restart then follows:
- **found by the first look after a start**: at once. Unplugging the screen and plugging it back
  in is how a user forces an update; there is no settings screen on the device to do it from;
- **found later**: as soon as no plan is running, no event animation is on screen and the Wi-Fi
  portal is closed, at any hour.

These timing rules replace "at night, outside an active plan".

**Rollback.** The Arduino core is told the application confirms a new version itself
(`verifyRollbackLater()`). The new version is confirmed by the first answer from the server
(any HTTP status from 200 to 499: the server was reached, whatever it said). Without one within
two minutes of the start, the screen marks it invalid and the bootloader starts the previous one
again. A power cut before the confirmation has the same effect. A version that rolled back is
noted in NVS (`ota_failed`, `ota_failures`): it is tried once more on a later day (the first
look after a rollback waits 24 hours instead of 30 s; a restart in between brings it back to 30 s),
then left alone until a newer release comes out. A screen confirming a version clears that note.

**What is not updated.** A development build (version `0.0.0-dev`, or anything but `X.Y.Z`) never
replaces itself with a release. A full install from the installer page writes `boot_app0.bin` at
`0xe000`, so it always boots the first slot whatever an earlier update left.

**What GitHub sees.** The download sends no MyAstroBoard header, no token and no Cloudflare
service token. Only the User-Agent `MyAstroDisplay/<version>` and the screen's public IP address
reach GitHub ([PRIVACY.md](../PRIVACY.md)). Only one TLS session is open at a time: a summary poll
waits for the download to finish (`http_session_lock()`).

## Consequences

- An update can come at any time of day or evening when nothing is running; the screen shows
  "Updating" with the version for a moment, then restarts in a few seconds.
- A server unreachable for two minutes right after an update rolls it back even if the release is
  fine; the second attempt, a day later, usually goes through.
- The update texts come from the server like every other text (`update_title`,
  `update_restarting`, in `/info` and the summary `labels`); an older server leaves them in
  built-in English.
- Seen working on the board on 2026-12-13: an update from 0.2.9 to the published 0.3.0 was
  confirmed; a reset before the confirmation brought 0.2.9 back, with the failure noted.
- Not done: a `beta` channel from GitHub pre-releases (D6, optional).
