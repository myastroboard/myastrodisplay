// MyAstroDisplay - how values are written on screen.
//
// One rule above all (contract): an unknown value is "-", never 0.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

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

// How far a date ("YYYY-MM-DD") is from today (days since 1970-01-01): "today", "tomorrow",
// "in {n} d", from the labels; "-" without the clock, for an unreadable date or one past.
std::string format_in_days(std::optional<int64_t> today, const std::string& date,
                           const Summary& summary);

// A whole number of degrees: "61°"; "-" when unknown.
std::string format_degrees(std::optional<int> value);

// Dew is likely on the optics when the air is within this many degrees of its dew point.
constexpr float kDewRiskSpreadC = 2.0f;

// Whether that hour risks dew; false when either temperature is unknown.
bool dew_risk(const WeatherHour& hour);

// The first of the coming nights dark enough to be worth it (its darkness score reaches the GO
// threshold, 60: two hours of moonless astronomical night or more); nothing when none is.
std::optional<std::size_t> next_dark_night(const std::vector<DarkNight>& nights);

// A server day text split before its day of month: "ven. 18" -> {"ven.", "18"}; a text without
// a space stays whole in first.
std::pair<std::string, std::string> split_day(const std::string& day);

}  // namespace mad
