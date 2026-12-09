// Tests for src/model/format.cpp: how values are written on screen.
#include <unity.h>

#include "format.h"

using mad::Verdict;

void setUp() {}
void tearDown() {}

/** An unknown number reads "-", a known one its digits, zero included. */
void test_format_number() {
    TEST_ASSERT_EQUAL_STRING("-", mad::format_number(std::nullopt).c_str());
    TEST_ASSERT_EQUAL_STRING("0", mad::format_number(0).c_str());
    TEST_ASSERT_EQUAL_STRING("78", mad::format_number(78).c_str());
    TEST_ASSERT_EQUAL_STRING("100", mad::format_number(100).c_str());
}

/** An unknown percentage reads "-" without a percent sign. */
void test_format_percent() {
    TEST_ASSERT_EQUAL_STRING("-", mad::format_percent(std::nullopt).c_str());
    TEST_ASSERT_EQUAL_STRING("0%", mad::format_percent(0).c_str());
    TEST_ASSERT_EQUAL_STRING("12%", mad::format_percent(12).c_str());
}

/** Each verdict names the server label that translates it. */
void test_verdict_label_keys() {
    TEST_ASSERT_EQUAL_STRING("verdict_go", mad::verdict_label_key(Verdict::Go));
    TEST_ASSERT_EQUAL_STRING("verdict_bof", mad::verdict_label_key(Verdict::Bof));
    TEST_ASSERT_EQUAL_STRING("verdict_nogo", mad::verdict_label_key(Verdict::NoGo));
    TEST_ASSERT_EQUAL_STRING("verdict_unknown", mad::verdict_label_key(Verdict::Unknown));
}

/** Without a server label, verdicts read in English. */
void test_verdict_fallbacks() {
    TEST_ASSERT_EQUAL_STRING("GO", mad::verdict_fallback(Verdict::Go));
    TEST_ASSERT_EQUAL_STRING("MAYBE", mad::verdict_fallback(Verdict::Bof));
    TEST_ASSERT_EQUAL_STRING("NO-GO", mad::verdict_fallback(Verdict::NoGo));
    TEST_ASSERT_EQUAL_STRING("?", mad::verdict_fallback(Verdict::Unknown));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_format_number);
    RUN_TEST(test_format_percent);
    RUN_TEST(test_verdict_label_keys);
    RUN_TEST(test_verdict_fallbacks);
    return UNITY_END();
}
