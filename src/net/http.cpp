// MyAstroDisplay - HTTP(S) client (Arduino HTTPClient over NetworkClient / NetworkClientSecure).
#include "http.h"

#include <HTTPClient.h>
#include <NetworkClient.h>
#include <NetworkClientSecure.h>

#include <algorithm>
#include <cstdlib>
#include <memory>
#include <mutex>

#include "config.h"
#include "log.h"

namespace mad {
namespace {

constexpr const char* kTag = "http";
constexpr uint16_t kTimeoutMs = 10000;
constexpr int32_t kConnectTimeoutMs = 8000;
constexpr uint32_t kBodyPauseMs = 5;               // Between two looks at a silent socket.
constexpr std::size_t kMaxBodyBytes = 256 * 1024;  // A summary is a few kB.

// Set from loop(), read by the HTTP task (http_worker.h): copied under the lock.
std::mutex g_settings_lock;
std::string g_cf_client_id;
std::string g_cf_client_secret;
std::string g_language;

std::mutex g_session;

// Retry-After in seconds; the HTTP-date form is not used by MyAstroBoard and is ignored.
std::optional<int> parse_retry_after(const String& value) {
    if (value.isEmpty()) {
        return std::nullopt;
    }
    char* end = nullptr;
    const long seconds = std::strtol(value.c_str(), &end, 10);
    if (end == value.c_str() || *end != '\0' || seconds < 0 || seconds > 24 * 3600) {
        return std::nullopt;
    }
    return static_cast<int>(seconds);
}

// Reads the body here, not with HTTPClient: its loops wait for data by spinning
// (Stream::timedRead, up to the read timeout, no yield), so a server stalling in the middle of an
// answer starved the idle task on core 0 until the task watchdog restarted the chip. This loop
// sleeps while nothing arrives. The request is HTTP/1.0, so no chunks: the body ends at its
// Content-Length, or when the server closes. False when it stalls, is cut short or is too big.
bool read_body(HTTPClient& http, std::string& body) {
    NetworkClient* stream = http.getStreamPtr();
    if (stream == nullptr) {
        return false;
    }
    int remaining = http.getSize();  // -1: until the server closes.
    uint8_t buffer[512];
    uint32_t last_data_ms = millis();
    while (remaining != 0) {
        const int available = stream->available();
        if (available > 0) {
            std::size_t want = std::min<std::size_t>(available, sizeof(buffer));
            if (remaining > 0) {
                want = std::min<std::size_t>(want, remaining);
            }
            const int got = stream->read(buffer, want);
            if (got > 0) {
                body.append(reinterpret_cast<const char*>(buffer), got);
                if (body.size() > kMaxBodyBytes) {
                    return false;
                }
                if (remaining > 0) {
                    remaining -= got;
                }
                last_data_ms = millis();
                continue;
            }
        } else if (!stream->connected()) {
            return remaining < 0;  // Closed: the end of an unsized body, else one cut short.
        }
        if (millis() - last_data_ms >= kTimeoutMs) {
            return false;
        }
        delay(kBodyPauseMs);
    }
    return true;
}

}  // namespace

void http_set_cf_access(const std::string& client_id, const std::string& client_secret) {
    const std::lock_guard<std::mutex> lock(g_settings_lock);
    g_cf_client_id = client_id;
    g_cf_client_secret = client_secret;
}

void http_set_language(const std::string& tag) {
    const std::lock_guard<std::mutex> lock(g_settings_lock);
    g_language = tag;
}

std::mutex& http_session_lock() {
    return g_session;
}

HttpResponse http_send(const ServerUrl& server, const HttpRequest& request) {
    const std::lock_guard<std::mutex> session(g_session);
    HttpResponse response;
    std::string cf_client_id;
    std::string cf_client_secret;
    std::string language;
    {
        const std::lock_guard<std::mutex> lock(g_settings_lock);
        cf_client_id = g_cf_client_id;
        cf_client_secret = g_cf_client_secret;
        language = g_language;
    }

    std::unique_ptr<NetworkClient> client;
    if (server.https) {
        auto secure = std::make_unique<NetworkClientSecure>();
        secure->useBuiltinCACertBundle();  // ESP-IDF Mozilla bundle: certificates are checked.
        client = std::move(secure);
    } else {
        client = std::make_unique<NetworkClient>();
    }

    HTTPClient http;
    http.setTimeout(kTimeoutMs);
    http.setConnectTimeout(kConnectTimeoutMs);
    http.setReuse(false);
    http.useHTTP10(true);  // No chunked answer: read_body() needs none.
    http.setUserAgent("MyAstroDisplay/" MAD_FIRMWARE_VERSION);
    const std::string url = server.base + request.path;
    if (!http.begin(*client, url.c_str())) {
        MAD_LOGW(kTag, "%s: invalid request", request.path.c_str());
        return response;
    }
    const char* collected[] = {"ETag", "Retry-After", "Date"};
    http.collectHeaders(collected, 3);

    http.addHeader("Accept", "application/json");
    http.addHeader("X-MyAstroDisplay-Firmware", MAD_FIRMWARE_VERSION);
    if (!language.empty()) {
        http.addHeader("Accept-Language", language.c_str());
    }
    if (!request.bearer.empty()) {
        http.addHeader("Authorization", ("Bearer " + request.bearer).c_str());
    }
    if (!request.if_none_match.empty()) {
        http.addHeader("If-None-Match", request.if_none_match.c_str());
    }
    if (!cf_client_id.empty() && !cf_client_secret.empty()) {
        http.addHeader("CF-Access-Client-Id", cf_client_id.c_str());
        http.addHeader("CF-Access-Client-Secret", cf_client_secret.c_str());
    }

    int code = 0;
    if (request.body.empty()) {
        code = http.GET();
    } else {
        http.addHeader("Content-Type", "application/json");
        code = http.POST(reinterpret_cast<uint8_t*>(const_cast<char*>(request.body.data())),
                         request.body.size());
    }
    if (code <= 0) {
        MAD_LOGW(kTag, "%s: %s", request.path.c_str(), HTTPClient::errorToString(code).c_str());
        http.end();
        return response;
    }

    // A 304 has no body: reading one would wait for nothing.
    if (code != 304 && code != 204 && !read_body(http, response.body)) {
        MAD_LOGW(kTag, "%s: HTTP %d, body stalled or cut short after %u bytes",
                 request.path.c_str(), code, static_cast<unsigned>(response.body.size()));
        http.end();
        return HttpResponse();  // As unreachable: the next try comes at the usual pace.
    }
    response.status = code;
    response.etag = http.header("ETag").c_str();
    response.retry_after_s = parse_retry_after(http.header("Retry-After"));
    response.date = http.header("Date").c_str();
    http.end();
    MAD_LOGD(kTag, "%s: %d (%u bytes)", request.path.c_str(), code,
             static_cast<unsigned>(response.body.size()));
    return response;
}

}  // namespace mad
