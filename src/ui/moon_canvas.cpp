// MyAstroDisplay - the textured Moon.
#include "moon_canvas.h"

#include <algorithm>

#include "moon_phase.h"

namespace mad {
namespace {

constexpr float kShadow = 0.7F;  // How much the dark side is darkened, as on MyAstroBoard.

// What is left of the red, green and blue at the height of a lunar eclipse.
constexpr float kCopper[] = {0.76F, 0.30F, 0.17F};

// LVGL leaves a canvas's pixels to whoever allocated them.
void free_pixels(lv_event_t* event) {
    lv_draw_buf_t* pixels = lv_canvas_get_draw_buf(lv_event_get_target_obj(event));
    if (pixels != nullptr) {
        lv_draw_buf_destroy(pixels);
    }
}

}  // namespace

lv_obj_t* moon_canvas_create(lv_obj_t* parent) {
    lv_obj_t* canvas = lv_canvas_create(parent);
    lv_draw_buf_t* pixels = lv_draw_buf_create(kMoonCanvasSize, kMoonCanvasSize,
                                               LV_COLOR_FORMAT_ARGB8888, LV_STRIDE_AUTO);
    if (pixels != nullptr) {
        lv_draw_buf_clear(pixels, nullptr);
        lv_canvas_set_draw_buf(canvas, pixels);
    }
    lv_obj_add_event_cb(canvas, free_pixels, LV_EVENT_DELETE, nullptr);
    return canvas;
}

void moon_canvas_draw(lv_obj_t* canvas, int phase_pct, std::optional<bool> waxing, uint8_t copper) {
    lv_draw_buf_t* pixels = lv_canvas_get_draw_buf(canvas);
    if (pixels == nullptr) {
        return;
    }
    constexpr float kPixel = 2.0F / kMoonCanvasSize;  // The disc has a radius of 1.
    const float dimmed = static_cast<float>(std::clamp(phase_pct, 0, 100)) / 100.0F;
    float tint[3];
    for (int c = 0; c < 3; ++c) {
        tint[c] = 1.0F - (1.0F - kCopper[c]) * static_cast<float>(copper) / 255.0F;
    }
    const uint8_t* texture = kMoonTexture;
    for (int32_t row = 0; row < kMoonCanvasSize; ++row) {
        auto* out = static_cast<lv_color32_t*>(lv_draw_buf_goto_xy(pixels, 0, row));
        const float y = (static_cast<float>(row) + 0.5F) * kPixel - 1.0F;
        for (int32_t column = 0; column < kMoonCanvasSize; ++column, texture += 3) {
            const float x = (static_cast<float>(column) + 0.5F) * kPixel - 1.0F;
            const float lit = waxing ? moon_lit(x, y, phase_pct, *waxing, kPixel) : dimmed;
            const float light = 1.0F - kShadow * (1.0F - lit);
            out[column].red =
                static_cast<uint8_t>(static_cast<float>(texture[0]) * light * tint[0]);
            out[column].green =
                static_cast<uint8_t>(static_cast<float>(texture[1]) * light * tint[1]);
            out[column].blue =
                static_cast<uint8_t>(static_cast<float>(texture[2]) * light * tint[2]);
            out[column].alpha = static_cast<uint8_t>(255.0F * moon_disc_coverage(x, y, kPixel));
        }
    }
    lv_draw_buf_flush_cache(pixels, nullptr);
    lv_obj_invalidate(canvas);
}

}  // namespace mad
