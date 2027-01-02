// MyAstroDisplay - the textured Moon, on the "Moon" screen and in the event animations.
#pragma once

#include <lvgl.h>

#include <cstdint>
#include <optional>

#include "moon_texture.h"

namespace mad {

constexpr int32_t kMoonCanvasSize = kMoonTextureSize;

// A canvas of that size, transparent around the Moon, blank until drawn. Its pixels are freed with
// it. The caller places it.
lv_obj_t* moon_canvas_create(lv_obj_t* parent);

// Draws the Moon with its unlit part darkened. Without the direction, the place of the shadow would
// be a guess: the whole disc, dimmed to the phase. copper tints it as the Earth's shadow does in a
// lunar eclipse, from 0 (none) to 255 (totality).
void moon_canvas_draw(lv_obj_t* canvas, int phase_pct, std::optional<bool> waxing,
                      uint8_t copper = 0);

}  // namespace mad
