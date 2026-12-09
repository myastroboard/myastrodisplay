// MyAstroDisplay - setup over USB serial: Improv Serial (Wi-Fi) and the MAD1 line protocol
// (server address), both driven by the installer page (ADR 0003, docs/setup-protocol.md).
#pragma once

namespace mad {

struct SetupChanges {
    bool wifi = false;      // New Wi-Fi credentials saved, and connected.
    bool server = false;    // New server address checked and saved.
    bool language = false;  // New language saved; labels follow at the next server answer.
};

// Reads what arrived on the serial port and answers it. Call every loop.
SetupChanges serial_setup_poll();

}  // namespace mad
