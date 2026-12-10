// MyAstroDisplay - HTTP(S) requests to the MyAstroBoard server.
//
// HTTPS certificates are checked against ESP-IDF's Mozilla CA bundle; plain HTTP is only ever used
// for addresses server_url.h accepted as private. Tokens travel in Authorization: Bearer, never in
// a URL, and are never logged.
#pragma once

#include <mutex>
#include <optional>
#include <string>

#include "server_url.h"

namespace mad {

struct HttpRequest {
    std::string path;           // After the server base, e.g. "/api/myastrodisplay/v1/info".
    std::string bearer;         // Empty: no Authorization header.
    std::string if_none_match;  // Empty: no If-None-Match header.
    std::string body;           // Non-empty: POST with a JSON body; empty: GET.
};

struct HttpResponse {
    int status = 0;  // HTTP status, or 0 when the server could not be reached.
    std::string body;
    std::string etag;
    std::optional<int> retry_after_s;
    std::string date;  // The Date header: the screen's clock (no NTP, no third party).
};

// Cloudflare Access service token, sent on every request when both parts are set.
void http_set_cf_access(const std::string& client_id, const std::string& client_secret);

// Language asked of the server (Accept-Language) on every request; empty: none sent.
void http_set_language(const std::string& tag);

HttpResponse http_send(const ServerUrl& server, const HttpRequest& request);

// Held by http_send() for each request, and by an over-the-air download for its whole length: one
// TLS session at a time, since each one takes about 40 KB of internal RAM.
std::mutex& http_session_lock();

}  // namespace mad
