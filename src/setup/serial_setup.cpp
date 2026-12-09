// MyAstroDisplay - setup over USB serial.
//
// Every byte goes to both readers: Improv frames are binary, MAD1 commands are text lines, and the
// same port also carries the log output, which both readers skip.
// Serial.write / Serial.print here are the protocol itself, not diagnostics (see log.h).
#include "serial_setup.h"

#include <Arduino.h>

#include <string>
#include <vector>

#include "config.h"
#include "http.h"
#include "improv.h"
#include "log.h"
#include "server_info.h"
#include "server_url.h"
#include "settings_store.h"
#include "setup_line.h"
#include "wifi_link.h"

namespace mad {
namespace {

constexpr const char* kTag = "setup";
constexpr uint32_t kWifiTimeoutMs = 15000;
constexpr const char* kInfoPath = "/api/myastrodisplay/v1/info";

improv::FrameReader g_improv;
LineReader g_lines;

void send_frame(const std::vector<uint8_t>& frame) {
    Serial.write(frame.data(), frame.size());
    Serial.flush();
}

// A leading newline keeps the answer on its own line even after partial log output.
void send_line(const std::string& line) {
    Serial.print("\n");
    Serial.print(kSetupPrefix);
    Serial.print(line.c_str());
    Serial.print("\n");
    Serial.flush();
}

improv::State current_state() {
    return wifi_connected() ? improv::State::Provisioned : improv::State::Authorized;
}

void answer_improv(const improv::Request& request, SetupChanges& changes) {
    using improv::Command;
    const uint8_t raw = request.raw_command;
    switch (request.command) {
        case Command::GetCurrentState:
            send_frame(improv::state_frame(current_state()));
            if (current_state() == improv::State::Provisioned) {
                send_frame(improv::rpc_result_frame(raw, {}));
            }
            break;
        case Command::GetDeviceInfo:
            send_frame(improv::rpc_result_frame(
                raw, {"MyAstroDisplay", MAD_FIRMWARE_VERSION, "ESP32-S3", wifi_device_name()}));
            break;
        case Command::GetWifiNetworks:
            for (const WifiNetwork& network : wifi_scan()) {
                send_frame(improv::rpc_result_frame(
                    raw,
                    {network.ssid, std::to_string(network.rssi), network.secured ? "YES" : "NO"}));
            }
            send_frame(improv::rpc_result_frame(raw, {}));  // End of the list.
            break;
        case Command::WifiSettings:
            send_frame(improv::state_frame(improv::State::Provisioning));
            if (wifi_connect(request.ssid, request.password, kWifiTimeoutMs)) {
                settings_save_wifi(request.ssid, request.password);
                changes.wifi = true;
                send_frame(improv::state_frame(improv::State::Provisioned));
                send_frame(improv::rpc_result_frame(raw, {}));
            } else {
                send_frame(improv::error_frame(improv::Error::UnableToConnect));
                send_frame(improv::state_frame(improv::State::Authorized));
            }
            break;
        case Command::Unknown:
            send_frame(improv::error_frame(improv::Error::UnknownRpc));
            break;
    }
}

// Checks the address, then that a compatible MyAstroBoard answers there, then saves it.
void set_server(const std::string& text, SetupChanges& changes) {
    ServerUrl server;
    const UrlError url_error = parse_server_url(text, server);
    if (url_error != UrlError::None) {
        send_line(std::string("ERROR SERVER invalid_url ") + url_error_message(url_error));
        return;
    }
    if (!wifi_connected()) {
        send_line("ERROR SERVER no_wifi");
        return;
    }
    HttpRequest request;
    request.path = kInfoPath;
    const HttpResponse response = http_send(server, request);
    if (response.status == 0) {
        send_line("ERROR SERVER unreachable");
        return;
    }
    if (response.status == 404) {
        // Connector off, or not a MyAstroBoard at all.
        send_line("ERROR SERVER disabled");
        return;
    }
    if (response.status != 200) {
        send_line("ERROR SERVER http_" + std::to_string(response.status));
        return;
    }
    ServerInfo info;
    const InfoCheck check =
        check_server_info(response.body.c_str(), response.body.size(), MAD_API_VERSION, info);
    if (check != InfoCheck::Ok) {
        send_line(std::string("ERROR SERVER ") + info_check_code(check));
        return;
    }
    settings_save_server(server.base);
    if (!info.labels.empty()) {
        settings_save_labels(info.labels);
    }
    changes.server = true;
    MAD_LOGI(kTag, "server set: %s (MyAstroBoard %s)", server.base.c_str(),
             info.server_version.c_str());
    send_line("OK SERVER " + server.base + " " + info.server_version);
}

void set_language(const std::string& tag, SetupChanges& changes) {
    if (!valid_language_tag(tag)) {
        send_line("ERROR LANG invalid");
        return;
    }
    settings_save_language(tag);
    http_set_language(tag);
    changes.language = true;
    MAD_LOGI(kTag, "language set: %s", tag.c_str());
    send_line("OK LANG " + tag);
}

void send_status() {
    const StoredSettings settings = settings_load();
    send_line(std::string("STATUS firmware=") + MAD_FIRMWARE_VERSION +
              " wifi=" + (wifi_connected() ? "connected" : "disconnected") +
              " server=" + (settings.server_url.empty() ? "unset" : "set") +
              " paired=" + (settings.token.empty() ? "no" : "yes") +
              " lang=" + (settings.language.empty() ? "unset" : settings.language));
}

void answer_line(const SetupCommand& command, SetupChanges& changes) {
    switch (command.verb) {
        case SetupVerb::Server:
            set_server(command.argument, changes);
            break;
        case SetupVerb::Lang:
            set_language(command.argument, changes);
            break;
        case SetupVerb::Status:
            send_status();
            break;
        case SetupVerb::Unknown:
            send_line("ERROR UNKNOWN");
            break;
    }
}

}  // namespace

SetupChanges serial_setup_poll() {
    SetupChanges changes;
    while (Serial.available() > 0) {
        const uint8_t byte = static_cast<uint8_t>(Serial.read());

        improv::Request request;
        switch (g_improv.feed(byte, request)) {
            case improv::FrameReader::Result::Request:
                answer_improv(request, changes);
                break;
            case improv::FrameReader::Result::InvalidFrame:
                send_frame(improv::error_frame(improv::Error::InvalidRpc));
                break;
            case improv::FrameReader::Result::Pending:
                break;
        }

        std::string line;
        SetupCommand command;
        if (g_lines.feed(byte, line) && parse_setup_line(line, command)) {
            answer_line(command, changes);
        }
    }
    return changes;
}

}  // namespace mad
