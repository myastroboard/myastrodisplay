// MyAstroDisplay - the local time, for the dimming window.
//
// Set from the Date header of the server's answers, in the timezone of the summary's location
// (tz_posix): no NTP server, so no third party learns the screen's address.
#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace mad {

// Sets the clock from an HTTP Date header; ignored when it does not parse.
void clock_set_from_http_date(const std::string& date);

// The POSIX TZ rule of the summary's location; empty keeps the current one (UTC at boot).
void clock_set_timezone(const std::string& tz_posix);

// Unix seconds, or nothing until the clock has been set.
std::optional<int64_t> clock_now_unix();

// Minutes since local midnight, or nothing until the clock has been set.
std::optional<int> clock_local_minutes();

// Today's local date as days since 1970-01-01, or nothing until the clock has been set.
std::optional<int64_t> clock_local_day();

// The same in another location's timezone (POSIX TZ rule); empty means the current one.
std::optional<int> clock_local_minutes_in(const std::string& tz_posix);

}  // namespace mad
