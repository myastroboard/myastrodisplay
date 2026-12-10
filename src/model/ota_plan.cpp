// MyAstroDisplay - over-the-air update decisions.
#include "ota_plan.h"

#include <ArduinoJson.h>

#include <cctype>
#include <cstdlib>

namespace mad {
namespace {

constexpr int kMaxVersionPart = 9999;

// A plain decimal number, no sign, no leading "+" or spaces; false past kMaxVersionPart.
bool read_part(const std::string& text, std::size_t& at, int& out) {
    const std::size_t start = at;
    long value = 0;
    while (at < text.size() && std::isdigit(static_cast<unsigned char>(text[at])) != 0) {
        value = value * 10 + (text[at] - '0');
        if (value > kMaxVersionPart) {
            return false;
        }
        ++at;
    }
    if (at == start) {
        return false;
    }
    out = static_cast<int>(value);
    return true;
}

bool is_sha256_hex(const std::string& text) {
    if (text.size() != 64) {
        return false;
    }
    for (const char c : text) {
        const bool digit = c >= '0' && c <= '9';
        const bool lower = c >= 'a' && c <= 'f';
        if (!digit && !lower) {
            return false;
        }
    }
    return true;
}

}  // namespace

std::optional<Version> parse_version(const std::string& text) {
    Version version;
    std::size_t at = 0;
    if (!read_part(text, at, version.major) || at >= text.size() || text[at] != '.') {
        return std::nullopt;
    }
    ++at;
    if (!read_part(text, at, version.minor) || at >= text.size() || text[at] != '.') {
        return std::nullopt;
    }
    ++at;
    if (!read_part(text, at, version.patch) || at != text.size()) {
        return std::nullopt;
    }
    return version;
}

bool is_newer(const Version& candidate, const Version& running) {
    if (candidate.major != running.major) {
        return candidate.major > running.major;
    }
    if (candidate.minor != running.minor) {
        return candidate.minor > running.minor;
    }
    return candidate.patch > running.patch;
}

OtaManifestError parse_ota_manifest(const char* json, std::size_t length,
                                    const std::string& url_prefix, uint32_t max_size,
                                    OtaRelease& out) {
    JsonDocument doc;
    if (deserializeJson(doc, json, length) != DeserializationError::Ok ||
        !doc.is<JsonObjectConst>()) {
        return OtaManifestError::NotJson;
    }
    OtaRelease release;
    const char* version = doc["version"].as<const char*>();
    if (version == nullptr || !parse_version(version)) {
        return OtaManifestError::BadVersion;
    }
    release.version = version;

    if (!doc["api"].is<int>() || doc["api"].as<int>() < 1) {
        return OtaManifestError::BadApi;
    }
    release.api = doc["api"].as<int>();

    // Only from the site this firmware trusts, over HTTPS, and nothing after the file name.
    const char* url = doc["url"].as<const char*>();
    if (url == nullptr) {
        return OtaManifestError::BadUrl;
    }
    release.url = url;
    if (url_prefix.empty() || release.url.compare(0, url_prefix.size(), url_prefix) != 0 ||
        release.url.size() == url_prefix.size() ||
        release.url.find_first_of("?#\\ ") != std::string::npos ||
        release.url.find("..") != std::string::npos) {
        return OtaManifestError::BadUrl;
    }

    if (!doc["size"].is<uint32_t>() || doc["size"].as<uint32_t>() == 0 ||
        doc["size"].as<uint32_t>() > max_size) {
        return OtaManifestError::BadSize;
    }
    release.size = doc["size"].as<uint32_t>();

    const char* sha256 = doc["sha256"].as<const char*>();
    if (sha256 == nullptr || !is_sha256_hex(sha256)) {
        return OtaManifestError::BadSha256;
    }
    release.sha256 = sha256;

    out = release;
    return OtaManifestError::None;
}

const char* ota_manifest_error_name(OtaManifestError error) {
    switch (error) {
        case OtaManifestError::None:
            return "none";
        case OtaManifestError::NotJson:
            return "not JSON";
        case OtaManifestError::BadVersion:
            return "bad version";
        case OtaManifestError::BadApi:
            return "bad api";
        case OtaManifestError::BadUrl:
            return "bad url";
        case OtaManifestError::BadSize:
            return "bad size";
        case OtaManifestError::BadSha256:
            return "bad sha256";
    }
    return "unknown";
}

OtaVerdict ota_verdict(const OtaRelease& release, const std::string& running,
                       const OtaMemory& memory) {
    const std::optional<Version> current = parse_version(running);
    if (!current) {
        return OtaVerdict::DevelopmentBuild;
    }
    const std::optional<Version> offered = parse_version(release.version);
    if (!offered || !is_newer(*offered, *current)) {
        return OtaVerdict::UpToDate;
    }
    if (release.version == memory.failed && memory.failures >= kOtaMaxFailures) {
        return OtaVerdict::GaveUp;
    }
    return OtaVerdict::Install;
}

const char* ota_verdict_name(OtaVerdict verdict) {
    switch (verdict) {
        case OtaVerdict::Install:
            return "install";
        case OtaVerdict::UpToDate:
            return "up to date";
        case OtaVerdict::DevelopmentBuild:
            return "development build";
        case OtaVerdict::GaveUp:
            return "gave up on this release";
    }
    return "unknown";
}

OtaMemory ota_after_boot(const OtaMemory& stored, const std::string& running, bool& rolled_back) {
    OtaMemory memory = stored;
    rolled_back = !stored.trying.empty() && stored.trying != running;
    if (rolled_back) {
        memory.failures = stored.failed == stored.trying ? stored.failures + 1 : 1;
        memory.failed = stored.trying;
        memory.trying.clear();
    }
    return memory;
}

OtaMemory ota_confirmed(const OtaMemory& stored) {
    OtaMemory memory = stored;
    if (!memory.trying.empty() && memory.trying == memory.failed) {
        memory.failed.clear();  // It works after all (the earlier failure was the network).
        memory.failures = 0;
    }
    memory.trying.clear();
    return memory;
}

}  // namespace mad
