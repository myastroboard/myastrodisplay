// Tests for src/model/server_info.cpp: recognizing a compatible MyAstroBoard from /info.
#include <unity.h>

#include <cstring>

#include "server_info.h"

using mad::InfoCheck;
using mad::ServerInfo;

namespace {

InfoCheck check(const char* json, ServerInfo& out) {
    return mad::check_server_info(json, std::strlen(json), 1, out);
}

int as_int(InfoCheck value) {
    return static_cast<int>(value);
}

}  // namespace

void setUp() {}
void tearDown() {}

/** The contract's example answer is accepted, with its version and poll interval. */
void test_compatible_server() {
    ServerInfo info;
    const char* json =
        R"({"server": "myastroboard", "server_version": "1.10.0", "api": 1,
            "api_versions": [1], "enabled": true, "poll_interval_s": 300})";
    TEST_ASSERT_EQUAL_INT(as_int(InfoCheck::Ok), as_int(check(json, info)));
    TEST_ASSERT_EQUAL_STRING("1.10.0", info.server_version.c_str());
    TEST_ASSERT_EQUAL_INT(300, info.poll_interval_s.value());
}

/** The setup labels are read; values that are not strings are skipped. */
void test_labels() {
    ServerInfo info;
    const char* json =
        R"({"server": "myastroboard", "server_version": "1.10.0", "api": 1,
            "api_versions": [1], "enabled": true,
            "labels": {"pairing_title": "Appairage", "decimal_separator": ",", "bad": 3}})";
    TEST_ASSERT_EQUAL_INT(as_int(InfoCheck::Ok), as_int(check(json, info)));
    TEST_ASSERT_EQUAL_UINT(2, info.labels.size());
    TEST_ASSERT_EQUAL_STRING("Appairage", info.labels.at("pairing_title").c_str());
    TEST_ASSERT_EQUAL_STRING(",", info.labels.at("decimal_separator").c_str());
}

/** Without labels, the list is empty and built-in English applies. */
void test_no_labels() {
    ServerInfo info;
    const char* json =
        R"({"server": "myastroboard", "api_versions": [1], "enabled": true, "labels": null})";
    TEST_ASSERT_EQUAL_INT(as_int(InfoCheck::Ok), as_int(check(json, info)));
    TEST_ASSERT_TRUE(info.labels.empty());
}

/** A server listing several API versions is accepted when ours is among them. */
void test_several_api_versions() {
    ServerInfo info;
    TEST_ASSERT_EQUAL_INT(
        as_int(InfoCheck::Ok),
        as_int(check(R"({"server": "myastroboard", "api_versions": [2, 1]})", info)));
    TEST_ASSERT_FALSE(info.poll_interval_s.has_value());
}

/** Anything else is told apart: not MyAstroBoard, API too new or too old, connector off. */
void test_rejections() {
    ServerInfo info;
    TEST_ASSERT_EQUAL_INT(as_int(InfoCheck::NotMyAstroBoard), as_int(check("<html>", info)));
    TEST_ASSERT_EQUAL_INT(as_int(InfoCheck::NotMyAstroBoard),
                          as_int(check(R"({"server": "nginx"})", info)));
    TEST_ASSERT_EQUAL_INT(as_int(InfoCheck::NotMyAstroBoard),
                          as_int(check(R"({"api_versions": [1]})", info)));
    TEST_ASSERT_EQUAL_INT(
        as_int(InfoCheck::ApiUnsupported),
        as_int(check(R"({"server": "myastroboard", "api_versions": [2]})", info)));
    TEST_ASSERT_EQUAL_INT(as_int(InfoCheck::ApiUnsupported),
                          as_int(check(R"({"server": "myastroboard"})", info)));
    TEST_ASSERT_EQUAL_INT(
        as_int(InfoCheck::Disabled),
        as_int(
            check(R"({"server": "myastroboard", "api_versions": [1], "enabled": false})", info)));
}

/** Each result has a stable code for the installer page. */
void test_codes() {
    TEST_ASSERT_EQUAL_STRING("ok", mad::info_check_code(InfoCheck::Ok));
    TEST_ASSERT_EQUAL_STRING("not_myastroboard", mad::info_check_code(InfoCheck::NotMyAstroBoard));
    TEST_ASSERT_EQUAL_STRING("api_unsupported", mad::info_check_code(InfoCheck::ApiUnsupported));
    TEST_ASSERT_EQUAL_STRING("disabled", mad::info_check_code(InfoCheck::Disabled));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_compatible_server);
    RUN_TEST(test_labels);
    RUN_TEST(test_no_labels);
    RUN_TEST(test_several_api_versions);
    RUN_TEST(test_rejections);
    RUN_TEST(test_codes);
    return UNITY_END();
}
