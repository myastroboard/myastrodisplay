// Tests for src/model/setup_line.cpp: the setup line protocol over serial.
#include <unity.h>

#include <string>
#include <vector>

#include "setup_line.h"

using mad::LineReader;
using mad::SetupCommand;
using mad::SetupVerb;

namespace {

std::vector<std::string> lines_of(const std::string& stream) {
    LineReader reader;
    std::vector<std::string> lines;
    std::string line;
    for (char c : stream) {
        if (reader.feed(static_cast<uint8_t>(c), line)) {
            lines.push_back(line);
        }
    }
    return lines;
}

int as_int(SetupVerb verb) {
    return static_cast<int>(verb);
}

}  // namespace

void setUp() {}
void tearDown() {}

/** Lines end with LF or CRLF; the end of line is not part of the line. */
void test_line_endings() {
    const auto lines = lines_of("one\ntwo\r\n\nthree");
    TEST_ASSERT_EQUAL_UINT(3, lines.size());
    TEST_ASSERT_EQUAL_STRING("one", lines[0].c_str());
    TEST_ASSERT_EQUAL_STRING("two", lines[1].c_str());
    TEST_ASSERT_EQUAL_STRING("", lines[2].c_str());
}

/** An overlong line is dropped whole; the next line is read normally. */
void test_overlong_line_dropped() {
    const std::string stream = std::string(mad::kMaxSetupLine + 10, 'x') + "\nMAD1 STATUS\n";
    const auto lines = lines_of(stream);
    TEST_ASSERT_EQUAL_UINT(1, lines.size());
    TEST_ASSERT_EQUAL_STRING("MAD1 STATUS", lines[0].c_str());
}

/** SERVER carries the address; STATUS has no argument; other verbs are unknown. */
void test_commands() {
    SetupCommand command;
    TEST_ASSERT_TRUE(mad::parse_setup_line("MAD1 SERVER http://192.168.1.2:5000", command));
    TEST_ASSERT_EQUAL_INT(as_int(SetupVerb::Server), as_int(command.verb));
    TEST_ASSERT_EQUAL_STRING("http://192.168.1.2:5000", command.argument.c_str());

    TEST_ASSERT_TRUE(mad::parse_setup_line("MAD1 STATUS", command));
    TEST_ASSERT_EQUAL_INT(as_int(SetupVerb::Status), as_int(command.verb));
    TEST_ASSERT_TRUE(command.argument.empty());

    TEST_ASSERT_TRUE(mad::parse_setup_line("MAD1 REBOOT now", command));
    TEST_ASSERT_EQUAL_INT(as_int(SetupVerb::Unknown), as_int(command.verb));
}

/** LANG carries a language tag. */
void test_lang_command() {
    SetupCommand command;
    TEST_ASSERT_TRUE(mad::parse_setup_line("MAD1 LANG fr-FR", command));
    TEST_ASSERT_EQUAL_INT(as_int(SetupVerb::Lang), as_int(command.verb));
    TEST_ASSERT_EQUAL_STRING("fr-FR", command.argument.c_str());
}

/** Language tags: a 2-3 letter language, then short alphanumeric subtags; nothing else. */
void test_valid_language_tag() {
    TEST_ASSERT_TRUE(mad::valid_language_tag("fr"));
    TEST_ASSERT_TRUE(mad::valid_language_tag("fr-FR"));
    TEST_ASSERT_TRUE(mad::valid_language_tag("pt-BR"));
    TEST_ASSERT_TRUE(mad::valid_language_tag("zh-Hant-TW"));
    TEST_ASSERT_TRUE(mad::valid_language_tag("es-419"));
    TEST_ASSERT_TRUE(mad::valid_language_tag("ast"));

    TEST_ASSERT_FALSE(mad::valid_language_tag(""));
    TEST_ASSERT_FALSE(mad::valid_language_tag("f"));
    TEST_ASSERT_FALSE(mad::valid_language_tag("fren"));
    TEST_ASSERT_FALSE(mad::valid_language_tag("f1"));
    TEST_ASSERT_FALSE(mad::valid_language_tag("fr-"));
    TEST_ASSERT_FALSE(mad::valid_language_tag("fr--FR"));
    TEST_ASSERT_FALSE(mad::valid_language_tag("fr FR"));
    TEST_ASSERT_FALSE(mad::valid_language_tag("fr-FR;q=1"));
    TEST_ASSERT_FALSE(mad::valid_language_tag("fr-abcdefghi"));
    TEST_ASSERT_FALSE(mad::valid_language_tag("en-US-x-something-long"));
}

/** Lines without a command (logs) are ignored; a command after stray bytes still counts. */
void test_other_lines() {
    SetupCommand command;
    TEST_ASSERT_FALSE(mad::parse_setup_line("[ 1234][I][main.cpp:57] handle(): PWR", command));
    TEST_ASSERT_FALSE(mad::parse_setup_line("MAD1", command));
    TEST_ASSERT_FALSE(mad::parse_setup_line("", command));
    TEST_ASSERT_TRUE(mad::parse_setup_line("IMPROV\x01\x03garbageMAD1 STATUS", command));
    TEST_ASSERT_EQUAL_INT(as_int(SetupVerb::Status), as_int(command.verb));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_line_endings);
    RUN_TEST(test_overlong_line_dropped);
    RUN_TEST(test_commands);
    RUN_TEST(test_lang_command);
    RUN_TEST(test_valid_language_tag);
    RUN_TEST(test_other_lines);
    return UNITY_END();
}
