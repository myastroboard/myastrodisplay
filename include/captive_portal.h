// MyAstroDisplay - the captive portal: the setup fallback without Chrome or Edge, and the way to
// change Wi-Fi later (ADR 0003).
//
// The screen opens its own access point, MyAstroDisplay-xxxx (the suffix of its device name),
// protected by a random password shown on the screen with a QR code to join. Phones open the form
// by themselves (every DNS name points to the screen, every unknown page redirects to the form).
// Port 80 and the DNS answers exist only while the portal is open.
#pragma once

#include <string>

namespace mad {

struct PortalResult {
    bool wifi = false;           // New Wi-Fi saved, and connected.
    bool server = false;         // New server address checked and saved.
    bool server_failed = false;  // An address was typed and did not check out: the page says why.
};

// What the screen shows while the portal works on a submission.
using PortalProgress = void (*)(const char* text);

// Opens the access point, the DNS and the web server. A new password each time.
void portal_start(PortalProgress progress);
void portal_stop();
bool portal_active();

// Answers the phone, and runs a submitted form. Call every loop while active.
PortalResult portal_poll();

// True while a phone is joined to the access point.
bool portal_has_client();

// Shown on the screen.
const std::string& portal_ssid();
const std::string& portal_password();

}  // namespace mad
