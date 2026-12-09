# ADR 0003: First setup from one web page

- Status: accepted
- Date: 2026-12-09
- Specifies: the specification's web installer (ESP Web Tools) and setup portal.

## Context

First installation must not need any tooling: the person setting up a screen has a computer, a
browser and a USB-C cable, nothing else. The screen needs three things before it can pair: the
firmware, the Wi-Fi credentials, and the address of its MyAstroBoard server (no discovery, see
[ADR 0001](0001-no-mdns-discovery.md)).

ESP Web Tools flashes from the browser and provisions Wi-Fi with Improv Serial, but Improv carries
only the Wi-Fi network and password. Web Serial, which both rely on, exists in Chrome and Edge on
desktop only, and only on a secure (HTTPS) page. Most MyAstroBoard instances are served over plain
HTTP on the LAN, so the installer cannot live inside MyAstroBoard.

## Decision

The installer is a page of the showcase website, **https://myastroboard.org/myastrodisplay**
(repository myastroboard/website). On that one page, in Chrome or Edge:

1. **Install**: ESP Web Tools flashes the latest release.
2. **Wi-Fi**: network and password, sent over Improv Serial.
3. **Server address**: pasted from MyAstroBoard *My settings -> My screens* (it has a copy
   button), sent to the screen over the same serial link by a small line protocol of ours, after
   Improv. The screen checks it (`GET /info`) and reports the result to the page.
4. **Pairing**: the screen shows its 6-digit code, typed in *My screens*.

**Fallback** without Chrome or Edge, or to change Wi-Fi later: a screen with no working Wi-Fi opens
its own access point `MyAstroDisplay-XXXX` with a captive portal asking for the same two things.
The very first flash still needs Chrome or Edge on a computer.

## Consequences

- Nothing to install for users. ESP Web Tools is vendored on the website page (no CDN,
  organization standards section 5).
- The serial line protocol for the server address is part of this repository's contract with the
  website page: documented in `docs/` when written (M2), versioned with the firmware.
- The website page must fetch the firmware and its ESP Web Tools manifest without CORS errors:
  GitHub Release assets do not allow it. Where the files are served from (the website itself, or
  this repository's GitHub Pages) is decided in M3.
- The setup must be tested on a computer that never ran the development tools before it is
  announced.
