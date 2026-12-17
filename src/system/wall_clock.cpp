// MyAstroDisplay - the local time.
#include "wall_clock.h"

#include <sys/time.h>

#include <cstdlib>
#include <ctime>

#include "log.h"
#include "timestamps.h"

namespace mad {
namespace {

constexpr const char* kTag = "clock";
constexpr int64_t kMaxDriftS = 2;  // Smaller corrections would only make the time jitter.

bool g_clock_set = false;
std::string g_timezone;

}  // namespace

void clock_set_from_http_date(const std::string& date) {
    const std::optional<int64_t> server_time = parse_http_date(date);
    if (!server_time) {
        return;
    }
    const int64_t drift = *server_time - static_cast<int64_t>(std::time(nullptr));
    if (g_clock_set && drift <= kMaxDriftS && drift >= -kMaxDriftS) {
        return;
    }
    timeval now = {};
    now.tv_sec = static_cast<time_t>(*server_time);
    settimeofday(&now, nullptr);
    if (!g_clock_set) {
        MAD_LOGI(kTag, "clock set from the server");
    }
    g_clock_set = true;
}

void clock_set_timezone(const std::string& tz_posix) {
    if (tz_posix.empty() || tz_posix == g_timezone) {
        return;
    }
    g_timezone = tz_posix;
    setenv("TZ", tz_posix.c_str(), 1);
    tzset();
    MAD_LOGI(kTag, "timezone %s", tz_posix.c_str());
}

std::optional<int64_t> clock_now_unix() {
    if (!g_clock_set) {
        return std::nullopt;
    }
    return static_cast<int64_t>(std::time(nullptr));
}

std::optional<int> clock_local_minutes() {
    if (!g_clock_set) {
        return std::nullopt;
    }
    const time_t now = std::time(nullptr);
    tm local = {};
    localtime_r(&now, &local);
    return local.tm_hour * 60 + local.tm_min;
}

std::optional<int64_t> clock_local_day() {
    if (!g_clock_set) {
        return std::nullopt;
    }
    const time_t now = std::time(nullptr);
    tm local = {};
    localtime_r(&now, &local);
    char text[11] = {};
    std::strftime(text, sizeof text, "%Y-%m-%d", &local);
    return parse_iso_date(text);
}

std::optional<int> clock_local_minutes_in(const std::string& tz_posix) {
    if (tz_posix.empty() || tz_posix == g_timezone) {
        return clock_local_minutes();
    }
    // The TZ variable is switched for one conversion, then put back (the UI task is the only one
    // reading the local time).
    setenv("TZ", tz_posix.c_str(), 1);
    tzset();
    const std::optional<int> minutes = clock_local_minutes();
    if (g_timezone.empty()) {
        unsetenv("TZ");
    } else {
        setenv("TZ", g_timezone.c_str(), 1);
    }
    tzset();
    return minutes;
}

}  // namespace mad
