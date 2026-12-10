// Regenerates the LVGL fonts in src/fonts/ from the vendored Montserrat TTF files.
//
// Every string the firmware shows comes translated from the server, accented letters included
// (French, Spanish, German, Polish...): text fonts cover Latin-1, Latin Extended-A (OE ligature
// included) and the typographic punctuation translators use (dashes, curly quotes, bullet,
// ellipsis), so a label never shows a missing glyph.
// The score font only holds what a score can be: digits and "-" (unknown).
//
// Needs Node.js; lv_font_conv is pinned. Run from the repository root, in any shell:
//   node scripts/gen_fonts.mjs
import { spawnSync } from "node:child_process";
import { mkdirSync } from "node:fs";

const CONVERTER = "lv_font_conv@1.5.3";
const SOURCE_DIR = "assets/fonts/montserrat";
const OUTPUT_DIR = "src/fonts";
const TEXT = "0x20-0x7E,0xA0-0x17F,0x2013-0x2014,0x2018-0x2019,0x201C-0x201D,0x2022,0x2026";

const FONTS = [
  { name: "mad_font_14", file: "Montserrat-Medium.ttf", size: 14, range: TEXT },
  { name: "mad_font_20", file: "Montserrat-Medium.ttf", size: 20, range: TEXT },
  { name: "mad_font_32", file: "Montserrat-SemiBold.ttf", size: 32, range: TEXT },
  { name: "mad_font_score", file: "Montserrat-SemiBold.ttf", size: 64, range: "0x2D,0x30-0x39" },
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
  // One command string through the shell, so that npx resolves to npx.cmd on Windows (an args
  // array with shell: true is deprecated). No argument contains spaces or shell characters.
  const result = spawnSync(`npx ${args.join(" ")}`, { stdio: "inherit", shell: true });
  if (result.status !== 0) {
    console.error(`${font.name}: lv_font_conv failed (exit ${result.status})`);
    process.exit(1);
  }
}
