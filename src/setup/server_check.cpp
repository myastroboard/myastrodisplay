// MyAstroDisplay - checks and saves the MyAstroBoard address.
#include "server_check.h"

#include "config.h"
#include "http.h"
#include "log.h"
#include "server_info.h"
#include "server_url.h"
#include "settings_store.h"
#include "wifi_link.h"

namespace mad {
namespace {

constexpr const char* kTag = "setup";
constexpr const char* kInfoPath = "/api/myastrodisplay/v1/info";

ServerCheck failed(const std::string& code, const std::string& detail = "") {
    ServerCheck check;
    check.code = code;
    check.detail = detail;
    return check;
}

}  // namespace

ServerCheck check_and_save_server(const std::string& text) {
    ServerUrl server;
    const UrlError url_error = parse_server_url(text, server);
    if (url_error != UrlError::None) {
        return failed("invalid_url", url_error_message(url_error));
    }
    if (!wifi_connected()) {
        return failed("no_wifi");
    }
    HttpRequest request;
    request.path = kInfoPath;
    const HttpResponse response = http_send(server, request);
    if (response.status == 0) {
        return failed("unreachable");
    }
    if (response.status == 404) {
        return failed("disabled");  // Connector off, or not a MyAstroBoard at all.
    }
    if (response.status != 200) {
        return failed("http_" + std::to_string(response.status));
    }
    ServerInfo info;
    const InfoCheck info_check =
        check_server_info(response.body.c_str(), response.body.size(), MAD_API_VERSION, info);
    if (info_check != InfoCheck::Ok) {
        return failed(info_check_code(info_check));
    }
    settings_save_server(server.base);
    if (!info.labels.empty()) {
        settings_save_labels(info.labels);
    }
    MAD_LOGI(kTag, "server set: %s (MyAstroBoard %s)", server.base.c_str(),
             info.server_version.c_str());
    ServerCheck check;
    check.ok = true;
    check.base = server.base;
    check.version = info.server_version;
    return check;
}

std::string server_check_message(const ServerCheck& check) {
    if (check.ok) {
        return "MyAstroBoard " + check.version + " found.";
    }
    if (check.code == "invalid_url") {
        return "This address is not valid: " + check.detail;
    }
    if (check.code == "no_wifi") {
        return "The screen is not connected to Wi-Fi.";
    }
    if (check.code == "unreachable") {
        return "No answer at this address. Check it, and that the screen and MyAstroBoard are on "
               "the same network.";
    }
    if (check.code == "disabled" || check.code == "not_myastroboard") {
        return "No MyAstroBoard screen service at this address. Check the address, and that an "
               "admin turned MyAstroDisplay on in MyAstroBoard.";
    }
    if (check.code == "api_unsupported") {
        return "This MyAstroBoard is too old or too new for this screen: update them.";
    }
    return "MyAstroBoard answered with an error (" + check.code + ").";
}

}  // namespace mad
