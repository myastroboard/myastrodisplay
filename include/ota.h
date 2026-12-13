// MyAstroDisplay - over-the-air updates on the board (ADR 0007).
//
// A look for an update (ota.json, then /info, then the download into the other OTA slot) runs in
// its own task, so the screen keeps working; loop() collects the result and restarts when the
// moment is right. After an update, the new version has two minutes to reach the server, else the
// bootloader goes back to the previous one. ota_plan.h makes the decisions.
#pragma once

#include <cstdint>
#include <string>

#include "server_url.h"

namespace mad {

// Reads what the last update left behind: a version rolled back by the bootloader is noted, so it
// is not tried forever. Returns true when this boot follows such a rollback. Call once, after
// settings_begin().
bool ota_begin(uint32_t now_ms);

// The running version was just installed and is not confirmed yet.
bool ota_pending_verify();
// It reached the server: it is kept.
void ota_confirm();
// Not confirmed in time: back to the previous version (restarts). Call from loop().
void ota_check_rollback(uint32_t now_ms);

struct OtaResult {
    bool reached = false;  // GitHub answered (else: look again in an hour).
    bool ready = false;    // A new version is written and set to boot.
    std::string version;   // The version offered, when there was one.
};

// Starts a look for an update in the background; false when one is already running.
bool ota_start(const ServerUrl& server);
// True once the look is over, with its result.
bool ota_poll(OtaResult& out);

}  // namespace mad
