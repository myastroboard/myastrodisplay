// MyAstroDisplay - Wi-Fi station link (Arduino WiFi).
#include "wifi_link.h"

#include <WiFi.h>
#include <esp_mac.h>

#include <algorithm>
#include <cstdio>

#include "log.h"

namespace mad {
namespace {

constexpr const char* kTag = "wifi";
std::string g_hostname;

}  // namespace

std::string wifi_device_name() {
    if (g_hostname.empty()) {
        uint8_t mac[6] = {};
        esp_read_mac(mac, ESP_MAC_WIFI_STA);
        char name[24];
        std::snprintf(name, sizeof(name), "myastrodisplay-%02x%02x", mac[4], mac[5]);
        g_hostname = name;
    }
    return g_hostname;
}

void wifi_begin() {
    WiFi.persistent(false);
    // Before the station starts, or the DHCP request goes out with the core's default name.
    WiFi.setHostname(wifi_device_name().c_str());
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    MAD_LOGI(kTag, "hostname %s", wifi_device_name().c_str());
}

bool wifi_connect(const std::string& ssid, const std::string& password, uint32_t timeout_ms) {
    MAD_LOGI(kTag, "connecting");  // No SSID in the log: it can be personal.
    WiFi.disconnect();
    WiFi.begin(ssid.c_str(), password.c_str());
    const uint32_t start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < timeout_ms) {
        delay(100);
    }
    if (WiFi.status() != WL_CONNECTED) {
        MAD_LOGW(kTag, "could not connect (status %d)", static_cast<int>(WiFi.status()));
        return false;
    }
    MAD_LOGI(kTag, "connected, RSSI %d dBm", static_cast<int>(WiFi.RSSI()));
    return true;
}

bool wifi_connected() {
    return WiFi.status() == WL_CONNECTED;
}

std::vector<WifiNetwork> wifi_scan() {
    const int count = WiFi.scanNetworks();
    std::vector<WifiNetwork> networks;
    for (int i = 0; i < count; ++i) {
        WifiNetwork network;
        network.ssid = WiFi.SSID(i).c_str();
        network.rssi = WiFi.RSSI(i);
        network.secured = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
        if (network.ssid.empty()) {
            continue;
        }
        auto same = std::find_if(networks.begin(), networks.end(),
                                 [&](const WifiNetwork& n) { return n.ssid == network.ssid; });
        if (same == networks.end()) {
            networks.push_back(network);
        } else if (network.rssi > same->rssi) {
            *same = network;
        }
    }
    WiFi.scanDelete();
    std::sort(networks.begin(), networks.end(),
              [](const WifiNetwork& a, const WifiNetwork& b) { return a.rssi > b.rssi; });
    return networks;
}

}  // namespace mad
