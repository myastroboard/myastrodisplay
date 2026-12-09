# ADR 0005: The clock comes from the server, not NTP

- Status: accepted
- Date: 2026-12-09

## Context

The screen needs the local time for the dimming window (`display.dim`) and, later, for times
shown on screen. The usual way on an ESP32 is SNTP against a public pool (`pool.ntp.org`), which
sends the screen's public IP address to a third party on every sync. The organization standards
(section 8) ask that every new outbound call carrying an IP address be documented, and that the
screen talk to nothing but its own MyAstroBoard server.

## Decision

- The clock is set from the `Date` header of the server's answers (every answer carries one, a
  304 included). A drift under 2 s is left alone, so the time does not jitter.
- The timezone is the summary's `location.tz_posix`, applied with `setenv("TZ")`; UTC until then.
- Until the first answer, the time is unknown: the dimming window does not apply and the day
  brightness is used.

## Consequences

- No third party: the screen only ever talks to the server the user entered.
- The precision is about a second, plenty for a window set in minutes.
- A server whose own clock is wrong gives a wrong time on the screen; MyAstroBoard already needs
  a correct clock for its own forecasts.
