# ADR 0001: No mDNS discovery of the server in v1

- Status: accepted
- Date: 2026-12-09
- Deviates from: the specification's pairing step 1 ("finds the server by mDNS on the local
  network, otherwise URL typed in the setup portal").

## Context

The specification lets the screen find its MyAstroBoard server over mDNS
(`_myastroboard._tcp`) before falling back to a typed URL. MyAstroBoard usually runs in Docker on
the default bridge network, where multicast does not leave the container: the advertisement would
not reach the LAN for most installs, and advertising from the host instead would need setup the
user does not otherwise have to do.

## Decision

v1 has no mDNS discovery. The server address is typed during setup. MyAstroBoard shows the address
to type in *My settings -> My screens* ("Server address to enter...").
The server contract ([MyAstroBoard docs/MYASTRODISPLAY_API.md](https://github.com/myastroboard/myastroboard/blob/main/docs/MYASTRODISPLAY_API.md))
documents the same decision.

## Consequences

- One input field in setup, filled by copying what MyAstroBoard displays.
- No mDNS stack in the firmware (smaller image, no multicast traffic).
- How that field is reached after Wi-Fi provisioning by Improv Serial is decided in M2.
- Discovery can be added later, additively, if MyAstroBoard starts advertising itself.
