# Contributing to MyAstroDisplay

General rules (branches, commits, pull requests, code of conduct) are the organization's:
[myastroboard/.github CONTRIBUTING.md](https://github.com/myastroboard/.github/blob/main/CONTRIBUTING.md).
This page covers what is specific to this firmware.

## Setup

- [PlatformIO](https://platformio.org/) (VS Code extension or CLI) and the host tools pinned in
  `requirements-dev.txt`, installed into PlatformIO's own Python:
  `~/.platformio/penv/Scripts/python -m pip install -r requirements-dev.txt` (Windows path; `bin/`
  elsewhere).
- A C++ compiler on the PATH for the host tests (g++; MSYS2 or WinLibs on Windows).
- Node.js, only to regenerate the fonts.
- The board: Waveshare ESP32-S3-Touch-LCD-1.54 on USB-C ([docs/hardware.md](docs/hardware.md)).

On Windows, run `pio` from PowerShell or cmd, not Git Bash: the platform refuses to install its
Python dependencies under MSys.

## Commands

```bash
pio run                      # build
pio run -t upload            # flash over USB-C
pio device monitor           # serial log
pio test -e native           # host tests (src/model/)
clang-format --dry-run -Werror $(git ls-files '*.cpp' '*.h')   # format check (src/fonts/ excluded)
node scripts/gen_fonts.mjs   # regenerate src/fonts/
```

CI runs the format check, the host tests and the firmware build on every pull request, and a
`feature/` or `fix/` branch must add a `CHANGELOG.md` entry.

## Updating dependencies

Dependabot proposes updates for the GitHub Actions and for `requirements-dev.txt`. It does not know
PlatformIO: the platform (pioarduino), LVGL and ArduinoJson pinned in `platformio.ini` are updated
by hand, one at a time, after reading their release notes. An update is done when the build and
the host tests pass and the screen has been checked on the board (display, touch, buttons, Wi-Fi,
pairing): the CI cannot see the hardware. Keep CLAUDE.md's "Things to know" in step with the
pinned versions.
