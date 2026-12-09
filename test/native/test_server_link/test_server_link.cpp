// Tests for src/model/server_link.cpp: pairing and summary polling against the server contract.
#include <unity.h>

#include <optional>
#include <string>

#include "server_link.h"

using mad::HttpResponse;
using mad::LinkEvent;
using mad::LinkProblem;
using mad::LinkRequest;
using mad::LinkStage;
using mad::ServerLink;

namespace {

constexpr const char* kPairStart =
    R"({"code": "123456", "pairing_secret": "s3cret", "expires_in": 600, "poll_interval_s": 5})";

HttpResponse answer(int status, const std::string& body = "",
                    std::optional<int> retry_after_s = std::nullopt) {
    HttpResponse response;
    response.status = status;
    response.body = body;
    response.retry_after_s = retry_after_s;
    return response;
}

int as_int(LinkRequest value) {
    return static_cast<int>(value);
}
int as_int(LinkEvent value) {
    return static_cast<int>(value);
}
int as_int(LinkStage value) {
    return static_cast<int>(value);
}
int as_int(LinkProblem value) {
    return static_cast<int>(value);
}

// A link showing code 123456, received at time 0.
ServerLink showing_code() {
    ServerLink link;
    link.begin("", 0);
    link.next_request(0);
    link.on_response(LinkRequest::PairStart, answer(201, kPairStart), 0);
    return link;
}

// A link paired with token "tok", its first summary due at time 0.
ServerLink paired() {
    ServerLink link;
    link.begin("tok", 0);
    return link;
}

}  // namespace

void setUp() {}
void tearDown() {}

/** Without a token the screen asks for a code at once, posting its firmware and hardware. */
void test_starts_pairing_without_token() {
    ServerLink link;
    link.begin("", 1000);
    TEST_ASSERT_EQUAL_INT(as_int(LinkStage::Pairing), as_int(link.stage()));
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::PairStart), as_int(link.next_request(1000)));
    const mad::HttpRequest request = link.build(LinkRequest::PairStart);
    TEST_ASSERT_EQUAL_STRING("/api/myastrodisplay/v1/pair/start", request.path.c_str());
    TEST_ASSERT_TRUE(request.bearer.empty());
    TEST_ASSERT_TRUE(request.body.find("\"firmware\"") != std::string::npos);
    TEST_ASSERT_TRUE(request.body.find("\"hardware\"") != std::string::npos);
}

/** The code is shown, then polled every poll_interval_s with the pairing secret, never the code. */
void test_code_then_poll_with_secret() {
    ServerLink link = showing_code();
    TEST_ASSERT_EQUAL_INT(as_int(LinkStage::ShowingCode), as_int(link.stage()));
    TEST_ASSERT_EQUAL_STRING("123456", link.code().c_str());
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::None), as_int(link.next_request(4999)));
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::PairPoll), as_int(link.next_request(5000)));
    const mad::HttpRequest request = link.build(LinkRequest::PairPoll);
    TEST_ASSERT_EQUAL_STRING("/api/myastrodisplay/v1/pair/poll", request.path.c_str());
    TEST_ASSERT_EQUAL_STRING("s3cret", request.bearer.c_str());
    TEST_ASSERT_TRUE(request.path.find("123456") == std::string::npos);

    TEST_ASSERT_EQUAL_INT(as_int(LinkEvent::None),
                          as_int(link.on_response(LinkRequest::PairPoll,
                                                  answer(202, R"({"status": "pending"})"), 5000)));
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::None), as_int(link.next_request(9999)));
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::PairPoll), as_int(link.next_request(10000)));
}

/** A 200 hands over the token once; the summary is due at once, with that token. */
void test_paired() {
    ServerLink link = showing_code();
    const LinkEvent event = link.on_response(
        LinkRequest::PairPoll, answer(200, R"({"status": "paired", "token": "mad_abc"})"), 5000);
    TEST_ASSERT_EQUAL_INT(as_int(LinkEvent::Paired), as_int(event));
    TEST_ASSERT_EQUAL_STRING("mad_abc", link.token().c_str());
    TEST_ASSERT_EQUAL_INT(as_int(LinkStage::Paired), as_int(link.stage()));
    TEST_ASSERT_TRUE(link.code().empty());
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::Summary), as_int(link.next_request(5000)));
    TEST_ASSERT_EQUAL_STRING("mad_abc", link.build(LinkRequest::Summary).bearer.c_str());
}

/** 410 on poll, or a 200 without a token, starts a new pairing at once. */
void test_expired_pairing_restarts() {
    ServerLink link = showing_code();
    TEST_ASSERT_EQUAL_INT(as_int(LinkEvent::Changed),
                          as_int(link.on_response(LinkRequest::PairPoll, answer(410), 5000)));
    TEST_ASSERT_EQUAL_INT(as_int(LinkStage::Pairing), as_int(link.stage()));
    TEST_ASSERT_EQUAL_INT(as_int(LinkProblem::Expired), as_int(link.problem()));
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::PairStart), as_int(link.next_request(5000)));

    link = showing_code();
    link.on_response(LinkRequest::PairPoll, answer(200, R"({"status": "paired"})"), 5000);
    TEST_ASSERT_EQUAL_INT(as_int(LinkStage::Pairing), as_int(link.stage()));
}

/** When the code's time is up without an answer, a new code is asked for. */
void test_code_times_out() {
    ServerLink link = showing_code();
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::PairStart), as_int(link.next_request(600000)));
    TEST_ASSERT_EQUAL_INT(as_int(LinkProblem::Expired), as_int(link.problem()));
    TEST_ASSERT_TRUE(link.code().empty());
}

/** pair/start: 404 is "connector off" and waits a minute; 503 waits Retry-After. */
void test_pair_start_failures() {
    ServerLink link;
    link.begin("", 0);
    TEST_ASSERT_EQUAL_INT(as_int(LinkEvent::Changed),
                          as_int(link.on_response(LinkRequest::PairStart, answer(404), 0)));
    TEST_ASSERT_EQUAL_INT(as_int(LinkProblem::Disabled), as_int(link.problem()));
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::None), as_int(link.next_request(59999)));
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::PairStart), as_int(link.next_request(60000)));

    link.on_response(LinkRequest::PairStart, answer(503, R"({"error": "busy"})", 7), 60000);
    TEST_ASSERT_EQUAL_INT(as_int(LinkProblem::Busy), as_int(link.problem()));
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::None), as_int(link.next_request(66999)));
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::PairStart), as_int(link.next_request(67000)));

    link.on_response(LinkRequest::PairStart, answer(0), 67000);
    TEST_ASSERT_EQUAL_INT(as_int(LinkProblem::Unreachable), as_int(link.problem()));
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::PairStart), as_int(link.next_request(97000)));
}

/** A server that cannot be reached during the poll keeps the code and retries later. */
void test_poll_unreachable_keeps_code() {
    ServerLink link = showing_code();
    TEST_ASSERT_EQUAL_INT(as_int(LinkEvent::Changed),
                          as_int(link.on_response(LinkRequest::PairPoll, answer(0), 5000)));
    TEST_ASSERT_EQUAL_INT(as_int(LinkStage::ShowingCode), as_int(link.stage()));
    TEST_ASSERT_EQUAL_STRING("123456", link.code().c_str());
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::None), as_int(link.next_request(34999)));
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::PairPoll), as_int(link.next_request(35000)));
    // Back to normal: the problem clears.
    TEST_ASSERT_EQUAL_INT(as_int(LinkEvent::Changed),
                          as_int(link.on_response(LinkRequest::PairPoll, answer(202), 35000)));
    TEST_ASSERT_EQUAL_INT(as_int(LinkProblem::None), as_int(link.problem()));
}

/** A summary is polled with its ETag, then every next_poll_s, never faster than 30 s. */
void test_summary_polling() {
    ServerLink link = paired();
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::Summary), as_int(link.next_request(0)));
    TEST_ASSERT_TRUE(link.build(LinkRequest::Summary).if_none_match.empty());

    HttpResponse ok = answer(200, "{}");
    ok.etag = "\"v1\"";
    TEST_ASSERT_EQUAL_INT(as_int(LinkEvent::NewSummary),
                          as_int(link.on_response(LinkRequest::Summary, ok, 0)));
    link.summary_accepted(120, 0);
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::None), as_int(link.next_request(119999)));
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::Summary), as_int(link.next_request(120000)));
    TEST_ASSERT_EQUAL_STRING("\"v1\"", link.build(LinkRequest::Summary).if_none_match.c_str());

    TEST_ASSERT_EQUAL_INT(as_int(LinkEvent::None),
                          as_int(link.on_response(LinkRequest::Summary, answer(304), 120000)));
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::Summary), as_int(link.next_request(240000)));

    link.summary_accepted(5, 240000);
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::None), as_int(link.next_request(269999)));
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::Summary), as_int(link.next_request(270000)));
}

/** A revoked token (401) is dropped and pairing starts again at once. */
void test_revoked() {
    ServerLink link = paired();
    TEST_ASSERT_EQUAL_INT(as_int(LinkEvent::Revoked),
                          as_int(link.on_response(LinkRequest::Summary, answer(401), 0)));
    TEST_ASSERT_TRUE(link.token().empty());
    TEST_ASSERT_EQUAL_INT(as_int(LinkStage::Pairing), as_int(link.stage()));
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::PairStart), as_int(link.next_request(0)));
}

/** Summary failures keep the token; 503 waits Retry-After, an outage retries within a minute. */
void test_summary_failures() {
    ServerLink link = paired();
    link.on_response(LinkRequest::Summary, answer(503, "", 60), 0);
    TEST_ASSERT_EQUAL_INT(as_int(LinkProblem::Busy), as_int(link.problem()));
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::None), as_int(link.next_request(59999)));
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::Summary), as_int(link.next_request(60000)));

    link.on_response(LinkRequest::Summary, answer(0), 60000);
    TEST_ASSERT_EQUAL_INT(as_int(LinkProblem::Unreachable), as_int(link.problem()));
    TEST_ASSERT_EQUAL_STRING("tok", link.token().c_str());
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::Summary), as_int(link.next_request(120000)));

    TEST_ASSERT_EQUAL_INT(as_int(LinkEvent::Changed),
                          as_int(link.on_response(LinkRequest::Summary, answer(304), 120000)));
    TEST_ASSERT_EQUAL_INT(as_int(LinkProblem::None), as_int(link.problem()));
}

/** Timing survives the millisecond counter wrapping around. */
void test_clock_wrap() {
    ServerLink link;
    const uint32_t near_wrap = 0xFFFFF000U;
    link.begin("", near_wrap);
    link.on_response(LinkRequest::PairStart, answer(201, kPairStart), near_wrap);
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::None), as_int(link.next_request(near_wrap + 4999)));
    TEST_ASSERT_EQUAL_INT(as_int(LinkRequest::PairPoll),
                          as_int(link.next_request(near_wrap + 5000)));
}

/** pair/start answers without a code or secret are refused; out-of-range values are clamped. */
void test_parse_pair_start() {
    mad::PairStart start;
    TEST_ASSERT_TRUE(mad::parse_pair_start(kPairStart, start));
    TEST_ASSERT_EQUAL_STRING("s3cret", start.secret.c_str());
    TEST_ASSERT_FALSE(mad::parse_pair_start(R"({"code": "123456"})", start));
    TEST_ASSERT_FALSE(mad::parse_pair_start("nope", start));
    TEST_ASSERT_TRUE(mad::parse_pair_start(
        R"({"code": "1", "pairing_secret": "s", "expires_in": 5, "poll_interval_s": 0})", start));
    TEST_ASSERT_EQUAL_INT(30, start.expires_in_s);
    TEST_ASSERT_EQUAL_INT(2, start.poll_interval_s);
}

/** The code reads as two groups of three digits. */
void test_format_pairing_code() {
    TEST_ASSERT_EQUAL_STRING("123 456", mad::format_pairing_code("123456").c_str());
    TEST_ASSERT_EQUAL_STRING("12345", mad::format_pairing_code("12345").c_str());
}

/** HTTP dates give Unix time; anything else is refused. */
void test_parse_http_date() {
    TEST_ASSERT_EQUAL_INT64(1796848200,
                            mad::parse_http_date("Wed, 09 Dec 2026 20:30:00 GMT").value());
    TEST_ASSERT_EQUAL_INT64(951782400,
                            mad::parse_http_date("Tue, 29 Feb 2000 00:00:00 GMT").value());
    TEST_ASSERT_FALSE(mad::parse_http_date("").has_value());
    TEST_ASSERT_FALSE(mad::parse_http_date("Wed, 09 Foo 2026 20:30:00 GMT").has_value());
    TEST_ASSERT_FALSE(mad::parse_http_date("Wed, 09 Dec 2026 20:30:00 CET").has_value());
    TEST_ASSERT_FALSE(mad::parse_http_date("Wed, 09 Dec 2026 25:30:00 GMT").has_value());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_starts_pairing_without_token);
    RUN_TEST(test_code_then_poll_with_secret);
    RUN_TEST(test_paired);
    RUN_TEST(test_expired_pairing_restarts);
    RUN_TEST(test_code_times_out);
    RUN_TEST(test_pair_start_failures);
    RUN_TEST(test_poll_unreachable_keeps_code);
    RUN_TEST(test_summary_polling);
    RUN_TEST(test_revoked);
    RUN_TEST(test_summary_failures);
    RUN_TEST(test_clock_wrap);
    RUN_TEST(test_parse_pair_start);
    RUN_TEST(test_format_pairing_code);
    RUN_TEST(test_parse_http_date);
    return UNITY_END();
}
