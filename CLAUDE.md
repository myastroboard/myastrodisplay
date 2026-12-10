# MyAstroDisplay - instructions for AI coding agents

Firmware, web installer and enclosure of the MyAstroDisplay desk screen. Read [README.md](README.md)
first.

@.github/instructions/org-standards.instructions.md

The organization standards apply in full, with the relaxations below (section "How the rules are
layered" allows them when stated here, with the reason).

## Relaxations of the organization standards

- **Section 4 (logging)**: there is no Python backend. The firmware logs through one module
  (`include/log.h`, `MAD_LOGE/W/I/D`) wrapping `ESP_LOG*`; never `Serial.print` for diagnostics
  in committed code. Never log the device token, the Wi-Fi password or a Cloudflare service token.
- **Section 5 (frontend)**: the display is LVGL, not HTML. The web installer page (GitHub Pages,
  M3) follows section 5 as written: no CDN, vendor ESP Web Tools.
- **Section 13 (Python tooling)**: not applicable (C++). Formatting: `clang-format`
  (`.clang-format`, version pinned in `requirements-dev.txt`); build and tests: PlatformIO.
- **Section 3 (i18n)**: the firmware ships no translations. Every string it shows comes translated
  from the server (`labels` of the summary); built-in fallbacks are English only.

## The server contract

- The source of truth is MyAstroBoard's
  [docs/MYASTRODISPLAY_API.md](https://github.com/myastroboard/myastroboard/blob/main/docs/MYASTRODISPLAY_API.md)
  (`D:\Code\myastroboard\docs\MYASTRODISPLAY_API.md` on the maintainer's machine). Never change the API
  shape from here: ask for the change on the MyAstroBoard side, which owns `/api/myastrodisplay/v1/`.
- Unknown fields are ignored; a missing value is `null` and must display as "-", never as 0.
- Tokens go in `Authorization: Bearer`, never in a URL, never in a log.
- Honour `Retry-After` on 429 and 503; 401 means "back to pairing"; 410 on `pair/poll` means "start
  a new pairing".
- HTTPS is validated against the ESP-IDF Mozilla CA bundle; plain HTTP only for RFC 1918 or `.local`
  addresses.

## Hardware facts

Waveshare ESP32-S3-Touch-LCD-1.54: ESP32-S3R8 (8 MB octal PSRAM, 16 MB flash), ST7789 240x240,
CST816 touch, QMI8658 IMU, 3 buttons, USB-C, optional LiPo. Pin assignments live in
`include/board.h`, each cited to a source listed in [docs/hardware.md](docs/hardware.md) (with the
power circuit): never hardcode a GPIO elsewhere, never guess one.

Decisions that deviate from or add to the specification are written as ADRs in `docs/adr/`.

## Commands

```bash
pio run                      # build
pio run -t upload            # flash over USB-C
pio device monitor           # serial log
pio test -e native           # host tests (src/model/), needs g++ on the PATH
clang-format --dry-run -Werror $(git ls-files '*.cpp' '*.h')   # format check (src/fonts/ excluded)
node scripts/gen_fonts.mjs   # regenerate src/fonts/ (Node.js)
pio run -e screenshots && .pio/build/screenshots/program   # README images, from the repo root
```

On Windows, run `pio` from PowerShell or cmd, not Git Bash: the pioarduino platform refuses to
install its Python dependencies under MSys.

## Things to know

- `partitions.csv` holds two OTA slots: OTA rollback (D6) depends on it, do not shrink them below
  the firmware size plus margin.
- `platformio.ini` pins pioarduino 55.03.313 (Arduino-ESP32 3.3.13), LVGL 9.6.0 and ArduinoJson
  7.4.3; M0 runs on the board with them (2026-12-09: display, touch, buttons, PWR over USB).
  The battery power-off path is still untested.
- Code under `src/model/` stays free of Arduino and LVGL so it builds on the host for tests.
- Text fonts are Latin-1 plus Latin Extended-A and typographic punctuation (server labels carry
  accents, ADR 0004); LVGL's built-in fonts are ASCII only and are disabled in `include/lv_conf.h`.
- No ports: the device serves nothing except its captive portal during setup.
- The PlatformIO VS Code extension overwrites `.gitignore` (with its own five lines) and
  `.vscode/extensions.json` whenever it regenerates the project (`pio project init --ide vscode`).
  `.vscode/settings.json` turns off the automatic regeneration on a `platformio.ini` change; after
  a manual "Rebuild IntelliSense Index", check `git diff .gitignore .vscode` and restore them.
