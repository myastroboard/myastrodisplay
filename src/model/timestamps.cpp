// MyAstroDisplay - the server's date formats.
#include "timestamps.h"

#include <cstdio>
#include <cstring>

namespace mad {
namespace {

// Days from 1970-01-01 to a civil date (proleptic Gregorian), after H. Hinnant's days_from_civil.
int64_t days_from_civil(int64_t y, unsigned m, unsigned d) {
    y -= m <= 2 ? 1 : 0;
    const int64_t era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<int64_t>(doe) - 719468;
}

std::optional<int64_t> to_unix(int year, int month, int day, int hour, int minute, int second) {
    if (year < 2000 || month < 1 || month > 12 || day < 1 || day > 31 || hour < 0 || hour > 23 ||
        minute < 0 || minute > 59 || second < 0 || second > 60) {
        return std::nullopt;
    }
    return days_from_civil(year, static_cast<unsigned>(month), static_cast<unsigned>(day)) * 86400 +
           hour * 3600 + minute * 60 + second;
}

}  // namespace

std::optional<int64_t> parse_http_date(const std::string& value) {
    static const char* const kMonths[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                          "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    char weekday[4] = {};
    char month[4] = {};
    char zone[4] = {};
    int day = 0;
    int year = 0;
    int hour = 0;
    int minute = 0;
    int second = 0;
    if (std::sscanf(value.c_str(), "%3s, %d %3s %d %d:%d:%d %3s", weekday, &day, month, &year,
                    &hour, &minute, &second, zone) != 8 ||
        std::strcmp(zone, "GMT") != 0) {
        return std::nullopt;
    }
    int month_number = 0;
    for (int i = 0; i < 12; ++i) {
        if (std::strcmp(month, kMonths[i]) == 0) {
            month_number = i + 1;
        }
    }
    return to_unix(year, month_number, day, hour, minute, second);
}

std::optional<int64_t> parse_iso_date(const std::string& value) {
    int year = 0;
    int month = 0;
    int day = 0;
    int consumed = 0;
    if (value.size() != 10 ||
        std::sscanf(value.c_str(), "%4d-%2d-%2d%n", &year, &month, &day, &consumed) != 3 ||
        consumed != 10 || value[4] != '-' || value[7] != '-') {
        return std::nullopt;
    }
    const std::optional<int64_t> midnight = to_unix(year, month, day, 0, 0, 0);
    if (!midnight) {
        return std::nullopt;
    }
    return *midnight / 86400;
}

std::optional<int64_t> parse_iso_datetime(const std::string& value) {
    int year = 0;
    int month = 0;
    int day = 0;
    int hour = 0;
    int minute = 0;
    int second = 0;
    int consumed = 0;
    if (std::sscanf(value.c_str(), "%4d-%2d-%2dT%2d:%2d:%2d%n", &year, &month, &day, &hour, &minute,
                    &second, &consumed) != 6) {
        return std::nullopt;
    }
    std::string rest = value.substr(static_cast<std::size_t>(consumed));
    if (!rest.empty() && rest[0] == '.') {  // Fractional seconds: ignored.
        const std::size_t end = rest.find_first_not_of("0123456789", 1);
        rest = end == std::string::npos ? std::string() : rest.substr(end);
    }
    int offset_s = 0;
    if (rest == "Z") {
        offset_s = 0;
    } else {
        int offset_h = 0;
        int offset_m = 0;
        char sign = 0;
        if (rest.size() != 6 ||
            std::sscanf(rest.c_str(), "%c%2d:%2d", &sign, &offset_h, &offset_m) != 3 ||
            (sign != '+' && sign != '-') || offset_h > 14 || offset_m > 59) {
            return std::nullopt;
        }
        offset_s = (offset_h * 3600 + offset_m * 60) * (sign == '-' ? -1 : 1);
    }
    const std::optional<int64_t> local = to_unix(year, month, day, hour, minute, second);
    if (!local) {
        return std::nullopt;
    }
    return *local - offset_s;
}

}  // namespace mad
