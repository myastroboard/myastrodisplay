// Tests for src/model/improv.cpp: Improv Serial frames, both ways.
#include <unity.h>

#include <cstdint>
#include <string>
#include <vector>

#include "improv.h"

using mad::improv::Command;
using mad::improv::FrameReader;
using mad::improv::Request;

namespace {

int as_int(FrameReader::Result result) {
    return static_cast<int>(result);
}

uint8_t sum(const std::vector<uint8_t>& bytes) {
    uint32_t total = 0;
    for (uint8_t b : bytes) {
        total += b;
    }
    return static_cast<uint8_t>(total);
}

// A host-to-device RPC frame, built independently of the code under test.
std::vector<uint8_t> rpc(uint8_t command, const std::vector<uint8_t>& payload) {
    std::vector<uint8_t> data = {command, static_cast<uint8_t>(payload.size())};
    data.insert(data.end(), payload.begin(), payload.end());
    std::vector<uint8_t> frame = {
        'I', 'M', 'P', 'R', 'O', 'V', 0x01, 0x03, static_cast<uint8_t>(data.size())};
    frame.insert(frame.end(), data.begin(), data.end());
    frame.push_back(sum(frame));
    return frame;
}

std::vector<uint8_t> wifi_payload(const std::string& ssid, const std::string& password) {
    std::vector<uint8_t> payload = {static_cast<uint8_t>(ssid.size())};
    payload.insert(payload.end(), ssid.begin(), ssid.end());
    payload.push_back(static_cast<uint8_t>(password.size()));
    payload.insert(payload.end(), password.begin(), password.end());
    return payload;
}

// Feeds all bytes; returns the last non-pending result.
FrameReader::Result feed_all(FrameReader& reader, const std::vector<uint8_t>& bytes, Request& out) {
    FrameReader::Result last = FrameReader::Result::Pending;
    for (uint8_t byte : bytes) {
        const FrameReader::Result result = reader.feed(byte, out);
        if (result != FrameReader::Result::Pending) {
            last = result;
        }
    }
    return last;
}

}  // namespace

void setUp() {}
void tearDown() {}

/** Wi-Fi settings are read with their SSID and password, accents and spaces included. */
void test_wifi_settings() {
    FrameReader reader;
    Request request;
    const std::string ssid = "Maison \xC3\xA9tage";
    const auto frame = rpc(0x01, wifi_payload(ssid, "p@ss w0rd"));
    TEST_ASSERT_EQUAL_INT(as_int(FrameReader::Result::Request),
                          as_int(feed_all(reader, frame, request)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(Command::WifiSettings),
                          static_cast<int>(request.command));
    TEST_ASSERT_EQUAL_STRING(ssid.c_str(), request.ssid.c_str());
    TEST_ASSERT_EQUAL_STRING("p@ss w0rd", request.password.c_str());
}

/** An open network has an empty password. */
void test_wifi_settings_open_network() {
    FrameReader reader;
    Request request;
    TEST_ASSERT_EQUAL_INT(as_int(FrameReader::Result::Request),
                          as_int(feed_all(reader, rpc(0x01, wifi_payload("Open", "")), request)));
    TEST_ASSERT_EQUAL_STRING("Open", request.ssid.c_str());
    TEST_ASSERT_TRUE(request.password.empty());
}

/** Commands without payload are recognized; unknown ones keep their raw value. */
void test_simple_commands() {
    const struct {
        uint8_t raw;
        Command expected;
    } cases[] = {{0x02, Command::GetCurrentState},
                 {0x03, Command::GetDeviceInfo},
                 {0x04, Command::GetWifiNetworks},
                 {0x42, Command::Unknown}};
    for (const auto& c : cases) {
        FrameReader reader;
        Request request;
        TEST_ASSERT_EQUAL_INT(as_int(FrameReader::Result::Request),
                              as_int(feed_all(reader, rpc(c.raw, {}), request)));
        TEST_ASSERT_EQUAL_INT(static_cast<int>(c.expected), static_cast<int>(request.command));
        TEST_ASSERT_EQUAL_UINT8(c.raw, request.raw_command);
    }
}

/** Log text and stray bytes around a frame do not prevent reading it. */
void test_frame_among_other_bytes() {
    FrameReader reader;
    Request request;
    std::string noise = "[ 1234][I] log line IMPRO\nIIMP";
    std::vector<uint8_t> bytes(noise.begin(), noise.end());
    const auto frame = rpc(0x02, {});
    bytes.insert(bytes.end(), frame.begin(), frame.end());
    TEST_ASSERT_EQUAL_INT(as_int(FrameReader::Result::Request),
                          as_int(feed_all(reader, bytes, request)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(Command::GetCurrentState),
                          static_cast<int>(request.command));
}

/** A wrong checksum is reported, and the reader recovers for the next frame. */
void test_bad_checksum() {
    FrameReader reader;
    Request request;
    auto frame = rpc(0x02, {});
    frame.back() ^= 0xFF;
    TEST_ASSERT_EQUAL_INT(as_int(FrameReader::Result::InvalidFrame),
                          as_int(feed_all(reader, frame, request)));
    TEST_ASSERT_EQUAL_INT(as_int(FrameReader::Result::Request),
                          as_int(feed_all(reader, rpc(0x03, {}), request)));
}

/** Wi-Fi settings whose inner lengths do not add up are invalid. */
void test_inconsistent_wifi_lengths() {
    FrameReader reader;
    Request request;
    std::vector<uint8_t> payload = wifi_payload("Home", "secret");
    payload[0] = 40;  // SSID length beyond the payload.
    TEST_ASSERT_EQUAL_INT(as_int(FrameReader::Result::InvalidFrame),
                          as_int(feed_all(reader, rpc(0x01, payload), request)));
}

/** Device-to-device frames are built with the header, version, type, length and checksum. */
void test_built_frames() {
    const auto state = mad::improv::state_frame(mad::improv::State::Authorized);
    const std::vector<uint8_t> expected_head = {'I', 'M',  'P',  'R',  'O',
                                                'V', 0x01, 0x01, 0x01, 0x02};
    TEST_ASSERT_EQUAL_UINT(11, state.size());
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected_head.data(), state.data(), expected_head.size());
    TEST_ASSERT_EQUAL_UINT8(sum(expected_head), state.back());

    const auto error = mad::improv::error_frame(mad::improv::Error::UnableToConnect);
    TEST_ASSERT_EQUAL_UINT8(0x02, error[7]);
    TEST_ASSERT_EQUAL_UINT8(0x03, error[9]);

    const auto result = mad::improv::rpc_result_frame(0x03, {"MyAstroDisplay", "0.1.0"});
    // type, data length, command, payload length, then length-prefixed strings.
    TEST_ASSERT_EQUAL_UINT8(0x04, result[7]);
    TEST_ASSERT_EQUAL_UINT8(2 + 1 + 14 + 1 + 5, result[8]);
    TEST_ASSERT_EQUAL_UINT8(0x03, result[9]);
    TEST_ASSERT_EQUAL_UINT8(1 + 14 + 1 + 5, result[10]);
    TEST_ASSERT_EQUAL_UINT8(14, result[11]);
    TEST_ASSERT_EQUAL_UINT8('M', result[12]);
    const std::vector<uint8_t> body(result.begin(), result.end() - 1);
    TEST_ASSERT_EQUAL_UINT8(sum(body), result.back());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_wifi_settings);
    RUN_TEST(test_wifi_settings_open_network);
    RUN_TEST(test_simple_commands);
    RUN_TEST(test_frame_among_other_bytes);
    RUN_TEST(test_bad_checksum);
    RUN_TEST(test_inconsistent_wifi_lengths);
    RUN_TEST(test_built_frames);
    return UNITY_END();
}
