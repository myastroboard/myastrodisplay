// Host tests: the captive portal's page and input checks.
#include <unity.h>

#include <string>

#include "portal_page.h"

using mad::PortalForm;
using mad::PortalNotice;
using mad::WifiInputError;

namespace {

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

}  // namespace

void setUp() {}
void tearDown() {}

/** Markup characters become entities, so a network name cannot inject HTML. */
void test_html_escape() {
    TEST_ASSERT_EQUAL_STRING("&lt;b&gt; &amp; &quot;x&quot; &#39;y&#39;",
                             mad::html_escape("<b> & \"x\" 'y'").c_str());
    TEST_ASSERT_EQUAL_STRING("Caf\xc3\xa9", mad::html_escape("Caf\xc3\xa9").c_str());
}

/** The form lists the networks and keeps what was typed, all escaped. */
void test_form_page() {
    PortalForm form;
    form.networks = {{"Home<script>", true}, {"Guest", false}};
    form.ssid = "Guest";
    form.server_url = "http://192.168.1.20:5000";
    const std::string page = mad::portal_form_page(form);
    TEST_ASSERT_TRUE(contains(page, "<option value=\"Home&lt;script&gt;\">"));
    TEST_ASSERT_FALSE(contains(page, "Home<script>"));
    TEST_ASSERT_TRUE(contains(page, "value=\"Guest\""));
    TEST_ASSERT_TRUE(contains(page, "value=\"http://192.168.1.20:5000\""));
    TEST_ASSERT_FALSE(contains(page, "class=\"notice"));
    TEST_ASSERT_FALSE(contains(page, "style=\""));
}

/** A notice shows above the form, styled by its kind. */
void test_form_notice() {
    PortalForm form;
    form.notice = PortalNotice::Error;
    form.notice_text = "Could not connect to <Home>";
    const std::string page = mad::portal_form_page(form);
    TEST_ASSERT_TRUE(contains(page, "<p class=\"notice error\">Could not connect to &lt;Home&gt;"));
}

/** The waiting page sends the phone back to the form after a while. */
void test_wait_page() {
    const std::string page = mad::portal_wait_page();
    TEST_ASSERT_TRUE(contains(page, "http-equiv=\"refresh\""));
    TEST_ASSERT_TRUE(page.find("refresh") < page.find("<title>"));
}

/** WPA2 limits: SSID 1 to 32 bytes, password empty or 8 to 63 characters. */
void test_wifi_input() {
    const auto check = [](const char* ssid, const char* password) {
        return static_cast<int>(mad::check_wifi_input(ssid, password));
    };
    TEST_ASSERT_EQUAL_INT(static_cast<int>(WifiInputError::None), check("Home", "12345678"));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(WifiInputError::None), check("Open", ""));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(WifiInputError::SsidEmpty), check("", "12345678"));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(WifiInputError::SsidTooLong),
                          check("123456789012345678901234567890123", ""));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(WifiInputError::PasswordLength), check("Home", "1234"));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(WifiInputError::PasswordLength),
                          check("Home", std::string(64, 'a').c_str()));
}

/** The QR payload escapes the characters the WIFI: scheme reserves. */
void test_qr_payload() {
    TEST_ASSERT_EQUAL_STRING("WIFI:T:WPA;S:MyAstroDisplay-ab12;P:k7p3m9x2;;",
                             mad::wifi_qr_payload("MyAstroDisplay-ab12", "k7p3m9x2").c_str());
    TEST_ASSERT_EQUAL_STRING("WIFI:T:WPA;S:a\\;b;P:c\\:d\\\\;;",
                             mad::wifi_qr_payload("a;b", "c:d\\").c_str());
    TEST_ASSERT_EQUAL_STRING("WIFI:T:nopass;S:Open;;", mad::wifi_qr_payload("Open", "").c_str());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_html_escape);
    RUN_TEST(test_form_page);
    RUN_TEST(test_form_notice);
    RUN_TEST(test_wait_page);
    RUN_TEST(test_wifi_input);
    RUN_TEST(test_qr_payload);
    return UNITY_END();
}
