// Tests for src/model/server_url.cpp: which server addresses are accepted, and how they are kept.
#include <unity.h>

#include <string>

#include "server_url.h"

using mad::ServerUrl;
using mad::UrlError;

namespace {

int as_int(UrlError error) {
    return static_cast<int>(error);
}

void expect_ok(const char* text, const char* base, bool https) {
    ServerUrl url;
    TEST_ASSERT_EQUAL_INT_MESSAGE(as_int(UrlError::None), as_int(mad::parse_server_url(text, url)),
                                  text);
    TEST_ASSERT_EQUAL_STRING_MESSAGE(base, url.base.c_str(), text);
    TEST_ASSERT_EQUAL_MESSAGE(https, url.https, text);
}

void expect_error(const char* text, UrlError error) {
    ServerUrl url;
    url.base = "unchanged";
    TEST_ASSERT_EQUAL_INT_MESSAGE(as_int(error), as_int(mad::parse_server_url(text, url)), text);
    TEST_ASSERT_EQUAL_STRING_MESSAGE("unchanged", url.base.c_str(), text);
}

}  // namespace

void setUp() {}
void tearDown() {}

/** HTTPS is accepted to any host; scheme and host are lowercased, the trailing slash dropped. */
void test_https_any_host() {
    expect_ok("https://astro.example.org", "https://astro.example.org", true);
    expect_ok("HTTPS://Astro.Example.org/", "https://astro.example.org", true);
    expect_ok("https://example.org:8443/myastroboard/", "https://example.org:8443/myastroboard",
              true);
    expect_ok("  https://example.org  ", "https://example.org", true);
}

/** Plain HTTP is accepted on RFC 1918 addresses and .local names only. */
void test_http_private_only() {
    expect_ok("http://192.168.1.20:5000", "http://192.168.1.20:5000", false);
    expect_ok("http://10.0.0.5", "http://10.0.0.5", false);
    expect_ok("http://172.16.0.1", "http://172.16.0.1", false);
    expect_ok("http://172.31.255.254", "http://172.31.255.254", false);
    expect_ok("http://myastroboard.local:5000/", "http://myastroboard.local:5000", false);

    expect_error("http://example.org", UrlError::HttpNotPrivate);
    expect_error("http://8.8.8.8", UrlError::HttpNotPrivate);
    expect_error("http://172.32.0.1", UrlError::HttpNotPrivate);
    expect_error("http://172.15.0.1", UrlError::HttpNotPrivate);
    expect_error("http://169.254.1.1", UrlError::HttpNotPrivate);
    expect_error("http://127.0.0.1", UrlError::HttpNotPrivate);
    expect_error("http://192.168.1.1.attacker.com", UrlError::HttpNotPrivate);
    expect_error("http://local", UrlError::HttpNotPrivate);
}

/** Malformed or unsafe addresses are rejected with a reason. */
void test_rejected_addresses() {
    expect_error("", UrlError::Empty);
    expect_error("   ", UrlError::Empty);
    expect_error(("https://" + std::string(200, 'a') + ".org").c_str(), UrlError::TooLong);
    expect_error("ftp://example.org", UrlError::BadScheme);
    expect_error("example.org", UrlError::BadScheme);
    expect_error("https://user:secret@example.org", UrlError::HasCredentials);
    expect_error("https://example.org/?token=1", UrlError::HasQuery);
    expect_error("https://example.org/#x", UrlError::HasQuery);
    expect_error("https://", UrlError::BadHost);
    expect_error("https://exa mple.org", UrlError::BadHost);
    expect_error("https://-bad.org", UrlError::BadHost);
    expect_error("https://bad-.org", UrlError::BadHost);
    expect_error("https://example..org", UrlError::BadHost);
    expect_error("https://[::1]", UrlError::BadHost);
    expect_error("https://example.org:", UrlError::BadPort);
    expect_error("https://example.org:0", UrlError::BadPort);
    expect_error("https://example.org:65536", UrlError::BadPort);
    expect_error("https://example.org:80a", UrlError::BadPort);
}

/** The RFC 1918 check needs an exact dotted quad. */
void test_is_rfc1918() {
    TEST_ASSERT_TRUE(mad::is_rfc1918("192.168.0.1"));
    TEST_ASSERT_TRUE(mad::is_rfc1918("10.255.255.255"));
    TEST_ASSERT_FALSE(mad::is_rfc1918("192.168.0"));
    TEST_ASSERT_FALSE(mad::is_rfc1918("192.168.0.256"));
    TEST_ASSERT_FALSE(mad::is_rfc1918("192.168.0.1.5"));
    TEST_ASSERT_FALSE(mad::is_rfc1918("0192.168.0.1"));
    TEST_ASSERT_FALSE(mad::is_rfc1918("myhost"));
}

/** Every error has a readable message. */
void test_error_messages() {
    for (int e = as_int(UrlError::None); e <= as_int(UrlError::HttpNotPrivate); ++e) {
        const char* message = mad::url_error_message(static_cast<UrlError>(e));
        TEST_ASSERT_NOT_NULL(message);
        TEST_ASSERT_NOT_EQUAL(0, std::string(message).size());
    }
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_https_any_host);
    RUN_TEST(test_http_private_only);
    RUN_TEST(test_rejected_addresses);
    RUN_TEST(test_is_rfc1918);
    RUN_TEST(test_error_messages);
    return UNITY_END();
}
