// Regenerates src/images/planet_images.cpp, the planets of the event animations, from the drawings
// MyAstroBoard shows them with (assets/planets/, a copy of its static/img/bodies/), so that both
// show the same planets.
//
// Each planet is drawn at two sizes, without the background of the drawing and cropped to what is
// left: nothing is scaled on the board. The sizes keep the proportions of the drawings.
//
// Needs Node.js; resvg-wasm is pinned. Run from the repository root, in any shell:
//   node scripts/gen_planets.mjs
import { spawnSync } from "node:child_process";
import { mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { createRequire } from "node:module";
import { tmpdir } from "node:os";
import { join } from "node:path";

const RASTERIZER = "@resvg/resvg-wasm@2.6.2";
const SOURCE_DIR = "assets/planets";
const OUTPUT_DIR = "src/images";
const PLANETS = ["mercury", "venus", "mars", "jupiter", "saturn", "uranus", "neptune"];
const SIZES = { Large: 120, Small: 44 }; // Of the whole drawing, before cropping, in pixels.
const DRAWING = 200; // Side of the drawings' viewBox.
const OVERSAMPLING = 8;
const BACKGROUND = /<rect width="200" height="200" fill="#[0-9a-f]{6}" \/>/;
const GLOBE = /<clipPath id="\w+-clip">\s*<circle cx="100" cy="100" r="(\d+)" \/>/;
const COLOR = /<stop offset="55%" stop-color="#([0-9a-f]{6})" \/>/;

async function loadRasterizer() {
  const dir = mkdtempSync(join(tmpdir(), "gen-planets-"));
  try {
    // One command string through the shell, so that npm resolves to npm.cmd on Windows.
    const command = `npm install --no-save --no-audit --no-fund --ignore-scripts ${RASTERIZER}`;
    writeFileSync(join(dir, "package.json"), "{}");
    const result = spawnSync(command, { cwd: dir, stdio: "inherit", shell: true });
    if (result.status !== 0) {
      throw new Error(`cannot install ${RASTERIZER} (exit ${result.status})`);
    }
    const require = createRequire(join(dir, "package.json"));
    const { Resvg, initWasm } = require("@resvg/resvg-wasm");
    await initWasm(readFileSync(require.resolve("@resvg/resvg-wasm/index_bg.wasm")));
    return Resvg;
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }
}

function find(svg, pattern, what, planet) {
  const match = svg.match(pattern);
  if (!match) {
    throw new Error(`${planet}.svg: no ${what}, has the drawing changed?`);
  }
  return match;
}

// The drawing at size x size: red, green, blue (0-255, not multiplied by alpha), alpha per pixel.
function rasterize(Resvg, svg, size) {
  const side = size * OVERSAMPLING;
  const { pixels } = new Resvg(svg, { fitTo: { mode: "width", value: side } }).render();
  const out = [];
  for (let y = 0; y < size; y += 1) {
    for (let x = 0; x < size; x += 1) {
      const sum = [0, 0, 0, 0]; // resvg multiplies the colours by alpha: they average as they are.
      for (let sy = y * OVERSAMPLING; sy < (y + 1) * OVERSAMPLING; sy += 1) {
        for (let sx = x * OVERSAMPLING; sx < (x + 1) * OVERSAMPLING; sx += 1) {
          for (let c = 0; c < 4; c += 1) {
            sum[c] += pixels[(sy * side + sx) * 4 + c];
          }
        }
      }
      const alpha = Math.round(sum[3] / OVERSAMPLING ** 2);
      const color = sum.slice(0, 3).map((v) => (alpha ? Math.round((v * 255) / sum[3]) : 0));
      out.push([...color.map((v) => Math.min(v, 255)), alpha]);
    }
  }
  return out;
}

// The same margin is cut on opposite sides, so the planet stays in the middle of its image.
function crop(pixels, size) {
  let marginX = size / 2;
  let marginY = size / 2;
  pixels.forEach(([, , , alpha], i) => {
    if (alpha > 0) {
      const x = i % size;
      const y = Math.floor(i / size);
      marginX = Math.min(marginX, x, size - 1 - x);
      marginY = Math.min(marginY, y, size - 1 - y);
    }
  });
  const kept = pixels.filter((_, i) => {
    const x = i % size;
    const y = Math.floor(i / size);
    return x >= marginX && x < size - marginX && y >= marginY && y < size - marginY;
  });
  return { width: size - 2 * marginX, height: size - 2 * marginY, pixels: kept };
}

// LVGL's RGB565A8: the colours, little-endian, then the alphas.
function encode(pixels) {
  const colors = pixels.flatMap(([r, g, b]) => {
    const value =
      (Math.round((r * 31) / 255) << 11) |
      (Math.round((g * 63) / 255) << 5) |
      Math.round((b * 31) / 255);
    return [value & 0xff, value >> 8];
  });
  return [...colors, ...pixels.map(([, , , alpha]) => alpha)];
}

const arrays = [];
const entries = [];
let total = 0;
const Resvg = await loadRasterizer();
for (const planet of PLANETS) {
  const source = readFileSync(`${SOURCE_DIR}/${planet}.svg`, "utf8");
  find(source, BACKGROUND, "background", planet);
  const svg = source.replace(BACKGROUND, "");
  const radius = Number(find(source, GLOBE, "globe", planet)[1]);
  const color = find(source, COLOR, "main colour", planet)[1].toUpperCase();
  const images = Object.entries(SIZES).map(([name, size]) => {
    const { width, height, pixels } = crop(rasterize(Resvg, svg, size), size);
    const bytes = encode(pixels);
    const id = `k${planet[0].toUpperCase()}${planet.slice(1)}${name}`;
    const lines = [];
    for (let i = 0; i < bytes.length; i += 24) {
      lines.push(`    ${bytes.slice(i, i + 24).join(",")},`);
    }
    arrays.push(`alignas(4) const uint8_t ${id}[] = {\n${lines.join("\n")}\n};`);
    total += bytes.length;
    const globe = Math.round((2 * radius * size) / DRAWING);
    console.log(`${id}: ${width}x${height}, globe ${globe}, ${bytes.length} bytes`);
    return `{image(${id}, sizeof(${id}), ${width}, ${height}), ${globe}, 0x${color}}`;
  });
  entries.push(`    {"${planet}",\n     {${images.join(",\n      ")}}},`);
}

mkdirSync(OUTPUT_DIR, { recursive: true });
writeFileSync(
  `${OUTPUT_DIR}/planet_images.cpp`,
  `// Generated by scripts/gen_planets.mjs from ${SOURCE_DIR}/: do not edit.
#include "planet_images.h"

namespace mad {
namespace {

${arrays.join("\n\n")}

constexpr lv_image_dsc_t image(const uint8_t* data, uint32_t size, uint32_t width,
                               uint32_t height) {
    lv_image_dsc_t dsc = {};
    dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
    dsc.header.cf = LV_COLOR_FORMAT_RGB565A8;
    dsc.header.w = width;
    dsc.header.h = height;
    dsc.header.stride = width * 2;
    dsc.data_size = size;
    dsc.data = data;
    return dsc;
}

struct Entry {
    const char* key;
    PlanetImage images[2];  // Large, small.
};

constexpr Entry kPlanets[] = {
${entries.join("\n")}
};

}  // namespace

const PlanetImage* planet_image(const std::string& key, PlanetSize size) {
    for (const Entry& entry : kPlanets) {
        if (key == entry.key) {
            return &entry.images[size == PlanetSize::Large ? 0 : 1];
        }
    }
    return nullptr;
}

}  // namespace mad
`,
);
console.log(`${OUTPUT_DIR}/planet_images.cpp: ${total} bytes of pixels`);
