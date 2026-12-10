// MyAstroDisplay - Improv Serial framing (Wi-Fi provisioning from ESP Web Tools).
//
// Protocol: https://www.improv-wifi.com/serial/ ; values from the reference SDK
// (github.com/improv-wifi/sdk-cpp, src/improv.h). A frame is
//   "IMPROV" | version 0x01 | type | length | data[length] | checksum (sum of all previous bytes)
// and an RPC's data is  command | length | payload. Hardware-free, so it runs in host tests.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace mad::improv {

enum class State : uint8_t {
    Stopped = 0x00,
    AwaitingAuthorization = 0x01,
    Authorized = 0x02,  // Ready to receive Wi-Fi settings.
    Provisioning = 0x03,
    Provisioned = 0x04,
};

enum class Error : uint8_t {
    None = 0x00,
    InvalidRpc = 0x01,
    UnknownRpc = 0x02,
    UnableToConnect = 0x03,
    NotAuthorized = 0x04,
    Unknown = 0xFF,
};

enum class Command : uint8_t {
    Unknown = 0x00,
    WifiSettings = 0x01,
    GetCurrentState = 0x02,
    GetDeviceInfo = 0x03,
    GetWifiNetworks = 0x04,
};

struct Request {
    Command command = Command::Unknown;
    uint8_t raw_command = 0;  // As received, to answer an unknown command.
    std::string ssid;         // WifiSettings only.
    std::string password;     // WifiSettings only. Never log it.
};

class FrameReader {
  public:
    enum class Result { Pending, Request, InvalidFrame };

    // Feeds one byte from the serial port. Bytes that are not part of an Improv frame are
    // dropped (the same port carries logs and the setup line protocol).
    Result feed(uint8_t byte, Request& out);

  private:
    std::vector<uint8_t> buffer_;
};

std::vector<uint8_t> state_frame(State state);
std::vector<uint8_t> error_frame(Error error);
// An RPC result: each string is sent as length | bytes.
std::vector<uint8_t> rpc_result_frame(uint8_t command, const std::vector<std::string>& strings);

}  // namespace mad::improv
