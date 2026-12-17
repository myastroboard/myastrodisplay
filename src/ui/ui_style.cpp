// MyAstroDisplay - colours and widgets shared by the screens.
#include "ui_style.h"

#include "format.h"

namespace mad {

lv_color_t verdict_color(Verdict verdict) {
    switch (verdict) {
        case Verdict::Go:
            return lv_color_hex(0x1E7B34);
        case Verdict::Bof:
            return lv_color_hex(0xB86E00);
        case Verdict::NoGo:
            return lv_color_hex(0xA12424);
        case Verdict::Unknown:
            break;
    }
    return lv_color_hex(0x3B4048);
}

lv_color_t importance_color(Importance importance) {
    switch (importance) {
        case Importance::Critical:
            return lv_color_hex(0xFF5A5F);
        case Importance::High:
            return lv_color_hex(0xFFB340);
        case Importance::Medium:
            return lv_color_hex(0x5AB4FF);
        case Importance::Low:
            break;
    }
    return lv_color_hex(0x8A96A3);
}

lv_obj_t* make_screen(uint32_t background) {
    lv_obj_t* screen = lv_obj_create(nullptr);
    lv_obj_set_scrollable(screen, false);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(screen, lv_color_hex(background), 0);
    return screen;
}

lv_obj_t* make_label(lv_obj_t* parent, const lv_font_t* font, int32_t width, uint32_t color) {
    lv_obj_t* label = lv_label_create(parent);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    // A fixed one-line height: without it LVGL wraps a long text instead of ending it in "...".
    lv_obj_set_size(label, width, lv_font_get_line_height(font));
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOTS);
    lv_label_set_text(label, kUnknownValue);
    return label;
}

lv_obj_t* make_rect(lv_obj_t* parent) {
    lv_obj_t* rect = lv_obj_create(parent);
    lv_obj_remove_style_all(rect);
    lv_obj_set_style_bg_opa(rect, LV_OPA_COVER, 0);
    lv_obj_set_clickable(rect, false);
    return rect;
}

lv_obj_t* make_disc(lv_obj_t* parent, int32_t size, uint32_t color) {
    lv_obj_t* disc = make_rect(parent);
    lv_obj_set_size(disc, size, size);
    lv_obj_set_style_radius(disc, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(disc, lv_color_hex(color), 0);
    return disc;
}

void show_screen(lv_obj_t* screen) {
    if (lv_screen_active() != screen) {
        lv_screen_load(screen);
    }
}

}  // namespace mad
