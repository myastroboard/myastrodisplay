// MyAstroDisplay - the MyAstroBoard server address typed at setup.
//
// Contract (CLAUDE.md): HTTPS is validated against the CA bundle; plain HTTP is accepted only for a
// private (RFC 1918) IPv4 address or a .local name, so a token never crosses the Internet in clear.
#pragma once

#include <string>

namespace mad {

enum class UrlError {
    None,
    Empty,
    TooLong,
    BadScheme,       // Not http:// or https://.
    HasCredentials,  // user:password@ in the address.
    HasQuery,        // ? or # in the address.
    BadHost,
    BadPort,
    HttpNotPrivate,  // http:// to a public address.
};

struct ServerUrl {
    // Normalized: lowercase scheme and host, no trailing slash. API paths go after it.
    std::string base;
    bool https = false;
};

constexpr std::size_t kMaxServerUrlLength = 200;

// Checks and normalizes what the user typed. On error, out is left unchanged.
UrlError parse_server_url(const std::string& text, ServerUrl& out);

// A short English reason, for the setup page and the log.
const char* url_error_message(UrlError error);

// True for 10/8, 172.16/12 and 192.168/16 dotted-quad addresses.
bool is_rfc1918(const std::string& host);

}  // namespace mad
