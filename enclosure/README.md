# MyAstroDisplay enclosure: the "lunar pebble"

A small 3D-printed moon rock for your MyAstroDisplay, with an astronaut sitting on top and footprints climbing up its back.

![MyAstroDisplay in its lunar pebble enclosure](docs/hero.png)

It holds the **Waveshare ESP32-S3-Touch-LCD-1.54** module **as delivered, inside its own molded case** (46 × 46 × 22.5 mm). Nothing to open, solder or glue: the module slides in from the back and the back cover clips on.

- About 58 × 62 mm from the front, it stands on its own (tilted back by 10°).
- The whole touch screen stays free for your finger: tap, swipe and long press.
- The three buttons (minus, power, plus) are printed push buttons in three small craters on top. You can press and hold them.
- The USB-C cable runs out underneath, towards the back (90° angled cable recommended, see below).
- The astronaut is a separate part: the enclosure works without it.

<p align="center">
  <img src="docs/hero-front.png" alt="Front view" width="45%">
  <img src="docs/assembly.gif" alt="Assembly animation" width="53%">
</p>

## Words used in this page

| Word | Meaning |
|---|---|
| **Pebble** | The whole printed rock: shell + back cover |
| **Shell** | Front part of the pebble: screen opening, button craters, pocket the module slides into |
| **Back cover** | Rear part of the pebble, clipped onto the shell |
| **Push buttons** | The three small printed parts that pass your press to the module's buttons |
| **Collar** | The wide disc at the bottom of a push button, which keeps it from falling out |
| **Button caps** | The module's own buttons, sticking out 0.8 mm from its case |

## What's in this folder

| Folder | Content |
|---|---|
| `3mf/` | Complete multicolor print plate (see [Print the parts](#1-print-the-parts) for slicer support) |
| `stl/` | Single-color STL files, one per part, already oriented for printing. `*-plain-*` = plain variant without decoration or astronaut |
| `step/` | STEP assembly (zipped, see [Notes](#notes)) |
| `src/` | Parametric Python source and build scripts (see [Rebuilding the files](#rebuilding-the-files)) |
| `docs/` | Images and animation used in this README |
| `CHANGELOG.md` | Version history of the enclosure |

## What you need

- A **Waveshare ESP32-S3-Touch-LCD-1.54** module in its case, flashed with MyAstroDisplay (browser install on [myastroboard.org/myastrodisplay](https://myastroboard.org/myastrodisplay)).
- The printed parts: shell, back cover, three push buttons and, if you like, the astronaut.
- A **USB-C cable with a 90° angled plug** (see [Recommended USB-C cable](#recommended-usb-c-cable)).
- For the astronaut: a 7 mm piece of 1.75 mm filament as a pin.
- Optional: the 3.7 V LiPo battery (see [Optional battery](#optional-battery)).

## 1. Print the parts

![The parts in their print orientation](docs/step-1-print.png)

Everything prints **without supports**, in the orientation of the STL files and the 3MF plate:

| Part | Orientation on the plate | Colors (multicolor 3MF) |
|---|---|---|
| Shell | front face down on the plate | Grey + Cool White (screen ring, craters, rays, button symbols) + Black (crater shadows, footprints) |
| Back cover | joint face down, domed back up | Grey + Black (footprints) |
| 3 push buttons | collar down | minus and plus Cool White, power Yellow |
| Astronaut | sitting on the plate | Cool White + Yellow (visor) + Grey (helmet ring, backpack, gloves, boots) |

Suggested settings: PLA, 0.2 mm layers, 3 walls, 15% infill. The pebble (shell + back cover) takes about 50 g of filament, the other parts a few grams.

**Multicolor printer**: open `3mf/myastrodisplay-pebble-v4-multicolor-U1.3mf`. Every part is already split by color and assigned to a filament: 1 Grey, 2 Cool White, 3 Black, 4 Yellow. The file is tested on a Snapmaker U1 with Snapmaker Orca. It uses the Bambu Studio / OrcaSlicer project format, so other Orca-based slicers should open it the same way; other slicers are untested.

**Single-color printer**: use the STL files in `stl/`. The colored details become 0.6 mm deep recesses. You can paint them, or, for the shell (printed face down), print the first 3 layers (0.6 mm) in grey and switch to a light filament at layer 4: the recesses then show the second color. If you prefer a plain look, print the `*-plain-*` variant.

## 2. Put the push buttons in

![Slide the push buttons in from the back](docs/step-2-buttons.png)

From inside the shell, slide the three push buttons along the groove under the top, collar down, and push their stems up into the three holes: **minus** on the left, **power** (yellow) in the middle, **plus** on the right, seen from the front.

The module's own buttons do the spring work: the printed buttons just pass your press through.

## 3. Slide the module in

![Slide the module in from the back](docs/step-3-module.png)

Hold the shell with the push buttons in place. Slide the module in **straight**, screen forward, **USB-C at the bottom**, until it rests against the front face. The module's button caps follow the groove under the top and end up right under the push buttons.

The screen sits behind a 28.8 mm square opening in a thin 0.6 mm front face: the white border of the module is hidden, the whole touch area stays reachable.

## 4. Clip the back cover on

![Clip the back cover on](docs/step-4-back.png)

Push the back cover onto the shell until it clicks: a 6 mm U-shaped lip and two small notches on the sides hold it, no screws, no glue. To open it again, gently spread the back cover on the sides and pull.

## 5. Add the astronaut (optional)

![Pin the astronaut on top](docs/step-5-astronaut.png)

Cut 7 mm of 1.75 mm filament, push it into the hole of the rock on the top right shoulder, then press the astronaut on it. It can be removed at any time: the enclosure works the same without it.

## 6. Plug in the USB-C cable

| Plug in from below | Cable out at the back |
|---|---|
| ![Plug the angled USB-C cable in from below](docs/step-6-usb-plug.png) | ![The cable runs out at the back](docs/step-6-usb.png) |

Plug the angled plug into the module from underneath, **cable pointing to the back** (USB-C is reversible, so turn the plug until the cable goes backwards). The cable runs in the open channel under the pebble and leaves at the back.

### Recommended USB-C cable

![Example of a suitable cable: flat USB-C cable with a 90° angled plug](docs/usb-c-cable-90.png)

A straight plug does **not** fit: it needs about 5 cm under the module. Use a **USB-C cable with a 90° angled plug** (flat cables are fine) whose head is at most:

- 10 mm high under the port,
- 14 mm wide,
- 6.5 mm in front of the port axis and 8 mm behind it.

These limits are parameters of `src/pebble.py` (`PLUG_H`, `PLUG_W`, `PLUG_FRONT`, `PLUG_BACK`) if you need to adapt the channel to your cable.

## Using the buttons

The printed buttons map to the module's buttons: **minus** = BOOT, **power** = PWR, **plus** = PLUS. What each press does is described in the main README, [Buttons](../README.md#buttons).

**Download mode** (firmware recovery): keep **minus** pressed and plug the other end of the cable into your computer. The minus button stays reachable with the cable in place.

## Screen orientation

The reference orientation is **0°**, the module's native one: USB-C at the bottom, buttons on top. The display can also be rotated in software (0/90/180/270°), but the enclosure is designed for 0°.

## Optional battery

The module accepts a 3.7 V LiPo on its MX1.25 connector. The battery goes **inside the Waveshare case**, as Waveshare intends, so the enclosure is the same with or without it. Powering off on battery (long press on power) is described in the main README; that path has not been tested on the board yet.

## Rebuilding the files

Everything comes from one parametric source, `src/pebble.py`. Fits and critical dimensions are named parameters at the top of the file (default clearance 0.2 mm sliding, 0.1 mm tight).

Run from the `enclosure/` folder (tested with Python 3.12):

```sh
pip install -r src/requirements.txt
python src/export.py
```

`export.py` first runs the fit checks of `src/checks.py` and stops with an error if one fails. Then it **overwrites the committed files** in `3mf/`, `stl/` and `step/`, and writes check renders (views, middle section, astronaut, plain variant) into `renders/`, which git ignores. Pass another folder as argument (`python src/export.py /tmp/out`) to leave the committed files alone.

The checks make sure there is no collision between the module, its button caps, the push buttons, the angled plug and the cable, that the module slides in without its button caps catching, that the plug stays above the table, that walls around the module are at least 1.6 mm, and that the colored parts of each piece add up exactly. Run them alone with `python src/checks.py`.

The images and animation of this README are rendered with Blender (Cycles), from the same source and with the real screen image `docs/images/now.png` of the repository:

```sh
# Python 3.11 only: bpy 5.0.1 (Blender as a Python module, no Blender install needed) exists only for 3.11
pip install -r src/requirements-blender.txt
python src/blender_visuals.py all    # hero, assembly steps and GIF into docs/
```

The images in `docs/` were rendered with these versions, with Cycles on the CPU under Linux x86_64. Use a separate environment from the one of `export.py`: the two pin different numpy versions.

The first argument is `hero`, `steps`, `gif` or `all`. Environment variables:

| Variable | Effect |
|---|---|
| `DRAFT=1` | Quick low-resolution renders |
| `ONLY_STEPS=step-3-module,step-4-back` | Render only these assembly steps (and skip the print plate image) |
| `GIF_FRAMES=0,32,63` | Render only these frames of the animation (the GIF itself is not assembled) |

## Notes

- Module dimensions come from the official Waveshare drawing and measurements of a real module (button caps sticking out 0.8 mm, power button and USB-C centered). The board itself is described in [docs/hardware.md](../docs/hardware.md).
- No metal near the Wi-Fi antenna, and no holes for sound or microphone (not used).
- The STEP file is a **faceted solid**: the organic shape is built as an exact mesh with manifold3d, without B-rep surfaces. Use it for size and position references; the Python source is the reference.
- In the images, the Waveshare module and the angled cable are simplified stand-ins.

## License

The enclosure (source, 3MF, STL, STEP and images) is licensed under [Creative Commons Attribution-ShareAlike 4.0 International (CC BY-SA 4.0)](https://creativecommons.org/licenses/by-sa/4.0/). It is an original design: no geometry is taken from third-party models.
