// MyAstroDisplay - the Sun and the Moon over 24 h.
#include "sky_track.h"

namespace mad {

int64_t SkyTrack::span_s() const {
    if (sun.empty() || step_min <= 0) {
        return 0;
    }
    return static_cast<int64_t>(sun.size() - 1) * step_min * 60;
}

std::optional<float> track_altitude(const SkyTrack& track,
                                    const std::vector<std::optional<int>>& samples, int64_t at) {
    if (track.step_min <= 0 || samples.empty() || at < track.start_at) {
        return std::nullopt;
    }
    const int64_t step_s = static_cast<int64_t>(track.step_min) * 60;
    const int64_t offset = at - track.start_at;
    const std::size_t i = static_cast<std::size_t>(offset / step_s);
    if (i >= samples.size()) {
        return std::nullopt;
    }
    const int64_t into = offset - static_cast<int64_t>(i) * step_s;
    if (into == 0) {
        return samples[i] ? std::optional<float>(static_cast<float>(*samples[i])) : std::nullopt;
    }
    if (i + 1 >= samples.size() || !samples[i] || !samples[i + 1]) {
        return std::nullopt;
    }
    const float from = static_cast<float>(*samples[i]);
    const float to = static_cast<float>(*samples[i + 1]);
    return from + (to - from) * static_cast<float>(into) / static_cast<float>(step_s);
}

}  // namespace mad
