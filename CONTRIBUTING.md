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
pio run -e screenshots && .pio/build/screenshots/program   # README images (docs/images/)
```

The README images are the real screens, drawn on the computer with LVGL from made-up data
(`tools/screenshots/roswell.json`, at a frozen time). After changing a screen, run the last command
from the repository root and commit the new `docs/images/*.png`.

CI runs the format check, the host tests and the firmware build on every pull request, and a
`feature/` or `fix/` branch must add a `CHANGELOG.md` entry.

## Updating dependencies

Dependabot proposes updates for the GitHub Actions and for `requirements-dev.txt`. It does not know
PlatformIO: the platform (pioarduino), LVGL and ArduinoJson pinned in `platformio.ini` are updated
by hand, one at a time, after reading their release notes. An update is done when the build and
the host tests pass and the screen has been checked on the board (display, touch, buttons, Wi-Fi,
pairing): the CI cannot see the hardware. Keep CLAUDE.md's "Things to know" in step with the
pinned versions.

## Releasing

Versions follow [Semantic Versioning](https://semver.org/) and come from the git tag alone: a
build without one reports `0.0.0-dev` (`include/config.h`).

1. Check that `CHANGELOG.md`'s `## [Unreleased]` section says everything the release brings: it
   becomes the release notes.
2. Tag `main` and push the tag:

   ```bash
   git switch main && git pull
   git tag -a v0.1.0 -m "v0.1.0"
   git push origin v0.1.0
   ```

3. `release.yml` checks the format, runs the host tests, builds the firmware with that version and
   publishes the GitHub release: notes from the changelog and the commits since the previous tag,
   `myastrodisplay-X.Y.Z-full.bin` (first install), `myastrodisplay-X.Y.Z-ota.bin` (updates) and
   `SHA256SUMS`.
4. Once it is published, `pages.yml` puts the new image and its ESP Web Tools manifest on this
   repository's GitHub Pages, where the installer page fetches them
   ([ADR 0006](docs/adr/0006-firmware-on-github-pages.md)), and `post-release-cleanup.yml` opens a
   pull request that moves the Unreleased section to `## X.Y.Z (date)` and resets it. Merge it.

Push the tag rather than creating the release in GitHub's web page: the workflow creates the
release itself, with its files.
