// Tests for src/model/ota_plan.cpp: which over-the-air update to install, and when to look.
#include <unity.h>

#include <cstring>
#include <string>

#include "ota_plan.h"

using mad::OtaManifestError;
using mad::OtaMemory;
using mad::OtaRelease;
using mad::OtaSchedule;
using mad::OtaVerdict;

namespace {

const std::string kPrefix = "https://myastroboard.github.io/myastrodisplay/firmware/";
constexpr uint32_t kSlot = 0x600000;
const char* kSha = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";

OtaManifestError parse(const std::string& json, OtaRelease& out) {
    return mad::parse_ota_manifest(json.c_str(), json.size(), kPrefix, kSlot, out);
}

// A valid ota.json with one field replaced by `field` (a "key": value pair), or as is.
std::string manifest(const std::string& field = "") {
    std::string version = R"("version": "0.2.0")";
    std::string api = R"("api": 1)";
    std::string url = R"("url": ")" + kPrefix + R"(myastrodisplay-0.2.0-ota.bin")";
    std::string size = R"("size": 1786704)";
    std::string sha = std::string(R"("sha256": ")") + kSha + "\"";
    if (field.rfind("\"version\"", 0) == 0)
        version = field;
    if (field.rfind("\"api\"", 0) == 0)
        api = field;
    if (field.rfind("\"url\"", 0) == 0)
        url = field;
    if (field.rfind("\"size\"", 0) == 0)
        size = field;
    if (field.rfind("\"sha256\"", 0) == 0)
        sha = field;
    return "{" + version + ", " + api + ", " + url + ", " + size + ", " + sha + "}";
}

int as_int(OtaManifestError value) {
    return static_cast<int>(value);
}

int as_int(OtaVerdict value) {
    return static_cast<int>(value);
}

OtaRelease release(const char* version) {
    OtaRelease r;
    r.version = version;
    return r;
}

}  // namespace

void setUp() {}
void tearDown() {}

/** Release versions are three plain numbers. */
void test_parse_version() {
    const auto v = mad::parse_version("1.10.3");
    TEST_ASSERT_TRUE(v.has_value());
    TEST_ASSERT_EQUAL_INT(1, v->major);
    TEST_ASSERT_EQUAL_INT(10, v->minor);
    TEST_ASSERT_EQUAL_INT(3, v->patch);
}

/** A development build, a pre-release or anything malformed has no version. */
void test_parse_version_rejects() {
    const char* bad[] = {"0.0.0-dev", "1.2",    "1.2.3.4", "v1.2.3", "1..3",     "",
                         "1.2.x",     " 1.2.3", "1.2.3 ",  "-1.2.3", "99999.0.0"};
    for (const char* text : bad) {
        TEST_ASSERT_FALSE_MESSAGE(mad::parse_version(text).has_value(), text);
    }
}

/** Versions compare part by part, as numbers (0.10.0 comes after 0.9.0). */
void test_is_newer() {
    const auto older = *mad::parse_version("0.9.0");
    const auto newer = *mad::parse_version("0.10.0");
    TEST_ASSERT_TRUE(mad::is_newer(newer, older));
    TEST_ASSERT_FALSE(mad::is_newer(older, newer));
    TEST_ASSERT_FALSE(mad::is_newer(newer, newer));
    TEST_ASSERT_TRUE(mad::is_newer(*mad::parse_version("1.0.0"), *mad::parse_version("0.99.99")));
    TEST_ASSERT_TRUE(mad::is_newer(*mad::parse_version("0.1.1"), *mad::parse_version("0.1.0")));
}

/** The published ota.json is read field by field. */
void test_manifest_ok() {
    OtaRelease out;
    TEST_ASSERT_EQUAL_INT(as_int(OtaManifestError::None), as_int(parse(manifest(), out)));
    TEST_ASSERT_EQUAL_STRING("0.2.0", out.version.c_str());
    TEST_ASSERT_EQUAL_INT(1, out.api);
    TEST_ASSERT_EQUAL_STRING((kPrefix + "myastrodisplay-0.2.0-ota.bin").c_str(), out.url.c_str());
    TEST_ASSERT_EQUAL_UINT32(1786704, out.size);
    TEST_ASSERT_EQUAL_STRING(kSha, out.sha256.c_str());
}

/** Fields the firmware does not know (release notes...) are ignored. */
void test_manifest_extra_fields() {
    std::string json = manifest();
    json.insert(1, R"("notes": "https://example.org", )");
    OtaRelease out;
    TEST_ASSERT_EQUAL_INT(as_int(OtaManifestError::None), as_int(parse(json, out)));
}

/** Something that is not a JSON object is refused. */
void test_manifest_not_json() {
    OtaRelease out;
    TEST_ASSERT_EQUAL_INT(as_int(OtaManifestError::NotJson), as_int(parse("<html>", out)));
    TEST_ASSERT_EQUAL_INT(as_int(OtaManifestError::NotJson), as_int(parse("[1, 2]", out)));
}

/** A version that is not a release version is refused. */
void test_manifest_bad_version() {
    OtaRelease out;
    TEST_ASSERT_EQUAL_INT(as_int(OtaManifestError::BadVersion),
                          as_int(parse(manifest(R"("version": "0.2.0-beta")"), out)));
    TEST_ASSERT_EQUAL_INT(as_int(OtaManifestError::BadVersion),
                          as_int(parse(manifest(R"("version": 2)"), out)));
}

/** The API version must be a positive number. */
void test_manifest_bad_api() {
    OtaRelease out;
    TEST_ASSERT_EQUAL_INT(as_int(OtaManifestError::BadApi),
                          as_int(parse(manifest(R"("api": "1")"), out)));
    TEST_ASSERT_EQUAL_INT(as_int(OtaManifestError::BadApi),
                          as_int(parse(manifest(R"("api": 0)"), out)));
}

/** The image only comes from the trusted site, over HTTPS, without query or path tricks. */
void test_manifest_bad_url() {
    const char* bad[] = {
        R"("url": "https://example.org/myastrodisplay-0.2.0-ota.bin")",
        R"("url": "http://myastroboard.github.io/myastrodisplay/firmware/a.bin")",
        R"("url": "https://myastroboard.github.io/myastrodisplay/firmware/")",
        R"("url": "https://myastroboard.github.io/myastrodisplay/firmware/../x.bin")",
        R"("url": "https://myastroboard.github.io/myastrodisplay/firmware/a.bin?x=1")",
        R"("url": "https://myastroboard.github.io/myastrodisplay/firmwarex/a.bin")",
        R"("url": null)",
    };
    for (const char* field : bad) {
        OtaRelease out;
        TEST_ASSERT_EQUAL_INT_MESSAGE(as_int(OtaManifestError::BadUrl),
                                      as_int(parse(manifest(field), out)), field);
    }
}

/** The image must have a size, and fit in one OTA slot. */
void test_manifest_bad_size() {
    OtaRelease out;
    TEST_ASSERT_EQUAL_INT(as_int(OtaManifestError::BadSize),
                          as_int(parse(manifest(R"("size": 0)"), out)));
    TEST_ASSERT_EQUAL_INT(as_int(OtaManifestError::BadSize),
                          as_int(parse(manifest(R"("size": 6291457)"), out)));
    TEST_ASSERT_EQUAL_INT(as_int(OtaManifestError::BadSize),
                          as_int(parse(manifest(R"("size": -5)"), out)));
}

/** The SHA-256 is 64 lower-case hexadecimal digits. */
void test_manifest_bad_sha256() {
    OtaRelease out;
    TEST_ASSERT_EQUAL_INT(as_int(OtaManifestError::BadSha256),
                          as_int(parse(manifest(R"("sha256": "abc")"), out)));
    const std::string upper = std::string(R"("sha256": ")") +
                              "0123456789ABCDEF0123456789abcdef0123456789abcdef0123456789abcdef\"";
    TEST_ASSERT_EQUAL_INT(as_int(OtaManifestError::BadSha256), as_int(parse(manifest(upper), out)));
}

/** A newer release is installed; the same or an older one is not. */
void test_verdict_newer() {
    const OtaMemory none;
    TEST_ASSERT_EQUAL_INT(as_int(OtaVerdict::Install),
                          as_int(mad::ota_verdict(release("0.2.0"), "0.1.0", none)));
    TEST_ASSERT_EQUAL_INT(as_int(OtaVerdict::UpToDate),
                          as_int(mad::ota_verdict(release("0.1.0"), "0.1.0", none)));
    TEST_ASSERT_EQUAL_INT(as_int(OtaVerdict::UpToDate),
                          as_int(mad::ota_verdict(release("0.1.0"), "0.2.0", none)));
}

/** A development build is never replaced by a release. */
void test_verdict_development_build() {
    TEST_ASSERT_EQUAL_INT(as_int(OtaVerdict::DevelopmentBuild),
                          as_int(mad::ota_verdict(release("9.9.9"), "0.0.0-dev", OtaMemory())));
}

/** A release that rolled back once is tried again; after the second failure it is left alone. */
void test_verdict_failed_release() {
    OtaMemory memory;
    memory.failed = "0.2.0";
    memory.failures = 1;
    TEST_ASSERT_EQUAL_INT(as_int(OtaVerdict::Install),
                          as_int(mad::ota_verdict(release("0.2.0"), "0.1.0", memory)));
    memory.failures = mad::kOtaMaxFailures;
    TEST_ASSERT_EQUAL_INT(as_int(OtaVerdict::GaveUp),
                          as_int(mad::ota_verdict(release("0.2.0"), "0.1.0", memory)));
    // A newer release than the failed one is installed.
    TEST_ASSERT_EQUAL_INT(as_int(OtaVerdict::Install),
                          as_int(mad::ota_verdict(release("0.2.1"), "0.1.0", memory)));
}

/** Booting the version being tried keeps it pending until it reaches the server. */
void test_after_boot_new_version_running() {
    OtaMemory stored;
    stored.trying = "0.2.0";
    bool rolled_back = true;
    const OtaMemory memory = mad::ota_after_boot(stored, "0.2.0", rolled_back);
    TEST_ASSERT_FALSE(rolled_back);
    TEST_ASSERT_EQUAL_STRING("0.2.0", memory.trying.c_str());
    TEST_ASSERT_EQUAL_INT(0, memory.failures);
}

/** Booting the old version while one was being tried means the bootloader rolled back. */
void test_after_boot_rolled_back() {
    OtaMemory stored;
    stored.trying = "0.2.0";
    bool rolled_back = false;
    OtaMemory memory = mad::ota_after_boot(stored, "0.1.0", rolled_back);
    TEST_ASSERT_TRUE(rolled_back);
    TEST_ASSERT_TRUE(memory.trying.empty());
    TEST_ASSERT_EQUAL_STRING("0.2.0", memory.failed.c_str());
    TEST_ASSERT_EQUAL_INT(1, memory.failures);

    // The same release failing again counts up; a different one starts from one.
    memory.trying = "0.2.0";
    memory = mad::ota_after_boot(memory, "0.1.0", rolled_back);
    TEST_ASSERT_EQUAL_INT(2, memory.failures);
    memory.trying = "0.2.1";
    memory = mad::ota_after_boot(memory, "0.1.0", rolled_back);
    TEST_ASSERT_EQUAL_STRING("0.2.1", memory.failed.c_str());
    TEST_ASSERT_EQUAL_INT(1, memory.failures);
}

/** A normal boot with nothing being tried changes nothing. */
void test_after_boot_nothing_tried() {
    OtaMemory stored;
    stored.failed = "0.2.0";
    stored.failures = 1;
    bool rolled_back = true;
    const OtaMemory memory = mad::ota_after_boot(stored, "0.1.0", rolled_back);
    TEST_ASSERT_FALSE(rolled_back);
    TEST_ASSERT_EQUAL_STRING("0.2.0", memory.failed.c_str());
    TEST_ASSERT_EQUAL_INT(1, memory.failures);
}

/** Reaching the server confirms the version; an earlier failure of it is forgotten. */
void test_confirmed() {
    OtaMemory stored;
    stored.trying = "0.2.0";
    stored.failed = "0.2.0";
    stored.failures = 1;
    const OtaMemory memory = mad::ota_confirmed(stored);
    TEST_ASSERT_TRUE(memory.trying.empty());
    TEST_ASSERT_TRUE(memory.failed.empty());
    TEST_ASSERT_EQUAL_INT(0, memory.failures);
}

/** The first look comes shortly after boot and installs at once; then once a day. */
void test_schedule_daily() {
    OtaSchedule schedule(1000);
    TEST_ASSERT_FALSE(schedule.due(1000));
    TEST_ASSERT_TRUE(schedule.due(1000 + OtaSchedule::kFirstCheckMs));
    TEST_ASSERT_TRUE(schedule.first());
    schedule.checked(50000, true);
    TEST_ASSERT_FALSE(schedule.first());
    TEST_ASSERT_FALSE(schedule.due(50000 + OtaSchedule::kCheckEveryMs - 1));
    TEST_ASSERT_TRUE(schedule.due(50000 + OtaSchedule::kCheckEveryMs));
}

/** After a rollback, the first look (the second try of that release) waits a day, not 30 s. */
void test_schedule_after_rollback() {
    OtaSchedule schedule(1000, true);
    TEST_ASSERT_FALSE(schedule.due(1000 + OtaSchedule::kFirstCheckMs));
    TEST_ASSERT_FALSE(schedule.due(1000 + OtaSchedule::kCheckEveryMs - 1));
    TEST_ASSERT_TRUE(schedule.due(1000 + OtaSchedule::kCheckEveryMs));
    TEST_ASSERT_TRUE(schedule.first());
}

/** A look that could not reach GitHub is retried an hour later. */
void test_schedule_retry() {
    OtaSchedule schedule(0);
    schedule.checked(40000, false);
    TEST_ASSERT_FALSE(schedule.due(40000 + OtaSchedule::kRetryMs - 1));
    TEST_ASSERT_TRUE(schedule.due(40000 + OtaSchedule::kRetryMs));
}

/** The schedule keeps working when the millisecond counter wraps (every 49 days). */
void test_schedule_wraps() {
    OtaSchedule schedule(0);
    const uint32_t near_end = 0xFFFFFFFFu - 1000;
    schedule.checked(near_end, true);
    TEST_ASSERT_FALSE(schedule.due(near_end + 5000));  // Wrapped: 4 s later.
    TEST_ASSERT_TRUE(schedule.due(near_end + OtaSchedule::kCheckEveryMs));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_parse_version);
    RUN_TEST(test_parse_version_rejects);
    RUN_TEST(test_is_newer);
    RUN_TEST(test_manifest_ok);
    RUN_TEST(test_manifest_extra_fields);
    RUN_TEST(test_manifest_not_json);
    RUN_TEST(test_manifest_bad_version);
    RUN_TEST(test_manifest_bad_api);
    RUN_TEST(test_manifest_bad_url);
    RUN_TEST(test_manifest_bad_size);
    RUN_TEST(test_manifest_bad_sha256);
    RUN_TEST(test_verdict_newer);
    RUN_TEST(test_verdict_development_build);
    RUN_TEST(test_verdict_failed_release);
    RUN_TEST(test_after_boot_new_version_running);
    RUN_TEST(test_after_boot_rolled_back);
    RUN_TEST(test_after_boot_nothing_tried);
    RUN_TEST(test_confirmed);
    RUN_TEST(test_schedule_daily);
    RUN_TEST(test_schedule_after_rollback);
    RUN_TEST(test_schedule_retry);
    RUN_TEST(test_schedule_wraps);
    return UNITY_END();
}
