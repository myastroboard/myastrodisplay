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

/** Scores take the server's verdict thresholds; no score, no verdict. */
void test_verdict_of_score() {
    TEST_ASSERT_EQUAL_INT(static_cast<int>(Verdict::Go),
                          static_cast<int>(mad::verdict_of_score(60)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(Verdict::Bof),
                          static_cast<int>(mad::verdict_of_score(59)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(Verdict::Bof),
                          static_cast<int>(mad::verdict_of_score(40)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(Verdict::NoGo),
                          static_cast<int>(mad::verdict_of_score(39)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(Verdict::NoGo),
                          static_cast<int>(mad::verdict_of_score(0)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(Verdict::Unknown),
                          static_cast<int>(mad::verdict_of_score(std::nullopt)));
}

/** Times follow time_format: 12 h on request, as sent otherwise, "-" when unknown. */
void test_format_time() {
    TEST_ASSERT_EQUAL_STRING("21:30", mad::format_time("21:30", "24h").c_str());
    TEST_ASSERT_EQUAL_STRING("21:30", mad::format_time("21:30", "auto").c_str());
    TEST_ASSERT_EQUAL_STRING("9:30 PM", mad::format_time("21:30", "12h").c_str());
    TEST_ASSERT_EQUAL_STRING("12:05 AM", mad::format_time("00:05", "12h").c_str());
    TEST_ASSERT_EQUAL_STRING("12:00 PM", mad::format_time("12:00", "12h").c_str());
    TEST_ASSERT_EQUAL_STRING("-", mad::format_time("", "12h").c_str());
    TEST_ASSERT_EQUAL_STRING("soon", mad::format_time("soon", "12h").c_str());
}

/** Placeholders are replaced everywhere, and a value holding the placeholder does not loop. */
void test_fill() {
    TEST_ASSERT_EQUAL_STRING("dans 7 min", mad::fill_placeholder("dans {n} min", "n", "7").c_str());
    TEST_ASSERT_EQUAL_STRING("1/4 1", mad::fill_placeholder("{d}/4 {d}", "d", "1").c_str());
    TEST_ASSERT_EQUAL_STRING("{n}", mad::fill_placeholder("{n}", "n", "{n}").c_str());
    TEST_ASSERT_EQUAL_STRING("no placeholder",
                             mad::fill_placeholder("no placeholder", "n", "7").c_str());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_format_number);
    RUN_TEST(test_format_percent);
    RUN_TEST(test_verdict_label_keys);
    RUN_TEST(test_verdict_fallbacks);
    RUN_TEST(test_verdict_of_score);
    RUN_TEST(test_format_time);
    RUN_TEST(test_fill);
    return UNITY_END();
}
