// MyAstroDisplay - /info checks.
#include "server_info.h"

#include <ArduinoJson.h>

#include <cstring>

namespace mad {

InfoCheck check_server_info(const char* json, std::size_t length, int api_version,
                            ServerInfo& out) {
    JsonDocument doc;
    if (deserializeJson(doc, json, length) != DeserializationError::Ok) {
        return InfoCheck::NotMyAstroBoard;
    }
    const char* server = doc["server"].as<const char*>();
    if (server == nullptr || std::strcmp(server, "myastroboard") != 0) {
        return InfoCheck::NotMyAstroBoard;
    }
    bool supported = false;
    for (JsonVariantConst version : doc["api_versions"].as<JsonArrayConst>()) {
        if (version.is<int>() && version.as<int>() == api_version) {
            supported = true;
        }
    }
    if (!supported) {
        return InfoCheck::ApiUnsupported;
    }
    if (doc["enabled"].is<bool>() && !doc["enabled"].as<bool>()) {
        return InfoCheck::Disabled;
    }

    ServerInfo info;
    const char* version = doc["server_version"].as<const char*>();
    info.server_version = version != nullptr ? version : "";
    if (doc["poll_interval_s"].is<int>()) {
        info.poll_interval_s = doc["poll_interval_s"].as<int>();
    }
    for (JsonPairConst pair : doc["labels"].as<JsonObjectConst>()) {
        if (pair.value().is<const char*>()) {
            info.labels[pair.key().c_str()] = pair.value().as<const char*>();
        }
    }
    out = info;
    return InfoCheck::Ok;
}

const char* info_check_code(InfoCheck check) {
    switch (check) {
        case InfoCheck::Ok:
            return "ok";
        case InfoCheck::NotMyAstroBoard:
            return "not_myastroboard";
        case InfoCheck::ApiUnsupported:
            return "api_unsupported";
        case InfoCheck::Disabled:
            return "disabled";
    }
    return "unknown";
}

}  // namespace mad
