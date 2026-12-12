// MyAstroDisplay - the Sun and the Moon over 24 h, for the "Sun and Moon" screen.
//
// The server sends their altitude every step_min minutes from a local noon to the next one (the
// summary's sky_track block): the screen cannot compute them, it gets no coordinates. Between two
// samples the altitude is interpolated in a straight line; a missing sample leaves a gap, never a
// made-up value. Hardware-free, so it runs in host tests.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace mad {

struct SkyTrack {
    int64_t start_at = 0;  // Unix seconds of the first sample.
    int step_min = 0;
    std::vector<std::optional<int>> sun;   // Whole degrees, -90 to 90.
    std::vector<std::optional<int>> moon;  // Same; may be empty.

    // The last sample, in seconds after start_at.
    int64_t span_s() const;
};

// The most samples read from one list (24 h every 30 min is 49).
constexpr std::size_t kMaxTrackSamples = 97;

// The altitude at a moment, from the samples around it; unknown outside the track or next to a
// missing sample.
std::optional<float> track_altitude(const SkyTrack& track,
                                    const std::vector<std::optional<int>>& samples, int64_t at);

}  // namespace mad
