# Enclosure changelog

Versions of the 3D-printed enclosure. The version is part of the file names
(`myastrodisplay-pebble-v4-*`) and is set by `VERSION` in `src/pebble.py`. Each entry says what
changed, then why.

## [Unreleased]

### Changes

- Source and documentation only, geometry unchanged (STL, 3MF and STEP regenerated and checked
  identical):
  - Translated to English: code, file names (`pebble.py`, `export.py`, `checks.py`, `render.py`,
    `blender_visuals.py`) and deliverables (`myastrodisplay-pebble-v4-*`).
  - README rewritten with illustrated assembly steps, a glossary and rebuild instructions. Blender
    renders (with the real screen `docs/images/now.png`) and assembly GIF, made by
    `src/blender_visuals.py`. Photo of the recommended angled USB-C cable.
  - Pinned dependencies in `src/requirements.txt` (build) and `src/requirements-blender.txt`
    (renders); clearer names and comments in the source.

### Fixes

- `export.py` and `checks.py` no longer crash on a Windows console: their messages are ASCII only.
- `export.py` stops with a clear message when a check fails, and restores the resolution and
  decoration settings even after an error.

## v4 (2026-12-11)

### Changes

- The push button groove now opens at the back of the shell, so the module slides straight in:
  in v3 it stopped 0.2 mm before the entrance and the module's button caps (0.8 mm proud) caught
  on it. The back cover closes the groove, still without glue. New check: path of the button caps
  during insertion.
- USB-C channel widened from 15 to 16 mm and moved 3 mm forward (`PLUG_W` 14, `PLUG_FRONT` 6.5,
  `PLUG_BACK` 8, `CHANNEL_MARGIN` 1), for the thick head of flat angled cables. The front chamfer
  is limited to keep a 1.6 mm wall. The table height now comes from the back of the plug head:
  the pebble is 0.8 mm taller.

### Fixes

- The single-color astronaut STL is complete again: helmet rim, backpack, gloves, boots and collar
  were missing since v3. The visor is recessed by 0.9 mm for painting.

## v3 (2026-12-10)

### Changes

- Detailed 20 mm astronaut (visor with rim, collar, chest box, belt, backpack, gloves, boots),
  3 colors, still without supports: the v2 one was too simple.
- Busier front face, the main one: shaded craters (light rim and black shadow), a rayed crater,
  footprints crossing up to the rock, front chamfer increased to 1.4 mm.
- Back cover held more firmly: lip lengthened to 6 mm, two clip notches on the sides (0.45 mm),
  sliding clearance and a 0.5 mm relief so the lip can flex.

## v2 (2026-12-10)

### Fixes

- 45 deg, 4 mm chamfer on the front edge of the USB-C channel, table side (`CHANNEL_CHAMFER`): the
  angled cable leaves almost flat and hit that edge. The cable check now lays the cable flat on
  the table.

## v1 (2026-12-10)

### Changes

- First version: lunar pebble holding the Waveshare module in its own case, 0.6 mm front face with
  a 28.8 mm opening in a 45 deg flared crater.
- Three printed push buttons (minus, PWR, plus) in craters on top, can be held down; open channel
  under the pebble for a 90 deg angled USB-C cable going backwards.
- Removable back cover on a U-shaped lip, craters, multicolor footprints, removable astronaut
  sitting on a rock.
- Deliverables: Snapmaker U1 multicolor 3MF, single-color STL, STEP, plain variant without
  decoration.
