// MyAstroDisplay - setup line protocol.
#include "setup_line.h"

#include <cctype>

namespace mad {

bool LineReader::feed(uint8_t byte, std::string& line) {
    if (byte == '\n') {
        const bool complete = !overflow_;
        if (complete) {
            if (!buffer_.empty() && buffer_.back() == '\r') {
                buffer_.pop_back();
            }
            line.swap(buffer_);
        }
        buffer_.clear();
        overflow_ = false;
        return complete;
    }
    if (overflow_) {
        return false;
    }
    if (buffer_.size() >= kMaxSetupLine) {
        overflow_ = true;
        buffer_.clear();
        return false;
    }
    buffer_.push_back(static_cast<char>(byte));
    return false;
}

bool parse_setup_line(const std::string& line, SetupCommand& out) {
    const std::size_t at = line.rfind(kSetupPrefix);
    if (at == std::string::npos) {
        return false;
    }
    const std::string rest = line.substr(at + std::string(kSetupPrefix).size());
    const std::size_t space = rest.find(' ');
    const std::string verb = rest.substr(0, space);
    std::string argument = space == std::string::npos ? "" : rest.substr(space + 1);

    SetupCommand command;
    if (verb == "SERVER") {
        command.verb = SetupVerb::Server;
    } else if (verb == "STATUS") {
        command.verb = SetupVerb::Status;
    } else if (verb == "LANG") {
        command.verb = SetupVerb::Lang;
    } else {
        command.verb = SetupVerb::Unknown;
    }
    command.argument = argument;
    out = command;
    return true;
}

bool valid_language_tag(const std::string& tag) {
    if (tag.empty() || tag.size() > 16) {
        return false;
    }
    std::size_t start = 0;
    bool first = true;
    while (start <= tag.size()) {
        std::size_t end = tag.find('-', start);
        if (end == std::string::npos) {
            end = tag.size();
        }
        const std::size_t length = end - start;
        if (first ? (length < 2 || length > 3) : (length < 1 || length > 8)) {
            return false;
        }
        for (std::size_t i = start; i < end; ++i) {
            const unsigned char c = static_cast<unsigned char>(tag[i]);
            if (first ? !std::isalpha(c) : !std::isalnum(c)) {
                return false;
            }
        }
        first = false;
        start = end + 1;
        if (end == tag.size()) {
            break;
        }
    }
    return tag.back() != '-';
}

}  // namespace mad
