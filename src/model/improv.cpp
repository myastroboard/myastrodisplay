// MyAstroDisplay - Improv Serial framing.
#include "improv.h"

namespace mad::improv {
namespace {

constexpr char kHeader[] = "IMPROV";
constexpr std::size_t kHeaderLength = 6;
constexpr uint8_t kVersion = 0x01;
constexpr uint8_t kTypeCurrentState = 0x01;
constexpr uint8_t kTypeErrorState = 0x02;
constexpr uint8_t kTypeRpc = 0x03;
constexpr uint8_t kTypeRpcResult = 0x04;
// Header, version, type, length: the data starts here.
constexpr std::size_t kDataOffset = kHeaderLength + 3;

uint8_t checksum(const std::vector<uint8_t>& bytes) {
    uint32_t sum = 0;
    for (uint8_t byte : bytes) {
        sum += byte;
    }
    return static_cast<uint8_t>(sum & 0xFF);
}

std::vector<uint8_t> frame(uint8_t type, const std::vector<uint8_t>& data) {
    std::vector<uint8_t> out(kHeader, kHeader + kHeaderLength);
    out.push_back(kVersion);
    out.push_back(type);
    out.push_back(static_cast<uint8_t>(data.size()));
    out.insert(out.end(), data.begin(), data.end());
    out.push_back(checksum(out));
    return out;
}

// RPC data: command | length | payload. False when the lengths do not add up.
bool parse_rpc(const uint8_t* data, std::size_t length, Request& out) {
    if (length < 2 || data[1] != length - 2) {
        return false;
    }
    Request request;
    request.raw_command = data[0];
    const uint8_t* payload = data + 2;
    const std::size_t payload_length = length - 2;

    switch (data[0]) {
        case static_cast<uint8_t>(Command::WifiSettings): {
            if (payload_length < 1) {
                return false;
            }
            const std::size_t ssid_length = payload[0];
            if (1 + ssid_length + 1 > payload_length) {
                return false;
            }
            const std::size_t password_length = payload[1 + ssid_length];
            if (1 + ssid_length + 1 + password_length != payload_length) {
                return false;
            }
            request.command = Command::WifiSettings;
            request.ssid.assign(payload + 1, payload + 1 + ssid_length);
            request.password.assign(payload + 2 + ssid_length,
                                    payload + 2 + ssid_length + password_length);
            break;
        }
        case static_cast<uint8_t>(Command::GetCurrentState):
            request.command = Command::GetCurrentState;
            break;
        case static_cast<uint8_t>(Command::GetDeviceInfo):
            request.command = Command::GetDeviceInfo;
            break;
        case static_cast<uint8_t>(Command::GetWifiNetworks):
            request.command = Command::GetWifiNetworks;
            break;
        default:
            request.command = Command::Unknown;
            break;
    }
    out = request;
    return true;
}

}  // namespace

FrameReader::Result FrameReader::feed(uint8_t byte, Request& out) {
    const std::size_t position = buffer_.size();
    bool accepted = true;
    if (position < kHeaderLength) {
        accepted = byte == static_cast<uint8_t>(kHeader[position]);
    } else if (position == kHeaderLength) {
        accepted = byte == kVersion;
    }
    if (!accepted) {
        buffer_.clear();
        // The mismatching byte may itself start a new frame.
        if (byte == static_cast<uint8_t>(kHeader[0])) {
            buffer_.push_back(byte);
        }
        return Result::Pending;
    }

    buffer_.push_back(byte);
    if (buffer_.size() <= kDataOffset) {
        return Result::Pending;
    }
    const std::size_t data_length = buffer_[kDataOffset - 1];
    if (buffer_.size() < kDataOffset + data_length + 1) {
        return Result::Pending;
    }

    // Complete frame: data, then the checksum byte.
    const uint8_t received = buffer_.back();
    buffer_.pop_back();
    const bool valid = checksum(buffer_) == received;
    const uint8_t type = buffer_[kDataOffset - 2];
    std::vector<uint8_t> frame_bytes;
    frame_bytes.swap(buffer_);

    if (!valid) {
        return Result::InvalidFrame;
    }
    if (type != kTypeRpc) {
        return Result::Pending;  // Device-to-host types: nothing for the device to do.
    }
    if (!parse_rpc(frame_bytes.data() + kDataOffset, data_length, out)) {
        return Result::InvalidFrame;
    }
    return Result::Request;
}

std::vector<uint8_t> state_frame(State state) {
    return frame(kTypeCurrentState, {static_cast<uint8_t>(state)});
}

std::vector<uint8_t> error_frame(Error error) {
    return frame(kTypeErrorState, {static_cast<uint8_t>(error)});
}

std::vector<uint8_t> rpc_result_frame(uint8_t command, const std::vector<std::string>& strings) {
    std::vector<uint8_t> payload;
    for (const std::string& text : strings) {
        const std::size_t length = text.size() > 255 ? 255 : text.size();
        payload.push_back(static_cast<uint8_t>(length));
        payload.insert(payload.end(), text.begin(), text.begin() + length);
    }
    std::vector<uint8_t> data;
    data.push_back(command);
    data.push_back(static_cast<uint8_t>(payload.size()));
    data.insert(data.end(), payload.begin(), payload.end());
    return frame(kTypeRpcResult, data);
}

}  // namespace mad::improv
