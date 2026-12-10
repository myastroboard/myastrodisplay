// MyAstroDisplay - checks a typed MyAstroBoard address and saves it: the address must parse, and a
// compatible MyAstroBoard must answer GET /info there. Shared by the USB setup and the portal.
#pragma once

#include <string>

namespace mad {

struct ServerCheck {
    bool ok = false;
    std::string code;     // Stable snake_case reason on failure ("unreachable"...), for the page.
    std::string detail;   // The URL problem, for invalid_url.
    std::string base;     // The normalized address, on success.
    std::string version;  // The MyAstroBoard version, on success.
};

// Needs Wi-Fi. Saves the address, and the labels /info sends, on success only.
ServerCheck check_and_save_server(const std::string& text);

// A short English sentence for the portal page.
std::string server_check_message(const ServerCheck& check);

}  // namespace mad
