// MyAstroDisplay - setup line protocol, spoken over USB serial by the installer page after Improv
// has provisioned Wi-Fi (docs/setup-protocol.md, ADR 0003). Hardware-free, so it runs in host
// tests.
//
// Host to device, one command per line ("\n" or "\r\n" ended):
//   MAD1 SERVER <url>     set the MyAstroBoard address
//   MAD1 STATUS           ask for the setup state
//   MAD1 LANG <tag>       the installer page's language (BCP 47, e.g. "fr" or "pt-BR"), for the
//                         texts shown before pairing (ADR 0004)
// The device answers with lines starting with "MAD1 " as well; every other line on the port is log
// output and is to be ignored by the page.
#pragma once

#include <cstdint>
#include <string>

namespace mad {

constexpr const char* kSetupPrefix = "MAD1 ";
constexpr std::size_t kMaxSetupLine = 256;

enum class SetupVerb { Unknown, Server, Status, Lang };

struct SetupCommand {
    SetupVerb verb = SetupVerb::Unknown;
    std::string argument;
};

class LineReader {
  public:
    // Feeds one byte; true when a full line is ready in line (without its end of line).
    // A line longer than kMaxSetupLine is dropped whole.
    bool feed(uint8_t byte, std::string& line);

  private:
    std::string buffer_;
    bool overflow_ = false;
};

// Reads a command from a line. False when the line holds no "MAD1 " command (log output, Improv
// bytes...). The command may follow other bytes on the same line: the last "MAD1 " counts.
bool parse_setup_line(const std::string& line, SetupCommand& out);

// A short BCP 47 tag: a 2-3 letter language, then optional subtags of 1-8 letters or digits,
// separated by "-", 16 characters at most. Enough for an Accept-Language header, nothing to escape.
bool valid_language_tag(const std::string& tag);

}  // namespace mad
