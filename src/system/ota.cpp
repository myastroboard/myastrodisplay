// MyAstroDisplay - over-the-air updates: the background task and the rollback guard.
#include "ota.h"

#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include <mbedtls/sha256.h>

#include <algorithm>
#include <atomic>
#include <memory>
#include <mutex>

#include "config.h"
#include "http.h"
#include "log.h"
#include "ota_plan.h"
#include "server_info.h"
#include "settings_store.h"

// The Arduino core confirms a new version as soon as it starts, unless the application says it
// will do it itself: here, once the server has been reached (ota_confirm()).
extern "C" bool verifyRollbackLater() {
    return true;
}

namespace mad {
namespace {

constexpr const char* kTag = "ota";
constexpr uint32_t kConfirmWithinMs = 120000;  // D6: two minutes to reach the server.
constexpr uint32_t kStackBytes = 16 * 1024;    // TLS handshake, and the SHA-256 context.
constexpr UBaseType_t kPriority = 1;
constexpr BaseType_t kCore = 0;  // With the Wi-Fi stack; loop() and LVGL run on core 1.
constexpr uint16_t kTimeoutMs = 15000;
constexpr int32_t kConnectTimeoutMs = 10000;
constexpr size_t kChunk = 4096;
constexpr uint32_t kStallMs = 20000;  // No byte for this long: the download is given up.
constexpr size_t kMaxManifest = 2048;

bool g_pending = false;
uint32_t g_boot_ms = 0;
QueueHandle_t g_results = nullptr;  // OtaResult*, one at most.
std::atomic<bool> g_running{false};

struct Job {
    ServerUrl server;
};

std::unique_ptr<NetworkClientSecure> secure_client() {
    auto client = std::make_unique<NetworkClientSecure>();
    client->useBuiltinCACertBundle();  // ESP-IDF Mozilla bundle: github.io is checked.
    return client;
}

// GET on GitHub Pages: no server header, no token, nothing about the screen but its version.
bool begin_get(HTTPClient& http, NetworkClientSecure& client, const std::string& url) {
    http.setTimeout(kTimeoutMs);
    http.setConnectTimeout(kConnectTimeoutMs);
    http.setReuse(false);
    http.setUserAgent("MyAstroDisplay/" MAD_FIRMWARE_VERSION);
    return http.begin(client, url.c_str());
}

// ota.json, or empty when GitHub could not be reached.
std::string fetch_manifest() {
    const std::lock_guard<std::mutex> session(http_session_lock());
    auto client = secure_client();
    HTTPClient http;
    if (!begin_get(http, *client, MAD_OTA_MANIFEST_URL)) {
        return std::string();
    }
    const int code = http.GET();
    std::string body;
    if (code == HTTP_CODE_OK && http.getSize() <= static_cast<int>(kMaxManifest)) {
        body = http.getString().c_str();
    } else {
        MAD_LOGW(kTag, "ota.json: %s",
                 code > 0 ? String(code).c_str() : HTTPClient::errorToString(code).c_str());
    }
    http.end();
    return body;
}

// Does the server speak the API of the new version? Asked of /info, like the installer page does.
bool server_accepts(const ServerUrl& server, int api) {
    HttpRequest request;
    request.path = "/api/myastrodisplay/v1/info";
    const HttpResponse response = http_send(server, request);
    if (response.status != 200) {
        MAD_LOGW(kTag, "/info: HTTP %d, update postponed", response.status);
        return false;
    }
    ServerInfo info;
    const InfoCheck check =
        check_server_info(response.body.c_str(), response.body.size(), api, info);
    if (check != InfoCheck::Ok) {
        MAD_LOGI(kTag, "the server does not accept API v%d (%s): update postponed", api,
                 info_check_code(check));
        return false;
    }
    return true;
}

std::string to_hex(const uint8_t* bytes, size_t length) {
    static const char kDigits[] = "0123456789abcdef";
    std::string hex;
    hex.reserve(length * 2);
    for (size_t i = 0; i < length; ++i) {
        hex.push_back(kDigits[bytes[i] >> 4]);
        hex.push_back(kDigits[bytes[i] & 0x0F]);
    }
    return hex;
}

// Downloads the image into the other OTA slot, checks its SHA-256, and sets it to boot.
bool download(const OtaRelease& release) {
    const std::lock_guard<std::mutex> session(http_session_lock());
    auto client = secure_client();
    HTTPClient http;
    if (!begin_get(http, *client, release.url)) {
        return false;
    }
    const int code = http.GET();
    if (code != HTTP_CODE_OK || http.getSize() != static_cast<int>(release.size)) {
        MAD_LOGW(kTag, "image: HTTP %d, %d bytes (expected %u)", code, http.getSize(),
                 static_cast<unsigned>(release.size));
        http.end();
        return false;
    }
    if (!Update.begin(release.size, U_FLASH)) {
        MAD_LOGE(kTag, "cannot start writing: %s", Update.errorString());
        http.end();
        return false;
    }

    mbedtls_sha256_context sha;
    mbedtls_sha256_init(&sha);
    mbedtls_sha256_starts(&sha, 0);
    std::unique_ptr<uint8_t[]> buffer(new uint8_t[kChunk]);
    NetworkClient* stream = http.getStreamPtr();
    uint32_t written = 0;
    uint32_t last_byte_ms = millis();
    bool ok = true;
    int last_tenth = -1;
    while (written < release.size) {
        const size_t available = stream != nullptr ? stream->available() : 0;
        if (available == 0) {
            if (stream == nullptr || !stream->connected() || millis() - last_byte_ms > kStallMs) {
                MAD_LOGW(kTag, "download stopped at %u of %u bytes", static_cast<unsigned>(written),
                         static_cast<unsigned>(release.size));
                ok = false;
                break;
            }
            vTaskDelay(pdMS_TO_TICKS(5));
            continue;
        }
        const size_t wanted = std::min<size_t>({available, kChunk, release.size - written});
        const int got = stream->read(buffer.get(), wanted);
        if (got <= 0) {
            continue;
        }
        last_byte_ms = millis();
        mbedtls_sha256_update(&sha, buffer.get(), got);
        if (Update.write(buffer.get(), got) != static_cast<size_t>(got)) {
            MAD_LOGE(kTag, "write failed: %s", Update.errorString());
            ok = false;
            break;
        }
        written += got;
        const int tenth = static_cast<int>(static_cast<uint64_t>(written) * 10 / release.size);
        if (tenth != last_tenth) {
            last_tenth = tenth;
            MAD_LOGI(kTag, "downloading %s: %d%%", release.version.c_str(), tenth * 10);
        }
    }
    http.end();

    uint8_t digest[32];
    mbedtls_sha256_finish(&sha, digest);
    mbedtls_sha256_free(&sha);
    if (ok && to_hex(digest, sizeof(digest)) != release.sha256) {
        MAD_LOGE(kTag, "SHA-256 mismatch: image discarded");
        ok = false;
    }
    if (!ok) {
        Update.abort();
        return false;
    }
    if (!Update.end()) {  // Checks the image, then sets it to boot.
        MAD_LOGE(kTag, "image refused: %s", Update.errorString());
        return false;
    }
    return true;
}

OtaResult look(const ServerUrl& server) {
    OtaResult result;
    const std::string body = fetch_manifest();
    if (body.empty()) {
        return result;
    }
    result.reached = true;

    const esp_partition_t* slot = esp_ota_get_next_update_partition(nullptr);
    OtaRelease release;
    const OtaManifestError error = parse_ota_manifest(body.c_str(), body.size(), MAD_OTA_BASE_URL,
                                                      slot != nullptr ? slot->size : 0, release);
    if (error != OtaManifestError::None) {
        MAD_LOGW(kTag, "ota.json refused: %s", ota_manifest_error_name(error));
        return result;
    }
    result.version = release.version;
    const OtaVerdict verdict = ota_verdict(release, MAD_FIRMWARE_VERSION, settings_load_ota());
    MAD_LOGI(kTag, "latest release %s, running %s: %s", release.version.c_str(),
             MAD_FIRMWARE_VERSION, ota_verdict_name(verdict));
    if (verdict != OtaVerdict::Install || !server_accepts(server, release.api)) {
        return result;
    }
    if (!download(release)) {
        return result;
    }
    OtaMemory memory = settings_load_ota();
    memory.trying = release.version;
    settings_save_ota(memory);
    MAD_LOGI(kTag, "%s written, starts at the next restart", release.version.c_str());
    result.ready = true;
    return result;
}

void run(void* arg) {
    std::unique_ptr<Job> job(static_cast<Job*>(arg));
    auto* result = new OtaResult(look(job->server));
    job.reset();
    if (xQueueSend(g_results, &result, 0) != pdTRUE) {
        delete result;
    }
    g_running = false;
    vTaskDelete(nullptr);
}

}  // namespace

bool ota_begin(uint32_t now_ms) {
    g_boot_ms = now_ms;
    g_results = xQueueCreate(1, sizeof(OtaResult*));

    bool rolled_back = false;
    const OtaMemory stored = settings_load_ota();
    const OtaMemory memory = ota_after_boot(stored, MAD_FIRMWARE_VERSION, rolled_back);
    if (rolled_back) {
        MAD_LOGW(kTag,
                 "%s did not reach the server and was rolled back (%d time(s)), next look in a day",
                 memory.failed.c_str(), memory.failures);
        settings_save_ota(memory);
    }

    const esp_partition_t* running = esp_ota_get_running_partition();
    esp_ota_img_states_t state;
    g_pending = running != nullptr && esp_ota_get_state_partition(running, &state) == ESP_OK &&
                state == ESP_OTA_IMG_PENDING_VERIFY;
    if (g_pending) {
        MAD_LOGI(kTag, "new version %s: waiting for the server to confirm it",
                 MAD_FIRMWARE_VERSION);
    }
    return rolled_back;
}

bool ota_pending_verify() {
    return g_pending;
}

void ota_confirm() {
    if (!g_pending) {
        return;
    }
    g_pending = false;
    esp_ota_mark_app_valid_cancel_rollback();
    settings_save_ota(ota_confirmed(settings_load_ota()));
    MAD_LOGI(kTag, "%s confirmed", MAD_FIRMWARE_VERSION);
}

void ota_check_rollback(uint32_t now_ms) {
    if (g_pending && now_ms - g_boot_ms >= kConfirmWithinMs) {
        MAD_LOGE(kTag, "%s did not reach the server in %u s: back to the previous version",
                 MAD_FIRMWARE_VERSION, static_cast<unsigned>(kConfirmWithinMs / 1000));
        esp_ota_mark_app_invalid_rollback_and_reboot();
    }
}

bool ota_start(const ServerUrl& server) {
    if (g_running || g_results == nullptr) {
        return false;
    }
    g_running = true;
    auto* job = new Job{server};
    if (xTaskCreatePinnedToCore(run, "ota", kStackBytes, job, kPriority, nullptr, kCore) !=
        pdPASS) {
        MAD_LOGE(kTag, "cannot start the update task");
        delete job;
        g_running = false;
        return false;
    }
    return true;
}

bool ota_poll(OtaResult& out) {
    OtaResult* result = nullptr;
    if (g_results == nullptr || xQueueReceive(g_results, &result, 0) != pdTRUE ||
        result == nullptr) {
        return false;
    }
    out = *result;
    delete result;
    return true;
}

}  // namespace mad
