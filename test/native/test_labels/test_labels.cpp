// Tests for src/model/labels.cpp: translated texts from the server and decimal numbers.
#include <unity.h>

#include <cstring>
#include <optional>
#include <string>

#include "labels.h"

using mad::Labels;

namespace {

bool from_json(const char* json, Labels& out) {
    return mad::labels_from_json(json, std::strlen(json), out);
}

}  // namespace

void setUp() {}
void tearDown() {}

/** A label present and non-empty is used; a missing or empty one gives the fallback. */
void test_label_or() {
    const Labels labels = {{"paired", "Appaire"}, {"empty", ""}};
    TEST_ASSERT_EQUAL_STRING("Appaire", mad::label_or(labels, "paired", "Paired"));
    TEST_ASSERT_EQUAL_STRING("Fallback", mad::label_or(labels, "empty", "Fallback"));
    TEST_ASSERT_EQUAL_STRING("Fallback", mad::label_or(labels, "missing", "Fallback"));
}

/** Labels survive a round trip through the stored JSON, accents included. */
void test_json_round_trip() {
    const Labels labels = {{"pairing_title", "Appairage \xc3\xa9\x63ran"},
                           {"decimal_separator", ","}};
    const std::string json = mad::labels_to_json(labels);
    Labels read;
    TEST_ASSERT_TRUE(from_json(json.c_str(), read));
    TEST_ASSERT_TRUE(read == labels);
}

/** Values that are not strings are skipped; the others are kept. */
void test_non_string_values_skipped() {
    Labels read;
    TEST_ASSERT_TRUE(from_json(R"({"a": "x", "b": 2, "c": null, "d": {"e": "f"}})", read));
    TEST_ASSERT_EQUAL_UINT(1, read.size());
    TEST_ASSERT_EQUAL_STRING("x", read.at("a").c_str());
}

/** Anything but a JSON object is refused and leaves the labels as they were. */
void test_invalid_json_refused() {
    Labels read = {{"kept", "yes"}};
    TEST_ASSERT_FALSE(from_json("not json", read));
    TEST_ASSERT_FALSE(from_json("[\"a\"]", read));
    TEST_ASSERT_FALSE(from_json("\"text\"", read));
    TEST_ASSERT_EQUAL_UINT(1, read.size());
    TEST_ASSERT_EQUAL_STRING("yes", read.at("kept").c_str());
}

/** Decimals use the server's separator, "." without one, and "-" when unknown. */
void test_format_decimal() {
    const Labels french = {{"decimal_separator", ","}};
    const Labels none;
    TEST_ASSERT_EQUAL_STRING("6,0", mad::format_decimal(6.0f, 1, french).c_str());
    TEST_ASSERT_EQUAL_STRING("6.0", mad::format_decimal(6.0f, 1, none).c_str());
    TEST_ASSERT_EQUAL_STRING("-2,35", mad::format_decimal(-2.349f, 2, french).c_str());
    TEST_ASSERT_EQUAL_STRING("12", mad::format_decimal(12.4f, 0, french).c_str());
    TEST_ASSERT_EQUAL_STRING("-", mad::format_decimal(std::nullopt, 1, french).c_str());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_label_or);
    RUN_TEST(test_json_round_trip);
    RUN_TEST(test_non_string_values_skipped);
    RUN_TEST(test_invalid_json_refused);
    RUN_TEST(test_format_decimal);
    return UNITY_END();
}
