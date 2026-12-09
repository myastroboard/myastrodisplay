// MyAstroDisplay - pairing and summary polling.
#include "server_link.h"

#include <ArduinoJson.h>

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "config.h"

namespace mad {
namespace {

constexpr const char* kPairStartPath = "/api/myastrodisplay/v1/pair/start";
constexpr const char* kPairPollPath = "/api/myastrodisplay/v1/pair/poll";
constexpr const char* kSummaryPath = "/api/myastrodisplay/v1/summary";

constexpr int kUnreachableRetryS = 30;   // No answer: the server may be restarting.
constexpr int kDefaultRetryAfterS = 60;  // 429 / 503 without Retry-After; 404 (connector off).
constexpr int kMinSummaryPollS = 30;     // The server allows one summary per 30 s per screen.
constexpr int kMaxSummaryPollS = 3600;
constexpr int kDefaultSummaryPollS = 300;  // The server's default refresh interval.

bool due(uint32_t now_ms, uint32_t at_ms) {
    return static_cast<int32_t>(now_ms - at_ms) >= 0;  // Survives the millis() wrap.
}

uint32_t after(uint32_t now_ms, int seconds) {
    return now_ms + static_cast<uint32_t>(seconds) * 1000U;
}

// Days from 1970-01-01 to a civil date (proleptic Gregorian), after H. Hinnant's days_from_civil.
int64_t days_from_civil(int64_t y, unsigned m, unsigned d) {
    y -= m <= 2 ? 1 : 0;
    const int64_t era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<int64_t>(doe) - 719468;
}

}  // namespace

bool parse_pair_start(const std::string& body, PairStart& out) {
    JsonDocument doc;
    if (deserializeJson(doc, body) != DeserializationError::Ok) {
        return false;
    }
    const char* code = doc["code"].as<const char*>();
    const char* secret = doc["pairing_secret"].as<const char*>();
    if (code == nullptr || secret == nullptr || *code == '\0' || *secret == '\0') {
        return false;
    }
    PairStart start;
    start.code = code;
    start.secret = secret;
    if (doc["expires_in"].is<int>()) {
        start.expires_in_s = std::clamp(doc["expires_in"].as<int>(), 30, 3600);
    }
    if (doc["poll_interval_s"].is<int>()) {
        start.poll_interval_s = std::clamp(doc["poll_interval_s"].as<int>(), 2, 60);
    }
    out = start;
    return true;
}

std::string parse_pair_token(const std::string& body) {
    JsonDocument doc;
    if (deserializeJson(doc, body) != DeserializationError::Ok) {
        return std::string();
    }
    const char* token = doc["token"].as<const char*>();
    return token != nullptr ? token : std::string();
}

std::string format_pairing_code(const std::string& code) {
    if (code.size() != 6) {
        return code;
    }
    return code.substr(0, 3) + " " + code.substr(3);
}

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
    unsigned month_number = 0;
    for (unsigned i = 0; i < 12; ++i) {
        if (std::strcmp(month, kMonths[i]) == 0) {
            month_number = i + 1;
        }
    }
    if (month_number == 0 || day < 1 || day > 31 || year < 2000 || hour > 23 || minute > 59 ||
        second > 60 || hour < 0 || minute < 0 || second < 0) {
        return std::nullopt;
    }
    const int64_t days = days_from_civil(year, month_number, static_cast<unsigned>(day));
    return days * 86400 + hour * 3600 + minute * 60 + second;
}

void ServerLink::begin(const std::string& token, uint32_t now_ms) {
    token_ = token;
    etag_.clear();
    summary_poll_s_ = kDefaultSummaryPollS;
    if (token_.empty()) {
        start_pairing(now_ms, LinkProblem::None);
    } else {
        stage_ = LinkStage::Paired;
        problem_ = LinkProblem::None;
        next_at_ms_ = now_ms;
    }
}

LinkRequest ServerLink::next_request(uint32_t now_ms) {
    if (stage_ == LinkStage::ShowingCode && due(now_ms, code_expires_ms_)) {
        start_pairing(now_ms, LinkProblem::Expired);
    }
    if (!due(now_ms, next_at_ms_)) {
        return LinkRequest::None;
    }
    switch (stage_) {
        case LinkStage::Pairing:
            return LinkRequest::PairStart;
        case LinkStage::ShowingCode:
            return LinkRequest::PairPoll;
        case LinkStage::Paired:
            return LinkRequest::Summary;
    }
    return LinkRequest::None;
}

HttpRequest ServerLink::build(LinkRequest request) const {
    HttpRequest http;
    switch (request) {
        case LinkRequest::PairStart: {
            JsonDocument doc;
            doc["firmware"] = MAD_FIRMWARE_VERSION;
            doc["hardware"] = MAD_HARDWARE;
            http.path = kPairStartPath;
            serializeJson(doc, http.body);
            break;
        }
        case LinkRequest::PairPoll:
            http.path = kPairPollPath;
            http.bearer = secret_;
            break;
        case LinkRequest::Summary:
            http.path = kSummaryPath;
            http.bearer = token_;
            http.if_none_match = etag_;
            break;
        case LinkRequest::None:
            break;
    }
    return http;
}

LinkEvent ServerLink::on_response(LinkRequest request, const HttpResponse& response,
                                  uint32_t now_ms) {
    const int status = response.status;
    switch (request) {
        case LinkRequest::PairStart: {
            PairStart start;
            if (status == 201 && parse_pair_start(response.body, start)) {
                stage_ = LinkStage::ShowingCode;
                problem_ = LinkProblem::None;
                code_ = start.code;
                secret_ = start.secret;
                pair_poll_s_ = start.poll_interval_s;
                code_expires_ms_ = after(now_ms, start.expires_in_s);
                wait(now_ms, pair_poll_s_);
                return LinkEvent::Changed;
            }
            return fail(response, now_ms, kUnreachableRetryS);
        }
        case LinkRequest::PairPoll: {
            if (status == 202) {
                wait(now_ms, pair_poll_s_);
                if (problem_ != LinkProblem::None) {
                    problem_ = LinkProblem::None;
                    return LinkEvent::Changed;
                }
                return LinkEvent::None;
            }
            if (status == 200) {
                std::string token = parse_pair_token(response.body);
                if (!token.empty()) {
                    token_ = std::move(token);
                    stage_ = LinkStage::Paired;
                    problem_ = LinkProblem::None;
                    code_.clear();
                    secret_.clear();
                    etag_.clear();
                    next_at_ms_ = now_ms;
                    return LinkEvent::Paired;
                }
            }
            if (status == 200 || status == 401 || status == 410) {
                // Consumed, expired or unknown: the only way on is a new pairing.
                start_pairing(now_ms, LinkProblem::Expired);
                return LinkEvent::Changed;
            }
            // The code may still be valid: keep asking, no faster than the code's own pace.
            return fail(response, now_ms, std::max(pair_poll_s_, kUnreachableRetryS));
        }
        case LinkRequest::Summary: {
            if (status == 401) {
                token_.clear();
                start_pairing(now_ms, LinkProblem::None);
                return LinkEvent::Revoked;
            }
            if (status == 200 || status == 304) {
                if (status == 200) {
                    etag_ = response.etag;
                }
                wait(now_ms, summary_poll_s_);
                const bool was_failing = problem_ != LinkProblem::None;
                problem_ = LinkProblem::None;
                if (status == 200) {
                    return LinkEvent::NewSummary;
                }
                return was_failing ? LinkEvent::Changed : LinkEvent::None;
            }
            return fail(response, now_ms, std::min(summary_poll_s_, kDefaultRetryAfterS));
        }
        case LinkRequest::None:
            break;
    }
    return LinkEvent::None;
}

void ServerLink::summary_accepted(std::optional<int> next_poll_s, uint32_t now_ms) {
    if (next_poll_s) {
        summary_poll_s_ = std::clamp(*next_poll_s, kMinSummaryPollS, kMaxSummaryPollS);
    }
    wait(now_ms, summary_poll_s_);
}

void ServerLink::start_pairing(uint32_t now_ms, LinkProblem problem) {
    stage_ = LinkStage::Pairing;
    problem_ = problem;
    code_.clear();
    secret_.clear();
    next_at_ms_ = now_ms;
}

void ServerLink::wait(uint32_t now_ms, int seconds) {
    next_at_ms_ = after(now_ms, seconds);
}

LinkEvent ServerLink::fail(const HttpResponse& response, uint32_t now_ms, int retry_s) {
    LinkProblem problem = LinkProblem::Unreachable;
    if (response.status == 404) {
        problem = LinkProblem::Disabled;
        retry_s = std::max(retry_s, kDefaultRetryAfterS);
    } else if (response.status == 429 || response.status == 503) {
        problem = LinkProblem::Busy;
        retry_s = response.retry_after_s.value_or(kDefaultRetryAfterS);
        retry_s = std::clamp(retry_s, 1, kMaxSummaryPollS);
    }
    wait(now_ms, retry_s);
    if (problem == problem_) {
        return LinkEvent::None;
    }
    problem_ = problem;
    return LinkEvent::Changed;
}

}  // namespace mad
