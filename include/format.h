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

}  // namespace mad
