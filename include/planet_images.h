// MyAstroDisplay - the planets, as MyAstroBoard draws them (scripts/gen_planets.mjs).
#pragma once

#include <lvgl.h>

#include <cstdint>
#include <string>

namespace mad {

enum class PlanetSize {
    Large,  // Alone on the stage.
    Small,  // Beside the Moon or another planet.
};

struct PlanetImage {
    lv_image_dsc_t image;  // Transparent around the planet, which is in its middle.
    int32_t globe;         // Diameter of the planet without its rings.
    uint32_t color;        // Its main colour, for a glow around it.
};

// key is the server's name for the planet ("jupiter"). Null for one the firmware cannot draw.
const PlanetImage* planet_image(const std::string& key, PlanetSize size);

}  // namespace mad
