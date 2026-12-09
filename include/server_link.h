// MyAstroDisplay - the conversation with the server once its address is known: pairing, then the
// summary, with every wait the contract asks for (docs/MYASTRODISPLAY.md on the MyAstroBoard side).
//
//   no token -> POST pair/start -> code shown -> GET pair/poll every poll_interval_s
//            -> 200: token (saved by the caller) -> GET summary every next_poll_s
//   410 on pair/poll, or the code's time is up: a new pairing.  401 on summary: back to pairing.
//   429 / 503: wait Retry-After.  No answer: retry later, the last summary stays on screen.
//
// Decides what to send and when; the caller sends it (http.h) and hands the answer back. Takes the
// time as a millisecond counter, so it runs in host tests. Hardware-free.
#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "http.h"

namespace mad {

enum class LinkRequest { None, PairStart, PairPoll, Summary };

enum class LinkStage {
    Pairing,      // Asking for a code (or waiting to ask again).
    ShowingCode,  // A code is on screen, waiting for the user.
    Paired,       // Holding a token, fetching the summary.
};

// Why the last request failed; None once one succeeds.
enum class LinkProblem {
    None,
    Unreachable,  // No answer, or an unexpected status.
    Disabled,     // 404: the connector is off.
    Busy,         // 429 or 503: waiting Retry-After.
    Expired,      // The code expired: a new one is on its way.
};

enum class LinkEvent {
    None,
    Changed,     // Stage, code or problem changed: redraw.
    Paired,      // A token arrived: save it (token()).
    Revoked,     // 401: clear the saved token; pairing starts again.
    NewSummary,  // A 200 summary arrived: parse it, then call summary_accepted().
};

// The pair/start answer: {"code", "pairing_secret", "expires_in", "poll_interval_s"}.
struct PairStart {
    std::string code;
    std::string secret;
    int expires_in_s = 600;
    int poll_interval_s = 5;
};

bool parse_pair_start(const std::string& body, PairStart& out);
// The token of a pair/poll 200 answer ({"status": "paired", "token": ...}); empty when missing.
std::string parse_pair_token(const std::string& body);
// "123 456": the code as the screen shows it.
std::string format_pairing_code(const std::string& code);
// An HTTP Date header (IMF-fixdate, "Tue, 09 Dec 2026 20:30:00 GMT") as Unix seconds.
std::optional<int64_t> parse_http_date(const std::string& value);

class ServerLink {
  public:
    // Starts from a saved token (empty: pairing first); the first request is due at once.
    void begin(const std::string& token, uint32_t now_ms);

    // What to send now; None while waiting.
    LinkRequest next_request(uint32_t now_ms);
    // The HTTP request for it: path, bearer, If-None-Match, body.
    HttpRequest build(LinkRequest request) const;
    LinkEvent on_response(LinkRequest request, const HttpResponse& response, uint32_t now_ms);
    // After a NewSummary parsed: the next poll follows the server's next_poll_s.
    void summary_accepted(std::optional<int> next_poll_s, uint32_t now_ms);

    LinkStage stage() const {
        return stage_;
    }
    LinkProblem problem() const {
        return problem_;
    }
    const std::string& code() const {
        return code_;
    }
    const std::string& token() const {
        return token_;
    }

  private:
    void start_pairing(uint32_t now_ms, LinkProblem problem);
    void wait(uint32_t now_ms, int seconds);
    LinkEvent fail(const HttpResponse& response, uint32_t now_ms, int retry_s);

    LinkStage stage_ = LinkStage::Pairing;
    LinkProblem problem_ = LinkProblem::None;
    std::string token_;
    std::string code_;
    std::string secret_;
    std::string etag_;
    uint32_t next_at_ms_ = 0;
    uint32_t code_expires_ms_ = 0;
    int pair_poll_s_ = 5;
    int summary_poll_s_ = 300;
};

}  // namespace mad
