// MyAstroDisplay - the captive portal (Arduino WiFi, DNSServer, WebServer).
#include "captive_portal.h"

#include <DNSServer.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_random.h>

#include <memory>

#include "log.h"
#include "portal_page.h"
#include "server_check.h"
#include "settings_store.h"
#include "wifi_link.h"

namespace mad {
namespace {

constexpr const char* kTag = "portal";
constexpr uint32_t kWifiTimeoutMs = 15000;
constexpr uint8_t kDnsPort = 53;
// No look-alike characters (0/o, 1/l/i): the password is read on the screen and typed.
constexpr const char kPasswordAlphabet[] = "abcdefghjkmnpqrstuvwxyz23456789";
constexpr std::size_t kPasswordLength = 8;
const IPAddress kPortalIp(192, 168, 4, 1);

std::unique_ptr<DNSServer> g_dns;
std::unique_ptr<WebServer> g_web;
PortalProgress g_progress = nullptr;
std::string g_ssid;
std::string g_password;
PortalForm g_form;  // Kept between requests: what was typed, the networks, the last result.

struct Submission {
    bool pending = false;
    std::string ssid;
    std::string password;
    std::string server;
};
Submission g_submission;

void scan_networks() {
    g_form.networks.clear();
    for (const WifiNetwork& network : wifi_scan()) {
        g_form.networks.push_back({network.ssid, network.secured});
    }
    MAD_LOGI(kTag, "%u networks around", static_cast<unsigned>(g_form.networks.size()));
}

void send_page(int status, const std::string& page) {
    g_web->sendHeader("Cache-Control", "no-store");
    g_web->send(status, "text/html; charset=utf-8", page.c_str());
}

void on_form() {
    if (g_web->hasArg("rescan")) {
        scan_networks();
    }
    send_page(200, portal_form_page(g_form));
}

void on_save() {
    const std::string ssid = g_web->arg("ssid").c_str();
    const std::string password = g_web->arg("password").c_str();
    const std::string server = g_web->arg("server").c_str();
    g_form.ssid = ssid;
    g_form.server_url = server;
    const WifiInputError error = check_wifi_input(ssid, password);
    if (error != WifiInputError::None) {
        g_form.notice = PortalNotice::Error;
        g_form.notice_text = wifi_input_message(error);
        send_page(400, portal_form_page(g_form));
        return;
    }
    g_form.notice = PortalNotice::Info;
    g_form.notice_text = "Trying...";
    g_submission = {true, ssid, password, server};
    send_page(200, portal_wait_page());  // Sent before the long work, in portal_poll().
}

// Any other address: the form. This is what makes phones show the portal by themselves.
void on_other() {
    g_web->sendHeader("Location", "http://192.168.4.1/");
    g_web->send(302, "text/plain", "");
}

void progress(const char* text) {
    if (g_progress != nullptr) {
        g_progress(text);
    }
}

PortalResult run_submission() {
    PortalResult result;
    const Submission submission = g_submission;
    g_submission = Submission();
    progress("Connecting to Wi-Fi...");
    if (!wifi_connect(submission.ssid, submission.password, kWifiTimeoutMs)) {
        g_form.notice = PortalNotice::Error;
        g_form.notice_text =
            "Could not connect to this Wi-Fi network. Check its name and password.";
        progress(nullptr);
        return result;
    }
    settings_save_wifi(submission.ssid, submission.password);
    result.wifi = true;
    if (submission.server.empty()) {
        g_form.notice = PortalNotice::Info;
        g_form.notice_text = "Wi-Fi connected.";
        return result;
    }
    progress("Checking MyAstroBoard...");
    const ServerCheck check = check_and_save_server(submission.server);
    g_form.notice = check.ok ? PortalNotice::Info : PortalNotice::Error;
    g_form.notice_text = "Wi-Fi connected. " + server_check_message(check);
    result.server = check.ok;
    result.server_failed = !check.ok;
    if (!check.ok) {
        progress(nullptr);
    }
    return result;
}

std::string random_password() {
    std::string password;
    for (std::size_t i = 0; i < kPasswordLength; ++i) {
        password += kPasswordAlphabet[esp_random() % (sizeof(kPasswordAlphabet) - 1)];
    }
    return password;
}

}  // namespace

void portal_start(PortalProgress progress_cb) {
    if (portal_active()) {
        return;
    }
    g_progress = progress_cb;
    const std::string name = wifi_device_name();  // myastrodisplay-xxxx
    g_ssid = "MyAstroDisplay-" + name.substr(name.rfind('-') + 1);
    g_password = random_password();  // Never logged: it guards the Wi-Fi password typed here.

    const StoredSettings stored = settings_load();
    g_form = PortalForm();
    g_form.ssid = stored.wifi_ssid;
    g_form.server_url = stored.server_url;

    // On the screen at once: the scan below takes a few seconds.
    progress("Searching for networks...");
    WiFi.mode(WIFI_AP_STA);
    scan_networks();  // Before the access point: a scan then does not disturb a joined phone.
    WiFi.softAPConfig(kPortalIp, kPortalIp, IPAddress(255, 255, 255, 0));
    WiFi.softAP(g_ssid.c_str(), g_password.c_str());

    g_dns.reset(new DNSServer());
    g_dns->setErrorReplyCode(DNSReplyCode::NoError);
    g_dns->start(kDnsPort, "*", kPortalIp);
    g_web.reset(new WebServer(80));
    g_web->on("/", HTTP_GET, on_form);
    g_web->on("/save", HTTP_POST, on_save);
    g_web->onNotFound(on_other);
    g_web->begin();
    MAD_LOGI(kTag, "open: access point %s", g_ssid.c_str());
}

void portal_stop() {
    if (!portal_active()) {
        return;
    }
    g_web->stop();
    g_dns->stop();
    g_web.reset();
    g_dns.reset();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    g_submission = Submission();
    MAD_LOGI(kTag, "closed");
}

bool portal_active() {
    return g_web != nullptr;
}

PortalResult portal_poll() {
    if (!portal_active()) {
        return PortalResult();
    }
    g_dns->processNextRequest();
    g_web->handleClient();
    if (g_submission.pending) {
        return run_submission();
    }
    return PortalResult();
}

bool portal_has_client() {
    return portal_active() && WiFi.softAPgetStationNum() > 0;
}

const std::string& portal_ssid() {
    return g_ssid;
}

const std::string& portal_password() {
    return g_password;
}

}  // namespace mad
