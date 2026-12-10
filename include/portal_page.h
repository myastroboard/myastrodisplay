// MyAstroDisplay - the captive portal's page and checks (ADR 0003 fallback: setup without Chrome).
//
// The screen opens its own access point and serves one form: the Wi-Fi network, its password and
// the MyAstroBoard address. Texts are built-in English: no server answers yet to translate them.
// Hardware-free, so it runs in host tests.
#pragma once

#include <string>
#include <vector>

namespace mad {

struct PortalNetwork {
    std::string ssid;
    bool secured = false;
};

enum class PortalNotice { None, Info, Error };

struct PortalForm {
    std::vector<PortalNetwork> networks;  // For the suggestions list, strongest first.
    std::string ssid;                     // Prefilled: the network last typed or stored.
    std::string server_url;               // Prefilled: the address last typed or stored.
    PortalNotice notice = PortalNotice::None;
    std::string notice_text;
};

// The form page.
std::string portal_form_page(const PortalForm& form);

// The page answering a submission: the screen tries now, and shows the result.
std::string portal_wait_page();

enum class WifiInputError { None, SsidEmpty, SsidTooLong, PasswordLength };

// WPA2 rules: SSID 1 to 32 bytes; password empty (open network) or 8 to 63 characters.
WifiInputError check_wifi_input(const std::string& ssid, const std::string& password);
const char* wifi_input_message(WifiInputError error);

// Text for HTML content and attribute values.
std::string html_escape(const std::string& text);

// The "join this network" QR code payload (WIFI:T:WPA;S:...;P:...;;), special characters escaped.
std::string wifi_qr_payload(const std::string& ssid, const std::string& password);

}  // namespace mad
