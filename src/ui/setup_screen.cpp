// MyAstroDisplay - the setup screen: a title, one step, and where to go.
#include "setup_screen.h"

#include "fonts.h"

namespace mad {
namespace {

constexpr const char* kInstallerUrl = "myastroboard.org/myastrodisplay";
constexpr int32_t kMargin = 12;

lv_obj_t* g_screen = nullptr;
lv_obj_t* g_title = nullptr;
lv_obj_t* g_step = nullptr;
lv_obj_t* g_problem = nullptr;
lv_obj_t* g_detail = nullptr;

void show() {
    if (lv_screen_active() != g_screen) {
        lv_screen_load(g_screen);
    }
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

}  // namespace

lv_obj_t* setup_screen_create() {
    g_screen = lv_obj_create(nullptr);
    lv_obj_set_scrollable(g_screen, false);
    lv_obj_set_style_bg_opa(g_screen, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(g_screen, lv_color_hex(0x10141C), 0);

    g_title = make_label(g_screen, &mad_font_20, lv_color_hex(0x9FB3C8));
    lv_obj_align(g_title, LV_ALIGN_TOP_MID, 0, 16);

    g_step = make_label(g_screen, &mad_font_32, lv_color_white());
    lv_obj_align(g_step, LV_ALIGN_CENTER, 0, -24);

    g_problem = make_label(g_screen, &mad_font_14, lv_color_hex(0xF0A030));
    lv_obj_align(g_problem, LV_ALIGN_CENTER, 0, 14);

    g_detail = make_label(g_screen, &mad_font_14, lv_color_hex(0xC8D2DC));
    lv_obj_align(g_detail, LV_ALIGN_BOTTOM_MID, 0, -20);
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

void setup_screen_show_pairing(const char* title, const std::string& code, const char* hint,
                               const char* problem) {
    lv_label_set_text(g_title, title);
    lv_label_set_text(g_step, code.empty() ? "..." : code.c_str());
    lv_label_set_text(g_problem, problem != nullptr ? problem : "");
    lv_label_set_text(g_detail, hint);
    show();
}

}  // namespace mad
