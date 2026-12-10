// MyAstroDisplay - the server's date formats, as Unix seconds. Hardware-free.
#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace mad {

// An HTTP Date header (IMF-fixdate, "Wed, 09 Dec 2026 20:30:00 GMT").
std::optional<int64_t> parse_http_date(const std::string& value);

// An ISO 8601 date-time with its UTC offset ("2026-12-09T22:42:00+01:00", or "Z"), as the summary
// sends event times. Without an offset the instant is unknown: nothing.
std::optional<int64_t> parse_iso_datetime(const std::string& value);

}  // namespace mad
