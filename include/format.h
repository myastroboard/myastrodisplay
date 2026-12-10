// MyAstroDisplay - how values are written on screen.
//
// One rule above all (contract): an unknown value is "-", never 0.
#pragma once

#include <optional>
#include <string>

#include "summary.h"

namespace mad {

// Shown for any unknown value.
constexpr const char* kUnknownValue = "-";

// "78", or "-" when unknown.
std::string format_number(std::optional<int> value);

// "12%", or "-" when unknown.
std::string format_percent(std::optional<int> value);

// The labels key of a verdict ("verdict_go"...).
const char* verdict_label_key(Verdict verdict);

// The built-in English text of a verdict, used when the server sent no label.
const char* verdict_fallback(Verdict verdict);

// The verdict of a score, with the server's thresholds: go from 60, bof from 40.
Verdict verdict_of_score(std::optional<int> score);

// A server time ("HH:MM", 24 h) in the user's format: "9:30 PM" when time_format is "12h",
// unchanged otherwise ("24h", and "auto" until the server resolves it); "-" when empty.
std::string format_time(const std::string& hhmm, const std::string& time_format);

// text with every "{name}" replaced by value.
std::string fill_placeholder(std::string text, const char* name, const std::string& value);

}  // namespace mad
