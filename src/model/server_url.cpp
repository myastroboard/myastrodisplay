// MyAstroDisplay - server address checks.
#include "server_url.h"

#include <cctype>
#include <cstdlib>

namespace mad {
namespace {

std::string lower(std::string text) {
    for (char& c : text) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return text;
}

std::string trim(const std::string& text) {
    std::size_t first = 0;
    std::size_t last = text.size();
    while (first < last && std::isspace(static_cast<unsigned char>(text[first]))) {
        ++first;
    }
    while (last > first && std::isspace(static_cast<unsigned char>(text[last - 1]))) {
        --last;
    }
    return text.substr(first, last - first);
}

bool ends_with(const std::string& text, const std::string& suffix) {
    return text.size() >= suffix.size() &&
           text.compare(text.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// Hostname labels (letters, digits, hyphens, not at the ends) or a dotted quad.
bool valid_host(const std::string& host) {
    if (host.empty() || host.size() > 253 || host.front() == '.' || host.back() == '.') {
        return false;
    }
    std::size_t label_length = 0;
    for (std::size_t i = 0; i < host.size(); ++i) {
        const char c = host[i];
        if (c == '.') {
            if (label_length == 0 || host[i - 1] == '-') {
                return false;
            }
            label_length = 0;
            continue;
        }
        if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '-')) {
            return false;
        }
        if (c == '-' && label_length == 0) {
            return false;
        }
        if (++label_length > 63) {
            return false;
        }
    }
    return host.back() != '-';
}

// Parses "a.b.c.d"; false when host is not exactly a dotted quad.
bool parse_ipv4(const std::string& host, int (&octets)[4]) {
    std::size_t pos = 0;
    for (int i = 0; i < 4; ++i) {
        std::size_t digits = 0;
        int value = 0;
        while (pos < host.size() && std::isdigit(static_cast<unsigned char>(host[pos]))) {
            value = value * 10 + (host[pos] - '0');
            ++pos;
            if (++digits > 3) {
                return false;
            }
        }
        if (digits == 0 || value > 255) {
            return false;
        }
        octets[i] = value;
        if (i < 3) {
            if (pos >= host.size() || host[pos] != '.') {
                return false;
            }
            ++pos;
        }
    }
    return pos == host.size();
}

}  // namespace

bool is_rfc1918(const std::string& host) {
    int o[4];
    if (!parse_ipv4(host, o)) {
        return false;
    }
    return o[0] == 10 || (o[0] == 172 && o[1] >= 16 && o[1] <= 31) || (o[0] == 192 && o[1] == 168);
}

UrlError parse_server_url(const std::string& text, ServerUrl& out) {
    const std::string url = trim(text);
    if (url.empty()) {
        return UrlError::Empty;
    }
    if (url.size() > kMaxServerUrlLength) {
        return UrlError::TooLong;
    }

    const std::string head = lower(url.substr(0, 8));
    bool https = false;
    std::size_t rest_at = 0;
    if (head.rfind("https://", 0) == 0) {
        https = true;
        rest_at = 8;
    } else if (head.rfind("http://", 0) == 0) {
        rest_at = 7;
    } else {
        return UrlError::BadScheme;
    }

    std::string rest = url.substr(rest_at);
    if (rest.find_first_of("?#") != std::string::npos) {
        return UrlError::HasQuery;
    }
    const std::size_t slash = rest.find('/');
    const std::string authority = rest.substr(0, slash);
    std::string path = slash == std::string::npos ? "" : rest.substr(slash);
    if (authority.find('@') != std::string::npos) {
        return UrlError::HasCredentials;
    }
    if (authority.find_first_of("[]") != std::string::npos) {
        return UrlError::BadHost;  // IPv6 literals are not supported.
    }

    std::string host = authority;
    std::string port;
    const std::size_t colon = authority.find(':');
    if (colon != std::string::npos) {
        host = authority.substr(0, colon);
        port = authority.substr(colon + 1);
        if (port.empty() || port.size() > 5) {
            return UrlError::BadPort;
        }
        for (char c : port) {
            if (!std::isdigit(static_cast<unsigned char>(c))) {
                return UrlError::BadPort;
            }
        }
        const long number = std::strtol(port.c_str(), nullptr, 10);
        if (number < 1 || number > 65535) {
            return UrlError::BadPort;
        }
    }
    host = lower(host);
    if (!valid_host(host)) {
        return UrlError::BadHost;
    }
    if (!https && !is_rfc1918(host) && !ends_with(host, ".local")) {
        return UrlError::HttpNotPrivate;
    }

    while (!path.empty() && path.back() == '/') {
        path.pop_back();
    }
    ServerUrl parsed;
    parsed.https = https;
    parsed.base = (https ? "https://" : "http://") + host + (port.empty() ? "" : ":" + port) + path;
    out = parsed;
    return UrlError::None;
}

const char* url_error_message(UrlError error) {
    switch (error) {
        case UrlError::None:
            return "ok";
        case UrlError::Empty:
            return "the address is empty";
        case UrlError::TooLong:
            return "the address is too long";
        case UrlError::BadScheme:
            return "the address must start with http:// or https://";
        case UrlError::HasCredentials:
            return "the address must not contain a user name or password";
        case UrlError::HasQuery:
            return "the address must not contain ? or #";
        case UrlError::BadHost:
            return "the server name is not valid";
        case UrlError::BadPort:
            return "the port is not valid";
        case UrlError::HttpNotPrivate:
            return "http:// is only allowed on the local network (192.168.x.x, 10.x.x.x, "
                   "172.16-31.x.x or .local): use https://";
    }
    return "unknown error";
}

}  // namespace mad
