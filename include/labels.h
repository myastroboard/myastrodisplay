// MyAstroDisplay - translated texts from the server (ADR 0004).
//
// The firmware ships no translations: every text comes from the server's "labels" (summary or
// /info), the last ones received are kept in NVS, and built-in English is the last fallback.
// Hardware-free, so it runs in host tests.
#pragma once

#include <cstddef>
#include <map>
#include <optional>
#include <string>

namespace mad {

using Labels = std::map<std::string, std::string>;

// The label for key, or fallback when it is missing or empty.
const char* label_or(const Labels& labels, const char* key, const char* fallback);

// A JSON object of strings; other values are skipped. False when json is not an object.
bool labels_from_json(const char* json, std::size_t length, Labels& out);
std::string labels_to_json(const Labels& labels);

// "6,0" with decimal_separator "," and one decimal; "-" when unknown. The separator comes from
// the labels ("decimal_separator"), "." without it.
std::string format_decimal(std::optional<float> value, int decimals, const Labels& labels);

}  // namespace mad
