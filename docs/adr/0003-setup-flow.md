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

How the portal works (M2):

- It opens at boot when no Wi-Fi is stored, when the stored network does not answer, or when no
  server address is stored; after 2 minutes of lost Wi-Fi while running (a router restarting takes
  a minute or two); and by hand, PLUS held 3 s, to change the network or the server.
- The access point is WPA2, with a random 8-character password drawn each time it opens, shown on
  the screen with a QR code that joins it. An open access point would let anyone nearby read the
  Wi-Fi password typed into the form. The password is never logged.
- Every DNS name answers with the screen's address and every unknown page redirects to the form, so
  phones open it by themselves. The form takes the network (suggestions from a scan), its password
  and the MyAstroBoard address, checked like the USB setup does (`GET /info`, same error codes as
  [setup-protocol.md](../setup-protocol.md)). Texts are built-in English: no server answers yet.
- It closes once Wi-Fi and the server both work: after a good form, or when the stored network
  comes back with no phone on the portal. While the network is lost, portal open or not, the
  firmware asks it again every 30 s (the core's auto-reconnect gives up after some disconnect
  reasons), except while a phone is on the portal: an attempt takes the radio off its channel.
  A portal opened by hand stays until used, or 10 minutes without a phone. Port 80 and the DNS answers exist only while it is open.

## Consequences

- Nothing to install for users. ESP Web Tools is vendored on the website page (no CDN,
  organization standards section 5).
- The serial line protocol for the server address is part of this repository's contract with the
  website page: documented in `docs/` when written (M2), versioned with the firmware.
- The website page must fetch the firmware and its ESP Web Tools manifest without CORS errors:
  GitHub Release assets do not allow it. They are served from this repository's GitHub Pages
  ([ADR 0006](0006-firmware-on-github-pages.md)).
- The setup must be tested on a computer that never ran the development tools before it is
  announced.
