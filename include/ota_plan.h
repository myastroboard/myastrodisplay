// MyAstroDisplay - over-the-air updates: what to install and when (ADR 0007).
//
//   ota.json on GitHub Pages -> newer than the running version, not a release that failed twice,
//   and its API in the server's /info "api_versions" -> download into the other OTA slot,
//   SHA-256 checked -> restart. The new version must reach the server within two minutes, else
//   the bootloader goes back to the previous one.
//
// Decides only; ota.h does the downloading and the flash. Hardware-free, so it runs in host tests.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace mad {

struct Version {
    int major = 0;
    int minor = 0;
    int patch = 0;
};

// "X.Y.Z" with plain numbers only: a development build ("0.0.0-dev") has no version.
std::optional<Version> parse_version(const std::string& text);
bool is_newer(const Version& candidate, const Version& running);

// ota.json, published with each release (.github/workflows/pages.yml):
// {"version": "0.2.0", "api": 1, "url": ".../myastrodisplay-0.2.0-ota.bin", "size": 1786704,
//  "sha256": "<64 hex>"}
struct OtaRelease {
    std::string version;
    int api = 0;
    std::string url;
    uint32_t size = 0;
    std::string sha256;  // Lower-case hex.
};

enum class OtaManifestError { None, NotJson, BadVersion, BadApi, BadUrl, BadSize, BadSha256 };

// Reads ota.json. The image must come from url_prefix (the same GitHub Pages site) and fit in
// max_size (one OTA slot).
OtaManifestError parse_ota_manifest(const char* json, std::size_t length,
                                    const std::string& url_prefix, uint32_t max_size,
                                    OtaRelease& out);
const char* ota_manifest_error_name(OtaManifestError error);

// What the screen remembers of its updates, across restarts (settings_store.h).
struct OtaMemory {
    std::string trying;  // Installed, not yet confirmed by reaching the server.
    std::string failed;  // The last version that had to be rolled back...
    int failures = 0;    // ...and how many times.
};

// A release that rolled back this many times is not tried again; a newer one is.
constexpr int kOtaMaxFailures = 2;

enum class OtaVerdict {
    Install,
    UpToDate,
    DevelopmentBuild,  // The running firmware has no release version: never replaced.
    GaveUp,            // This release rolled back kOtaMaxFailures times.
};

OtaVerdict ota_verdict(const OtaRelease& release, const std::string& running,
                       const OtaMemory& memory);
const char* ota_verdict_name(OtaVerdict verdict);

// At boot: a version being tried that is not the one running was rolled back by the bootloader.
// Returns the memory to store; rolled_back tells whether that happened.
OtaMemory ota_after_boot(const OtaMemory& stored, const std::string& running, bool& rolled_back);

// The running version reached the server: it is kept.
OtaMemory ota_confirmed(const OtaMemory& stored);

// When to look for an update: soon after boot, then once a day; an hour after a failed look.
// After a rollback, the first look waits a day: a server down for a few minutes after an update
// must not use up both tries of a release at once.
class OtaSchedule {
  public:
    static constexpr uint32_t kFirstCheckMs = 30 * 1000;  // Lets the first summary come first.
    static constexpr uint32_t kCheckEveryMs = 24u * 3600 * 1000;
    static constexpr uint32_t kRetryMs = 3600 * 1000;

    explicit OtaSchedule(uint32_t boot_ms = 0, bool after_rollback = false)
        : next_ms_(boot_ms + (after_rollback ? kCheckEveryMs : kFirstCheckMs)) {}

    bool due(uint32_t now_ms) const {
        return static_cast<int32_t>(now_ms - next_ms_) >= 0;
    }
    // The first look since boot installs at once (unplugging the screen forces an update).
    bool first() const {
        return checks_ == 0;
    }
    void checked(uint32_t now_ms, bool reached) {
        ++checks_;
        next_ms_ = now_ms + (reached ? kCheckEveryMs : kRetryMs);
    }

  private:
    uint32_t next_ms_;
    uint32_t checks_ = 0;
};

}  // namespace mad
