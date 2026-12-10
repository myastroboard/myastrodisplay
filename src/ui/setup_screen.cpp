// MyAstroDisplay - the setup screen: a title, one step, and where to go.
#include "setup_screen.h"

#include "config.h"
#include "fonts.h"
#include "portal_page.h"

namespace mad {
namespace {

constexpr const char* kInstallerUrl = "myastroboard.org/myastrodisplay";
constexpr int32_t kMargin = 12;

lv_obj_t* g_screen = nullptr;
lv_obj_t* g_title = nullptr;
lv_obj_t* g_step = nullptr;
lv_obj_t* g_problem = nullptr;
lv_obj_t* g_detail = nullptr;
lv_obj_t* g_version = nullptr;  // Always there: what a bug report asks first.

// The portal: its own screen.
constexpr int32_t kQrSize = 112;
lv_obj_t* g_portal = nullptr;
lv_obj_t* g_portal_title = nullptr;
lv_obj_t* g_qr = nullptr;
lv_obj_t* g_portal_ssid = nullptr;
lv_obj_t* g_portal_password = nullptr;
lv_obj_t* g_portal_status = nullptr;
std::string g_qr_payload;

void show(lv_obj_t* screen) {
    if (lv_screen_active() != screen) {
        lv_screen_load(screen);
    }
}

void show() {
    show(g_screen);
}

lv_obj_t* make_plain_screen() {
    lv_obj_t* screen = lv_obj_create(nullptr);
    lv_obj_set_scrollable(screen, false);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x10141C), 0);
    return screen;
}

lv_obj_t* make_label(lv_obj_t* parent, const lv_font_t* font, lv_color_t color) {
    lv_obj_t* label = lv_label_create(parent);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, color, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_width(label, lv_display_get_horizontal_resolution(nullptr) - 2 * kMargin);
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_WRAP);
    return label;
}

void create_portal_screen() {
    g_portal = make_plain_screen();
    g_portal_title = make_label(g_portal, &mad_font_14, lv_color_hex(0x9FB3C8));
    lv_obj_align(g_portal_title, LV_ALIGN_TOP_MID, 0, 6);

    // Dark modules on a white square with its quiet zone: what phone cameras read best.
    g_qr = lv_qrcode_create(g_portal);
    lv_qrcode_set_size(g_qr, kQrSize);
    lv_qrcode_set_dark_color(g_qr, lv_color_black());
    lv_qrcode_set_light_color(g_qr, lv_color_white());
    lv_qrcode_set_quiet_zone(g_qr, true);
    lv_obj_align(g_qr, LV_ALIGN_TOP_MID, 0, 26);

    g_portal_ssid = make_label(g_portal, &mad_font_14, lv_color_hex(0xC8D2DC));
    lv_obj_align(g_portal_ssid, LV_ALIGN_TOP_MID, 0, 26 + kQrSize + 6);
    g_portal_password = make_label(g_portal, &mad_font_20, lv_color_white());
    lv_label_set_long_mode(g_portal_password, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_height(g_portal_password, lv_font_get_line_height(&mad_font_20));
    lv_obj_align(g_portal_password, LV_ALIGN_TOP_MID, 0, 26 + kQrSize + 24);
    // One line, under the password: longer texts end in "...".
    g_portal_status = make_label(g_portal, &mad_font_14, lv_color_hex(0x9FB3C8));
    lv_label_set_long_mode(g_portal_status, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_height(g_portal_status, lv_font_get_line_height(&mad_font_14));
    lv_obj_align(g_portal_status, LV_ALIGN_TOP_MID, 0, 26 + kQrSize + 54);
}

}  // namespace

lv_obj_t* setup_screen_create() {
    g_screen = make_plain_screen();
    create_portal_screen();

    g_title = make_label(g_screen, &mad_font_20, lv_color_hex(0x9FB3C8));
    lv_obj_align(g_title, LV_ALIGN_TOP_MID, 0, 16);

    g_step = make_label(g_screen, &mad_font_32, lv_color_white());
    lv_obj_align(g_step, LV_ALIGN_CENTER, 0, -24);

    g_problem = make_label(g_screen, &mad_font_14, lv_color_hex(0xF0A030));
    lv_obj_align(g_problem, LV_ALIGN_CENTER, 0, 14);

    g_detail = make_label(g_screen, &mad_font_14, lv_color_hex(0xC8D2DC));
    lv_obj_align(g_detail, LV_ALIGN_BOTTOM_MID, 0, -20);

    g_version = make_label(g_screen, &mad_font_14, lv_color_hex(0x5C6B7A));
    lv_label_set_text(g_version, "v" MAD_FIRMWARE_VERSION);
    lv_obj_align(g_version, LV_ALIGN_BOTTOM_MID, 0, -2);
    return g_screen;
}

void setup_screen_show(SetupStage stage) {
    lv_label_set_text(g_title, "MyAstroDisplay");
    lv_label_set_text(g_problem, "");
    switch (stage) {
        case SetupStage::NeedWifi:
            lv_label_set_text(g_step, "Setup");
            lv_label_set_text_fmt(g_detail, "Plug me into a computer and open\n%s", kInstallerUrl);
            break;
        case SetupStage::ConnectingWifi:
            lv_label_set_text(g_step, "Wi-Fi...");
            lv_label_set_text(g_detail, "Connecting to the network");
            break;
        case SetupStage::NeedServer:
            lv_label_set_text(g_step, "Wi-Fi OK");
            lv_label_set_text_fmt(g_detail, "Enter your MyAstroBoard address on\n%s",
                                  kInstallerUrl);
            break;
        case SetupStage::ServerSet:
            lv_label_set_text(g_step, "Server OK");
            lv_label_set_text(g_detail, "Pairing comes next");
            break;
    }
    show();
}

void setup_screen_show_portal(const char* title, const std::string& ssid,
                              const std::string& password, const char* status) {
    lv_label_set_text(g_portal_title, title);
    const std::string payload = wifi_qr_payload(ssid, password);
    if (payload != g_qr_payload) {
        g_qr_payload = payload;
        lv_qrcode_update(g_qr, payload.data(), static_cast<uint32_t>(payload.size()));
    }
    lv_label_set_text(g_portal_ssid, ssid.c_str());
    lv_label_set_text(g_portal_password, password.c_str());
    lv_label_set_text(g_portal_status,
                      status != nullptr ? status : "Scan, or join with this password");
    lv_obj_set_style_text_color(g_portal_status,
                                lv_color_hex(status != nullptr ? 0xF0A030 : 0x9FB3C8), 0);
    show(g_portal);
}

void setup_screen_show_pairing(const char* title, const std::string& code, const char* hint,
                               const char* problem) {
    lv_label_set_text(g_title, title);
    lv_label_set_text(g_step, code.empty() ? "..." : code.c_str());
    lv_label_set_text(g_problem, problem != nullptr ? problem : "");
    lv_label_set_text(g_detail, hint);
    show();
}

void setup_screen_show_update(const char* title, const std::string& version, const char* detail) {
    lv_label_set_text(g_title, title);
    lv_label_set_text(g_step, version.c_str());
    lv_label_set_text(g_problem, "");
    lv_label_set_text(g_detail, detail);
    show();
}

}  // namespace mad
