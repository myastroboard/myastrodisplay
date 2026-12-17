// Tests for src/model/timestamps.cpp: the server's date formats as Unix seconds.
#include <unity.h>

#include "timestamps.h"

void setUp() {}
void tearDown() {}

/** HTTP dates give Unix time; anything else is refused. */
void test_parse_http_date() {
    TEST_ASSERT_EQUAL_INT64(1796848200,
                            mad::parse_http_date("Wed, 09 Dec 2026 20:30:00 GMT").value());
    TEST_ASSERT_EQUAL_INT64(951782400,
                            mad::parse_http_date("Tue, 29 Feb 2000 00:00:00 GMT").value());
    TEST_ASSERT_FALSE(mad::parse_http_date("").has_value());
    TEST_ASSERT_FALSE(mad::parse_http_date("Wed, 09 Foo 2026 20:30:00 GMT").has_value());
    TEST_ASSERT_FALSE(mad::parse_http_date("Wed, 09 Dec 2026 20:30:00 CET").has_value());
    TEST_ASSERT_FALSE(mad::parse_http_date("Wed, 09 Dec 2026 25:30:00 GMT").has_value());
}

/** ISO date-times honour their offset; "Z" is UTC; fractional seconds are ignored. */
void test_parse_iso_datetime() {
    // 2026-12-09 21:30 UTC, written three ways.
    TEST_ASSERT_EQUAL_INT64(1796851800,
                            mad::parse_iso_datetime("2026-12-09T22:30:00+01:00").value());
    TEST_ASSERT_EQUAL_INT64(1796851800, mad::parse_iso_datetime("2026-12-09T21:30:00Z").value());
    TEST_ASSERT_EQUAL_INT64(1796851800,
                            mad::parse_iso_datetime("2026-12-09T17:00:00.250-04:30").value());
}

/** Without an offset, or malformed, the instant is unknown. */
void test_parse_iso_datetime_refused() {
    TEST_ASSERT_FALSE(mad::parse_iso_datetime("2026-12-09T22:30:00").has_value());
    TEST_ASSERT_FALSE(mad::parse_iso_datetime("2026-12-09 22:30:00+01:00").has_value());
    TEST_ASSERT_FALSE(mad::parse_iso_datetime("2026-13-09T22:30:00+01:00").has_value());
    TEST_ASSERT_FALSE(mad::parse_iso_datetime("2026-12-09T22:30:00+0100").has_value());
    TEST_ASSERT_FALSE(mad::parse_iso_datetime("").has_value());
}

/** A calendar date is read as days since 1970-01-01; anything else is unknown. */
void test_parse_iso_date() {
    TEST_ASSERT_EQUAL_INT64(10957, mad::parse_iso_date("2000-01-01").value());
    const int64_t day = mad::parse_iso_date("2026-12-20").value();
    TEST_ASSERT_EQUAL_INT64(20807, day);  // 2026-12-09 21:30 UTC is 1796851800 s, day 20796.
    TEST_ASSERT_EQUAL_INT64(1, mad::days_until(day, mad::parse_iso_date("2026-12-21").value()));
    TEST_ASSERT_EQUAL_INT64(14, mad::days_until(day, mad::parse_iso_date("2027-01-03").value()));
    TEST_ASSERT_FALSE(mad::parse_iso_date("2026-12-2").has_value());
    TEST_ASSERT_FALSE(mad::parse_iso_date("2026-13-01").has_value());
    TEST_ASSERT_FALSE(mad::parse_iso_date("2026-12-20T00:00").has_value());
    TEST_ASSERT_FALSE(mad::parse_iso_date("").has_value());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_parse_http_date);
    RUN_TEST(test_parse_iso_datetime);
    RUN_TEST(test_parse_iso_date);
    RUN_TEST(test_parse_iso_datetime_refused);
    return UNITY_END();
}
