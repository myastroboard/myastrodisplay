// MyAstroDisplay - the captive portal's page and checks.
#include "portal_page.h"

namespace mad {
namespace {

// Mobile-first, dark like the screen; one style block, classes only, no script.
constexpr const char* kHead =
    "<!DOCTYPE html><html lang=\"en\"><head><meta charset=\"utf-8\">"
    "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
    "<title>MyAstroDisplay setup</title><style>"
    "body{margin:0;padding:24px 16px;background:#10141c;color:#e6ebf0;"
    "font:16px/1.4 system-ui,sans-serif}"
    "main{max-width:420px;margin:0 auto}"
    "h1{font-size:22px;margin:0 0 4px}"
    ".lead{color:#9fb3c8;margin:0 0 20px}"
    "label{display:block;margin:16px 0 6px;color:#c8d2dc}"
    "input{box-sizing:border-box;width:100%;padding:12px;border:1px solid #3a4250;"
    "border-radius:8px;background:#1c2433;color:#e6ebf0;font-size:16px}"
    ".hint{color:#8a96a3;font-size:14px;margin:6px 0 0}"
    "button{width:100%;margin-top:24px;padding:14px;border:0;border-radius:8px;"
    "background:#5b6bd6;color:#fff;font-size:17px}"
    ".notice{padding:12px;border-radius:8px;margin:0 0 16px}"
    ".info{background:#1c2433;color:#c8d2dc}"
    ".error{background:#3a1c1c;color:#ffb3b3}"
    "a{color:#9fb3c8}"
    "</style></head><body><main>";
constexpr const char* kFoot = "</main></body></html>";

}  // namespace

std::string html_escape(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    for (const char c : text) {
        switch (c) {
            case '&':
                out += "&amp;";
                break;
            case '<':
                out += "&lt;";
                break;
            case '>':
                out += "&gt;";
                break;
            case '"':
                out += "&quot;";
                break;
            case '\'':
                out += "&#39;";
                break;
            default:
                out += c;
        }
    }
    return out;
}

std::string portal_form_page(const PortalForm& form) {
    std::string page = kHead;
    page += "<h1>MyAstroDisplay</h1>";
    page += "<p class=\"lead\">Connect the screen to your Wi-Fi and to your MyAstroBoard.</p>";
    if (form.notice != PortalNotice::None) {
        page += form.notice == PortalNotice::Error ? "<p class=\"notice error\">"
                                                   : "<p class=\"notice info\">";
        page += html_escape(form.notice_text) + "</p>";
    }
    page += "<form method=\"post\" action=\"/save\">";
    page += "<label for=\"ssid\">Wi-Fi network</label>";
    page +=
        "<input id=\"ssid\" name=\"ssid\" list=\"networks\" maxlength=\"32\" required "
        "autocomplete=\"off\" value=\"" +
        html_escape(form.ssid) + "\">";
    page += "<datalist id=\"networks\">";
    for (const PortalNetwork& network : form.networks) {
        page += "<option value=\"" + html_escape(network.ssid) + "\">";
    }
    page += "</datalist>";
    page +=
        "<p class=\"hint\">Pick a network from the list or type its name. "
        "<a href=\"/?rescan=1\">Search again</a></p>";
    page += "<label for=\"password\">Wi-Fi password</label>";
    page +=
        "<input id=\"password\" name=\"password\" type=\"password\" maxlength=\"63\" "
        "autocomplete=\"off\">";
    page += "<label for=\"server\">MyAstroBoard address</label>";
    page +=
        "<input id=\"server\" name=\"server\" type=\"url\" maxlength=\"200\" "
        "placeholder=\"http://192.168.1.20:5000\" value=\"" +
        html_escape(form.server_url) + "\">";
    page += "<p class=\"hint\">Copy it from MyAstroBoard: My settings, My screens.</p>";
    page += "<button type=\"submit\">Connect</button></form>";
    page += kFoot;
    return page;
}

std::string portal_wait_page() {
    std::string page = kHead;
    // Back to the form after a while: it shows the result if the phone is still on this network.
    page.insert(page.find("<title>"), "<meta http-equiv=\"refresh\" content=\"25;url=/\">");
    page += "<h1>Connecting...</h1>";
    page +=
        "<p class=\"lead\">Look at the screen. When it shows a pairing code, the setup is "
        "done and this network closes.</p>";
    page += "<p class=\"hint\">If something goes wrong, this page comes back with the reason.</p>";
    page += kFoot;
    return page;
}

WifiInputError check_wifi_input(const std::string& ssid, const std::string& password) {
    if (ssid.empty()) {
        return WifiInputError::SsidEmpty;
    }
    if (ssid.size() > 32) {
        return WifiInputError::SsidTooLong;
    }
    if (!password.empty() && (password.size() < 8 || password.size() > 63)) {
        return WifiInputError::PasswordLength;
    }
    return WifiInputError::None;
}

const char* wifi_input_message(WifiInputError error) {
    switch (error) {
        case WifiInputError::None:
            return "";
        case WifiInputError::SsidEmpty:
            return "Enter the name of your Wi-Fi network.";
        case WifiInputError::SsidTooLong:
            return "A Wi-Fi network name is 32 characters at most.";
        case WifiInputError::PasswordLength:
            return "A Wi-Fi password is 8 to 63 characters (leave it empty for an open network).";
    }
    return "";
}

std::string wifi_qr_payload(const std::string& ssid, const std::string& password) {
    const auto escape = [](const std::string& text) {
        std::string out;
        for (const char c : text) {
            if (c == '\\' || c == ';' || c == ',' || c == ':' || c == '"') {
                out += '\\';
            }
            out += c;
        }
        return out;
    };
    if (password.empty()) {
        return "WIFI:T:nopass;S:" + escape(ssid) + ";;";
    }
    return "WIFI:T:WPA;S:" + escape(ssid) + ";P:" + escape(password) + ";;";
}

}  // namespace mad
