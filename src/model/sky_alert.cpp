// MyAstroDisplay - alerts drawn from the data.
#include "sky_alert.h"

namespace mad {
namespace {

// Dark enough for the sky to matter: nautical twilight, astronomical twilight or night.
bool dark(SkyPhase phase) {
    return phase == SkyPhase::Nautical || phase == SkyPhase::Astro || phase == SkyPhase::Night;
}

}  // namespace

const char* sky_alert_kind(SkyAlert alert) {
    switch (alert) {
        case SkyAlert::Clearing:
            return "sky_clearing";
        case SkyAlert::Clouds:
            return "sky_clouds";
        case SkyAlert::Dark:
            return "sky_dark";
        case SkyAlert::None:
            break;
    }
    return nullptr;
}

const char* sky_alert_label_key(SkyAlert alert) {
    switch (alert) {
        case SkyAlert::Clearing:
            return "alert_clear";
        case SkyAlert::Clouds:
            return "alert_clouds";
        case SkyAlert::Dark:
            return "alert_dark";
        case SkyAlert::None:
            break;
    }
    return "";
}

const char* sky_alert_fallback(SkyAlert alert) {
    switch (alert) {
        case SkyAlert::Clearing:
            return "Sky clearing";
        case SkyAlert::Clouds:
            return "Clouds coming";
        case SkyAlert::Dark:
            return "Astronomical night";
        case SkyAlert::None:
            break;
    }
    return "";
}

SkyAlert SkyWatch::raise(SkyAlert alert, std::optional<int64_t> now_unix) {
    if (alert == SkyAlert::None || !now_unix) {
        return SkyAlert::None;
    }
    if (last_alert_at_ && *now_unix - *last_alert_at_ < kCooldownS) {
        return SkyAlert::None;
    }
    last_alert_at_ = now_unix;
    return alert;
}

SkyAlert SkyWatch::on_summary(const Summary& summary, std::optional<int> local_minutes,
                              std::optional<int64_t> now_unix) {
    const Verdict before = last_verdict_;
    const Verdict after = summary.now.verdict;
    if (after != Verdict::Unknown) {
        last_verdict_ = after;  // An unknown verdict in between does not hide a change.
    }
    if (before == Verdict::Unknown || after == Verdict::Unknown || before == after ||
        !dark(sky_phase(summary.night, local_minutes))) {
        return SkyAlert::None;
    }
    if (after == Verdict::Go) {
        return raise(SkyAlert::Clearing, now_unix);
    }
    if (before == Verdict::Go && after == Verdict::NoGo) {
        return raise(SkyAlert::Clouds, now_unix);
    }
    return SkyAlert::None;
}

SkyAlert SkyWatch::on_clock(const Summary& summary, std::optional<int> local_minutes,
                            std::optional<int64_t> now_unix) {
    const SkyPhase before = last_phase_;
    const SkyPhase after = sky_phase(summary.night, local_minutes);
    last_phase_ = after;
    // Seen happening only: a screen switched on in the middle of the night stays quiet.
    if (before != SkyPhase::Astro || after != SkyPhase::Night ||
        summary.now.verdict != Verdict::Go) {
        return SkyAlert::None;
    }
    return raise(SkyAlert::Dark, now_unix);
}

}  // namespace mad
