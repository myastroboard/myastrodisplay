"""Fit and color complementarity checks, run by export.py before writing anything.
Run alone: python src/checks.py. License CC BY-SA 4.0."""
import sys, os
sys.path.insert(0, os.path.dirname(__file__))
import numpy as np
import pebble as pb

CABLE_CHECK_Y = 40.0   # the cable is checked up to this depth: beyond it, it has left the pebble
FLAT_CABLE_W = 12.0    # flat cable lying on the table behind the plug
FLAT_CABLE_T = 3.0


def module():
    return pb.box(0, pb.MOD_W, pb.MOD_Y0, pb.MOD_Y1, 0, pb.MOD_H)


def button_caps(d=4.0):
    """The module's own buttons, sticking out BTN_PROTRUSION above its case."""
    return pb.union([pb.cyl_z(x, pb.BTN_YA, pb.MOD_H - 0.1, pb.MOD_H + pb.BTN_PROTRUSION, d) for x in pb.BTN_XS.values()])


def button_caps_insertion(d=4.0):
    """Path of the button caps while the module slides in, from the back of the shell to the stop."""
    return pb.union([pb.cyl_z(x, y, pb.MOD_H - 0.1, pb.MOD_H + pb.BTN_PROTRUSION, d)
                     for x in pb.BTN_XS.values() for y in np.arange(pb.BTN_YA, pb.Y_SPLIT + pb.LIP_LEN + 0.5, 0.5)])


def usb_plug():
    """Envelope of a 90 deg angled USB-C head going backwards (PLUG_W x PLUG_FRONT+PLUG_BACK x PLUG_H)
    and of the flat cable lying on the table behind it. Returns (head, cable)."""
    f = pb.box(pb.USB_X - pb.PLUG_W / 2, pb.USB_X + pb.PLUG_W / 2, pb.USB_YA - pb.PLUG_FRONT, pb.USB_YA + pb.PLUG_BACK, -pb.PLUG_H, 0)
    c = pb.box(pb.USB_X - FLAT_CABLE_W / 2, pb.USB_X + FLAT_CABLE_W / 2, pb.USB_YA, 90,
               pb.Z_TABLE + 0.01, pb.Z_TABLE + FLAT_CABLE_T)
    c = c.translate((0, 0, -pb.Z_TABLE)).rotate((pb.TILT, 0, 0)).translate((0, 0, pb.Z_TABLE))
    return f, c


def run_checks(parts, buttons, placed_astronaut):
    """parts: pebble_parts(); buttons: {name: push button}; placed_astronaut: on its rock, or None.
    Prints one line per check and returns True when all pass."""
    ok = True

    def chk(name, v, lim=0.01):
        nonlocal ok
        good = v <= lim
        ok &= good
        print(f"  {'OK ' if good else 'ERR'} {name}: {v:.3f} (max {lim:g})")

    peb = {k: pb.union(list(d.values())) for k, d in parts.items()}
    whole = pb.union(list(peb.values()))
    print("Interferences (mm3, expected 0):")
    chk("module / pebble", (module() ^ whole).volume())
    chk("button caps / pebble", (button_caps() ^ whole).volume())
    chk("button caps during insertion (module slid straight in) / shell", (button_caps_insertion() ^ peb["shell"]).volume())
    for k, b in buttons.items():
        chk(f"button {k} / pebble", (b ^ whole).volume())
        chk(f"button {k} / module", (b ^ module()).volume())
    f, c = usb_plug()
    chk("angled USB-C plug / pebble", (f ^ whole).volume())
    chk("cable / pebble (before the exit)", (c.trim_by_plane((0, -1, 0), -CABLE_CHECK_Y) ^ whole).volume())
    t = np.radians(pb.TILT)
    below_table = lambda m: m.trim_by_plane((0, np.sin(t), -np.cos(t)), -pb.Z_TABLE * np.cos(t)).volume()
    chk("plug below the table plane", below_table(f))
    chk("shell / back", (peb["shell"] ^ peb["back"]).volume())
    if placed_astronaut is not None:
        chk("astronaut / pebble", (placed_astronaut ^ whole).volume(), 0.05)

    # Walls: the pocket grown by 1.6 mm, and the back groove grown by 1.2 mm, must stay inside the
    # outer body (the open USB-C channel excepted). The 0.5 mm3 tolerance covers a 0.4 mm3 sliver at
    # the back of the shell (y 20 to 23), where the back starts to curve in.
    def grow(e, y0, y1, r=None):
        cs = pb.rounded_rect(pb.XC, pb.Z_POCKET / 2, pb.MOD_W + 2 * pb.CLEARANCE + 2 * e, pb.Z_POCKET + 2 * e, (r if r else pb.POCKET_R) + e)
        return pb.extrude_y(cs, y0, y1)
    ext = pb.outer_body()
    channel = pb.usb_channel().trim_by_plane((0, 0, -1), 0)
    chk("wall >= 1.6 mm around the pocket", ((grow(1.6, pb.MOD_Y0, pb.Y_SPLIT) - channel) - ext).volume(), 0.5)
    e = pb.LIP_T + pb.CLEARANCE + 1.2
    groove_grown = grow(e, pb.Y_SPLIT, pb.Y_SPLIT + pb.LIP_LEN + pb.CLEARANCE, pb.LIP_R - pb.LIP_T).trim_by_plane((0, 0, -1), -pb.LIP_Z_MAX)
    chk("wall >= 1.2 mm around the back groove", ((groove_grown - channel) - ext).volume(), 0.5)
    chk("notches / back (0.1 clearance when closed)", (pb._notch() ^ peb["back"]).volume())

    # Each piece is split by color: the colors must add up to the piece, without tiny fragments.
    print("Color complementarity:")
    for k, d in parts.items():
        s = sum(m.volume() for m in d.values())
        chk(f"{k}: union - sum", abs(peb[k].volume() - s), 0.05)
        for col, m in d.items():
            vols = [x.volume() for x in m.decompose()]
            chk(f"{k}/{col}: slivers < 0.05 mm3 ({len(vols)} components)", sum(1 for v in vols if v < 0.05), 0)
    return ok


if __name__ == "__main__":
    parts = pb.pebble_parts()
    buttons = {k: pb.push_button(x) for k, x in pb.BTN_XS.items()}
    x, y = pb.ASTRO_POS
    a = pb.union(list(pb.astronaut().values())).translate((x, y, pb.ROCK_TOP_Z))
    ok = run_checks(parts, buttons, a)
    print("ALL OK" if ok else "FAILURES")
    sys.exit(0 if ok else 1)
