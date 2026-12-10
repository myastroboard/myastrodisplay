// MyAstroDisplay - settings in NVS (Arduino Preferences, namespace "mad").
#include "settings_store.h"

#include <Preferences.h>

#include "display_settings.h"
#include "log.h"

namespace mad {
namespace {

constexpr const char* kTag = "settings";
constexpr const char* kNamespace = "mad";
// NVS keys: 15 characters at most.
constexpr const char* kWifiSsid = "wifi_ssid";
constexpr const char* kWifiPassword = "wifi_pass";
constexpr const char* kServerUrl = "server_url";
constexpr const char* kToken = "token";
constexpr const char* kCfClientId = "cf_id";
constexpr const char* kCfClientSecret = "cf_secret";
constexpr const char* kRotation = "rotation";
constexpr const char* kLanguage = "lang";
constexpr const char* kLabels = "labels";  // JSON object.
constexpr const char* kOtaTrying = "ota_trying";
constexpr const char* kOtaFailed = "ota_failed";
constexpr const char* kOtaFailures = "ota_failures";

Preferences g_prefs;

// A missing key is normal (not set yet): checked first, since Preferences logs it as an error.
std::string read(const char* key) {
    if (!g_prefs.isKey(key)) {
        return std::string();
    }
    return std::string(g_prefs.getString(key, "").c_str());
}

int read_short(const char* key, int fallback) {
    return g_prefs.isKey(key) ? g_prefs.getShort(key, fallback) : fallback;
}

void write(const char* key, const std::string& value) {
    if (g_prefs.putString(key, value.c_str()) != value.size()) {
        MAD_LOGE(kTag, "cannot write %s", key);  // The key name only, never the value.
    }
}

}  // namespace

void settings_begin() {
    if (!g_prefs.begin(kNamespace, false)) {
        MAD_LOGE(kTag, "cannot open NVS namespace %s", kNamespace);
    }
}

StoredSettings settings_load() {
    StoredSettings settings;
    settings.wifi_ssid = read(kWifiSsid);
    settings.wifi_password = read(kWifiPassword);
    settings.server_url = read(kServerUrl);
    settings.token = read(kToken);
    settings.cf_client_id = read(kCfClientId);
    settings.cf_client_secret = read(kCfClientSecret);
    const int rotation = read_short(kRotation, kDefaultRotation);
    settings.rotation = is_valid_rotation(rotation) ? rotation : kDefaultRotation;
    settings.language = read(kLanguage);
    const std::string labels = read(kLabels);
    if (!labels.empty() && !labels_from_json(labels.c_str(), labels.size(), settings.labels)) {
        MAD_LOGW(kTag, "stored labels unreadable, built-in English applies");
    }
    MAD_LOGI(kTag, "loaded: wifi %s, server %s, %s, %u labels",
             settings.wifi_ssid.empty() ? "unset" : "set",
             settings.server_url.empty() ? "unset" : settings.server_url.c_str(),
             settings.token.empty() ? "not paired" : "paired",
             static_cast<unsigned>(settings.labels.size()));
    return settings;
}

void settings_save_wifi(const std::string& ssid, const std::string& password) {
    write(kWifiSsid, ssid);
    write(kWifiPassword, password);
}

void settings_save_server(const std::string& base_url) {
    // A device token belongs to the server that issued it: never sent to another one.
    if (read(kServerUrl) != base_url && g_prefs.isKey(kToken)) {
        g_prefs.remove(kToken);
        MAD_LOGI(kTag, "new server: pairing again");
    }
    write(kServerUrl, base_url);
}

void settings_save_token(const std::string& token) {
    write(kToken, token);
}

void settings_save_rotation(int degrees) {
    if (is_valid_rotation(degrees) && read_short(kRotation, kDefaultRotation) != degrees) {
        g_prefs.putShort(kRotation, static_cast<int16_t>(degrees));
    }
}

void settings_save_language(const std::string& tag) {
    write(kLanguage, tag);
}

void settings_save_labels(const Labels& labels) {
    const std::string json = labels_to_json(labels);
    if (read(kLabels) != json) {
        write(kLabels, json);
    }
}

OtaMemory settings_load_ota() {
    OtaMemory memory;
    memory.trying = read(kOtaTrying);
    memory.failed = read(kOtaFailed);
    memory.failures = read_short(kOtaFailures, 0);
    return memory;
}

void settings_save_ota(const OtaMemory& memory) {
    // A missing key reads as empty: removed rather than written empty.
    const auto save = [](const char* key, const std::string& value) {
        if (value.empty()) {
            if (g_prefs.isKey(key)) {
                g_prefs.remove(key);
            }
        } else if (read(key) != value) {
            write(key, value);
        }
    };
    save(kOtaTrying, memory.trying);
    save(kOtaFailed, memory.failed);
    if (read_short(kOtaFailures, 0) != memory.failures) {
        g_prefs.putShort(kOtaFailures, static_cast<int16_t>(memory.failures));
    }
}

void settings_clear_token() {
    g_prefs.remove(kToken);
}

void settings_erase_all() {
    g_prefs.clear();
    MAD_LOGW(kTag, "all settings erased");
}

}  // namespace mad
