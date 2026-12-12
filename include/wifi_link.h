// MyAstroDisplay - the Wi-Fi station link.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace mad {

struct WifiNetwork {
    std::string ssid;
    int rssi = 0;
    bool secured = false;
};

// "myastrodisplay-xxxx", xxxx from the end of the Wi-Fi MAC address: the name routers show (DHCP
// hostname), unique per screen. The captive portal's access point uses the same suffix.
std::string wifi_device_name();

// Station mode with that hostname; credentials are not persisted by the core (settings_store
// keeps them).
void wifi_begin();

// Connects and waits up to timeout_ms. True when connected.
bool wifi_connect(const std::string& ssid, const std::string& password, uint32_t timeout_ms);

bool wifi_connected();

// Asks the network again without waiting (WifiRetry says when); wifi_connected() tells the outcome.
void wifi_reconnect(const std::string& ssid, const std::string& password);

// Visible networks, strongest first, one entry per SSID, hidden ones left out.
std::vector<WifiNetwork> wifi_scan();

}  // namespace mad
