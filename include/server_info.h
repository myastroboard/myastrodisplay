// MyAstroDisplay - GET /api/myastrodisplay/v1/info: is this a MyAstroBoard that speaks our API?
//
// Contract: {"server": "myastroboard", "server_version", "api", "api_versions": [1], "enabled",
// "poll_interval_s"}. Hardware-free, so it runs in host tests.
#pragma once

#include <cstddef>
#include <optional>
#include <string>

#include "labels.h"

namespace mad {

enum class InfoCheck {
    Ok,
    NotMyAstroBoard,  // Not JSON, or "server" is not "myastroboard".
    ApiUnsupported,   // Our API version is not in api_versions.
    Disabled,         // "enabled" is false.
};

struct ServerInfo {
    std::string server_version;
    std::optional<int> poll_interval_s;
    Labels labels;  // Texts for setup and pairing, in the language asked (ADR 0004); may be empty.
};

// Reads an /info body and checks it against api_version. Fills out on Ok only.
InfoCheck check_server_info(const char* json, std::size_t length, int api_version, ServerInfo& out);

// Stable snake_case code, sent to the installer page.
const char* info_check_code(InfoCheck check);

}  // namespace mad
