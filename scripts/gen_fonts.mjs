// Regenerates the LVGL fonts in src/fonts/ from the vendored Montserrat TTF files.
//
// Every string the firmware shows comes translated from the server, accented letters included
// (French, Spanish...): text fonts cover Latin-1 (U+0020-U+007E, U+00A0-U+00FF).
// The score font only holds what a score can be: digits and "-" (unknown).
//
// Needs Node.js; lv_font_conv is pinned. Run from the repository root, in any shell:
//   node scripts/gen_fonts.mjs
import { spawnSync } from "node:child_process";
import { mkdirSync } from "node:fs";

const CONVERTER = "lv_font_conv@1.5.3";
const SOURCE_DIR = "assets/fonts/montserrat";
const OUTPUT_DIR = "src/fonts";
const LATIN1 = "0x20-0x7E,0xA0-0xFF";

const FONTS = [
  { name: "mad_font_14", file: "Montserrat-Medium.ttf", size: 14, range: LATIN1 },
  { name: "mad_font_20", file: "Montserrat-Medium.ttf", size: 20, range: LATIN1 },
  { name: "mad_font_32", file: "Montserrat-SemiBold.ttf", size: 32, range: LATIN1 },
  { name: "mad_font_score", file: "Montserrat-SemiBold.ttf", size: 96, range: "0x2D,0x30-0x39" },
];

mkdirSync(OUTPUT_DIR, { recursive: true });

for (const font of FONTS) {
  const args = [
    "--yes", CONVERTER,
    "--font", `${SOURCE_DIR}/${font.file}`,
    "--size", String(font.size),
    "--range", font.range,
    "--bpp", "4",
    "--format", "lvgl",
    "--no-compress",
    "--lv-include", "lvgl.h",
    "--lv-font-name", font.name,
    "-o", `${OUTPUT_DIR}/${font.name}.c`,
  ];
  console.log(`${font.name}: ${font.file} ${font.size}px`);
  // shell: true so that npx resolves to npx.cmd on Windows. No argument contains spaces.
  const result = spawnSync("npx", args, { stdio: "inherit", shell: true });
  if (result.status !== 0) {
    console.error(`${font.name}: lv_font_conv failed (exit ${result.status})`);
    process.exit(1);
  }
}
