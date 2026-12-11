"""
MyAstroDisplay: "lunar pebble" enclosure (version: VERSION below)
Parametric Python source (manifold3d for exact booleans on the organic shape of
the pebble; the STEP file is built from these solids with OpenCascade, see
export.py). License CC BY-SA 4.0.

Coordinate system (mm), called the "module frame":
  X: width, left to right seen from the front (0 = left edge of the Waveshare module)
  Z: height along the front face (0 = bottom of the module, where the USB-C port is)
  Y: depth, towards the back (0 = front of the 0.6 mm front skin)
The Waveshare module in its case (46 x 46 x 22.5) fills
  X 0..46, Z 0..46, Y SKIN..SKIN+22.5.
Standing on the table, the whole enclosure tilts back by TILT degrees.

Reference screen orientation: 0 deg (native orientation of the module,
USB-C at the bottom, buttons on top).

All module dimensions come from the official Waveshare drawing and from
measurements of the module taken on 2026-12-10.
"""
import math
import numpy as np
from manifold3d import Manifold, CrossSection, Mesh, OpType

VERSION = "v4"   # enclosure version: file names of the deliverables, enclosure/CHANGELOG.md

# ---------------------------------------------------------------------------
# PARAMETERS
# ---------------------------------------------------------------------------
# Clearances
CLEARANCE = 0.2          # sliding fit
CLEARANCE_TIGHT = 0.1    # tight fit (back cover)

# Waveshare module in its case (official drawing + measurements)
MOD_W = 46.0         # width X
MOD_H = 46.0         # height Z
MOD_D = 22.5         # depth Y
BTN_PITCH = 10.0     # PLUS / PWR / BOOT
BTN_X_PWR = 23.0     # PWR centered (measured)
BTN_Y = 9.6          # button axis from the front of the module
BTN_PROTRUSION = 0.8 # button caps above the module case (measured)
USB_X = 23.0         # USB-C centered (measured)
USB_Y = 8.6          # USB-C axis from the front of the module
POCKET_R = 0.6       # pocket corner radius: a module with sharp corners still fits (0.2 clearance)

# Front face
SKIN = 0.6           # thickness of the skin in front of the screen
OPENING = 28.8       # square screen opening (visible area 28.12)
OPENING_R = 1.0      # corner radius of the opening
FLARE = 2.0          # depth of the 45 deg flared crater in front of the skin
RING_W = 2.0         # width of the light ring around the screen crater

# 90 deg angled USB-C cable going backwards (recommended cable, not included)
PLUG_H = 10.0        # height of the angled plug below the module ("1 cm")
PLUG_GAP = 0.5       # gap between the plug and the table
# thick angled head (flat cable), not measured: generous margins, adjust if needed
PLUG_W = 14.0        # max width of the angled head (X)
PLUG_FRONT = 6.5     # head overhang in front of the port axis (towards the front face)
PLUG_BACK = 8.0      # head length behind the port axis (flat cable sleeve)
CHANNEL_MARGIN = 1.0 # margin on each side of the head in the channel
CHANNEL_W = PLUG_W + 2 * CHANNEL_MARGIN   # width of the open channel under the pebble
CHIN_WALL = 1.6      # minimum wall in front of the channel, at table level
CHANNEL_CHAMFER = 4.0  # 45 deg chamfer of the front edge of the channel, table side: the cable leaves almost flat

# Standing on the table
TILT = 10.0          # backward tilt in degrees

# Printed push buttons (minus, PWR, plus) in three craters on top
PUSH_D = 5.0         # stem diameter
PUSH_COLLAR_D = 7.0  # collar diameter (inside the groove)
PUSH_COLLAR_T = 1.2  # collar thickness
PUSH_PROTRUSION = 1.2  # stem protrusion above the crater floor
GROOVE_H = 2.2       # groove height above the module (collar + clearance)
# the groove opens at the back of the shell, so the button caps slide straight in on insertion
TOP_WALL = 1.6       # wall between the groove and the crater floors
BTN_CRATER_R = 4.5   # floor radius of the button craters (45 deg flare)
BTN_CRATER_DEPTH = 1.8

# Pebble
PEBBLE_W = 58.0      # front width
SUPERELLIPSE_N = 4.6 # 2 = oval, > 4 = rounded square
ROUGHNESS = 1.3      # amplitude of the irregular edge
FRONT_CHAMFER = 1.4  # chamfer of the edge on the build plate side
BACK_Y0 = 19.0       # depth where the back starts to bulge
BACK_LEN = 27.0      # length of the bulge
BACK_EXP = 2.5       # bulge profile (2 = ellipse)

# Removable back cover
LIP_T = 1.6          # shell lip that goes into the back cover
LIP_LEN = 6.0        # long enough for the lip to flex when clipping
CLIP_H = 0.45        # height of the clip notches on the sides of the lip
CLIP_Z = (8.0, 32.0) # height range of the notches
RELIEF = 0.5         # back cover set back behind the lip: the lip can flex inwards
LIP_R = 5.0          # outer corner radius of the lip
LIP_Z_MAX = 38.0     # U-shaped lip: nothing above (the top corners of the pebble are too rounded)

# Decoration
DECOR = True         # False: plain variant (smooth pebble, no astronaut)
INLAY = 0.6          # depth of the multicolor inlays (= relief of the single-color STL)
ROCK_TOP_Z = 53.5    # height of the rock seat
PIN_D = 1.9          # hole for a 1.75 mm filament pin
PIN_DEPTH = 4.0
ASTRO_POS = (44.0, 9.0)  # x, y of the astronaut sitting on the rock

# ---------------------------------------------------------------------------
# Derived dimensions
# ---------------------------------------------------------------------------
TAN_T = math.tan(math.radians(TILT))
MOD_Y0 = SKIN
MOD_Y1 = SKIN + MOD_D
Y_FRONT = -FLARE                       # front face plane (build plate)
Y_SPLIT = MOD_Y1 + CLEARANCE_TIGHT     # split between shell and back cover
BTN_YA = MOD_Y0 + BTN_Y                # button axis in the frame
USB_YA = MOD_Y0 + USB_Y
BTN_XS = {"minus": BTN_X_PWR - BTN_PITCH, "pwr": BTN_X_PWR, "plus": BTN_X_PWR + BTN_PITCH}
Z_POCKET = MOD_H + CLEARANCE
Z_GROOVE = MOD_H + GROOVE_H
Z_CRATER_FLOOR = Z_GROOVE + TOP_WALL
Z_TOP = Z_CRATER_FLOOR + BTN_CRATER_DEPTH
# table: z = Z_TABLE + y * tan(tilt), below the angled plug
Y_PLUG_BACK = USB_YA + PLUG_BACK       # back of the head: its lowest point once tilted
Z_TABLE = -(PLUG_H + PLUG_GAP) - Y_PLUG_BACK * TAN_T
Z_BOTTOM = Z_TABLE - 3.0               # bottom of the outline (cut by the table)
XC = MOD_W / 2
# Reference point of the outline, below the module center (23): the upper half of the superellipse
# reaches Z_TOP and the lower half Z_BOTTOM; roughness and the front chamfer are applied radially from it.
ZC = 19.0


def z_table(y):
    return Z_TABLE + y * TAN_T


# ---------------------------------------------------------------------------
# Pebble outline (front view)
# ---------------------------------------------------------------------------
def _noise(t):
    terms = [(5, 0.35, 0.3), (7, 0.25, 1.7), (9, 0.2, 4.1), (11, 0.15, 2.2), (13, 0.1, 5.0)]
    return sum(a * math.sin(k * t + p) for k, a, p in terms)


def _mask(t):
    # no roughness on top (button area)
    d = math.degrees(t) % 360
    if 60 <= d <= 120:
        return 0.0
    if 45 < d < 60:
        return (60 - d) / 15
    if 120 < d < 135:
        return (d - 120) / 15
    return 1.0


def outline(n=None):
    """Outline (x, z): asymmetric superellipse + irregular edge, n points."""
    n = n or N_OUTLINE
    rough = ROUGHNESS if DECOR else 0.0
    a = PEBBLE_W / 2
    pts = []
    for i in range(n):
        t = 2 * math.pi * i / n
        c, s = math.cos(t), math.sin(t)
        x = XC + a * math.copysign(abs(c) ** (2 / SUPERELLIPSE_N), c)
        ch = (Z_TOP - ZC) if s > 0 else (ZC - Z_BOTTOM)
        z = ZC + ch * math.copysign(abs(s) ** (2 / SUPERELLIPSE_N), s)
        r = math.hypot(x - XC, z - ZC)
        k = 1 + rough * _noise(t) * _mask(t) / r
        pts.append((XC + (x - XC) * k, ZC + (z - ZC) * k))
    return np.array(pts)


def back_scale(y):
    """Scale factor of the section (1 = full front): bulging back."""
    if y <= BACK_Y0:
        return 1.0
    t = min((y - BACK_Y0) / BACK_LEN, 1.0)
    return max((1 - t ** BACK_EXP), 0.0) ** (1 / BACK_EXP)


def _ring(pts, y, s=1.0, inset=0.0):
    p = pts.copy()
    if inset:
        d = p - [XC, ZC]
        r = np.linalg.norm(d, axis=1)[:, None]
        p = [XC, ZC] + d * (1 - inset / r)
    x = XC + (p[:, 0] - XC) * s
    z = Z_BOTTOM + (p[:, 1] - Z_BOTTOM) * s      # scaled towards the bottom: the underside stays flat
    return np.c_[x, np.full(len(x), y), z]


def surface(theta, y, pts=None):
    """Point on the outer surface (theta around the front center) and its normal."""
    pts = outline() if pts is None else pts
    n = len(pts)

    def p(th, yy):
        f = (th % (2 * math.pi)) / (2 * math.pi) * n
        i0 = int(f) % n
        w = f - int(f)
        x, z = pts[i0] * (1 - w) + pts[(i0 + 1) % n] * w
        s = back_scale(yy)
        return np.array([XC + (x - XC) * s, yy, Z_BOTTOM + (z - Z_BOTTOM) * s])

    q = p(theta, y)
    dt = p(theta + 0.01, y) - p(theta - 0.01, y)
    dy = p(theta, y + 0.2) - p(theta, y - 0.2)
    nrm = np.cross(dy, dt)
    nrm /= np.linalg.norm(nrm)
    if np.dot(nrm, q - [XC, y, ZC]) < 0:
        nrm = -nrm
    return q, nrm


# ---------------------------------------------------------------------------
# Manifold primitives
# ---------------------------------------------------------------------------
SEG = 64              # circle segments
N_OUTLINE = 180       # points of the pebble outline
N_BACK_RINGS = 34     # sections of the bulging back


def extrude_y(cs, y0, y1):
    """Extrude an (x, z) section along Y, from y0 to y1."""
    m = cs.extrude(y1 - y0)                          # (u, v, w) w = 0..L
    T = [[1, 0, 0, 0], [0, 0, -1, y1], [0, 1, 0, 0]]  # x=u, y=y1-w, z=v (determinant +1)
    return m.transform(np.array(T, float))


def extrude_x(cs, x0, x1):
    """Extrude a (y, z) section along X."""
    m = cs.extrude(x1 - x0)
    T = [[0, 0, 1, x0], [1, 0, 0, 0], [0, 1, 0, 0]]
    return m.transform(np.array(T, float))


def rounded_rect(cx, cz, w, h, r):
    r = max(min(r, w / 2 - 0.01, h / 2 - 0.01), 0.0)
    if r <= 0:
        return CrossSection.square((w, h), True).translate((cx, cz))
    return CrossSection.square((w - 2 * r, h - 2 * r), True).offset(r, quality=SEG).translate((cx, cz))


def box(x0, x1, y0, y1, z0, z1):
    return Manifold.cube((x1 - x0, y1 - y0, z1 - z0)).translate((x0, y0, z0))


def cyl_z(x, y, z0, z1, d, d1=None):
    return Manifold.cylinder(z1 - z0, d / 2, (d1 if d1 else d) / 2, SEG).translate((x, y, z0))


def sphere(c, r, seg=SEG):
    return Manifold.sphere(r, seg).translate(tuple(c))


def capsule(a, b, r, seg=32):
    return Manifold.batch_hull([sphere(a, r, seg), sphere(b, r, seg)])


def union(lst):
    """Union of a list of solids (None and empty solids are skipped)."""
    lst = [m for m in lst if m is not None and not m.is_empty()]
    return Manifold.batch_boolean(lst, OpType.Add) if len(lst) > 1 else lst[0]


def keep_above_table(m):
    # table plane normal (module frame): (0, -sin t, cos t), offset Z_TABLE * cos t
    t = math.radians(TILT)
    return m.trim_by_plane((0, -math.sin(t), math.cos(t)), Z_TABLE * math.cos(t))


# ---------------------------------------------------------------------------
# Outer volume
# ---------------------------------------------------------------------------
def smooth_body():
    pts = outline()
    n = len(pts)
    rings = [_ring(pts, Y_FRONT, inset=FRONT_CHAMFER), _ring(pts, Y_FRONT + FRONT_CHAMFER)]
    ys = list(np.linspace(Y_FRONT + FRONT_CHAMFER, BACK_Y0, 4)[1:])
    ts = 1 - (1 - np.linspace(0, 1, N_BACK_RINGS)[1:]) ** 1.6   # denser towards the end of the back
    ys += [BACK_Y0 + BACK_LEN * float(t) for t in ts[:-1]] + [BACK_Y0 + BACK_LEN * 0.9995]
    rings += [_ring(pts, y, back_scale(y)) for y in ys]
    V = np.vstack(rings)
    F = []
    for k in range(len(rings) - 1):
        a0, b0 = k * n, (k + 1) * n
        for i in range(n):
            j = (i + 1) % n
            F += [(a0 + i, b0 + i, b0 + j), (a0 + i, b0 + j, a0 + j)]
    # caps: center of each end
    c0 = len(V); V = np.vstack([V, rings[0].mean(0), rings[-1].mean(0)]); c1 = c0 + 1
    last = (len(rings) - 1) * n
    for i in range(n):
        j = (i + 1) % n
        F.append((c0, i, j))
        F.append((c1, last + j, last + i))
    F = np.array(F, dtype=np.uint32)
    m = Manifold(Mesh(vert_properties=V.astype(np.float32), tri_verts=F))
    if m.volume() < 0 or m.status().name != "NoError":
        F = F[:, ::-1].copy()
        m = Manifold(Mesh(vert_properties=V.astype(np.float32), tri_verts=F))
    assert m.status().name == "NoError", m.status()
    return m


def rock():
    """Bumpy rock where the astronaut sits (flat seat on top, flat front face)."""
    x, y = ASTRO_POS
    zh = ROCK_TOP_Z
    balls = [((x, y, zh - 4.5), 6.5), ((x - 7.0, y + 1.0, zh - 10.0), 7.0), ((x - 2.5, y + 7.0, zh - 8.0), 4.5),
             ((x - 1.5, y - 6.5, zh - 7.5), 4.5), ((x + 1.0, y + 2.0, zh - 11.0), 4.0)]
    # each ball is extended up to the front plane: no surface faces the build plate
    sph = [sphere(c, rr, 48) for c, rr in balls] + [sphere((c[0], Y_FRONT - rr, c[2]), rr, 48) for c, rr in balls]
    r = Manifold.batch_hull(sph)
    r = r.trim_by_plane((0, 0, -1), -zh).trim_by_plane((0, 1, 0), Y_FRONT)
    return r


def back_craters():
    """Carved craters (spherical caps) on the sides and the back."""
    craters = [  # theta (deg), y, radius, depth
        (200, 8, 3.5, 1.0), (165, 18, 4.5, 1.2), (330, 6, 3.0, 0.9), (10, 14, 4.0, 1.1),
        (140, 30, 5.0, 1.3), (100, 36, 3.5, 1.0), (115, 26, 2.5, 0.8), (175, 38, 3.0, 0.9),
        (345, 30, 3.0, 0.9), (75, 42, 2.5, 0.8), (205, 28, 3.0, 0.9), (190, 20, 2.0, 0.7),
    ]
    pts = outline()
    out = []
    for th, y, r, h in craters:
        q, n = surface(math.radians(th), y, pts)
        R = (r * r + h * h) / (2 * h)
        out.append(sphere(q + n * (R - h), R, 96 * SEG // 64))
    return out


def outer_body():
    m = smooth_body()
    if DECOR:
        m = m + rock()
        m = m - union(back_craters())
    return keep_above_table(m)


# ---------------------------------------------------------------------------
# Functional cavities
# ---------------------------------------------------------------------------
def pocket():
    cs = rounded_rect(XC, Z_POCKET / 2, MOD_W + 2 * CLEARANCE, Z_POCKET, POCKET_R)
    cs = cs + CrossSection.square((MOD_W + 2 * CLEARANCE, 3.0), True).translate((XC, 1.5))  # sharp bottom corners (module rests there)
    return extrude_y(cs, MOD_Y0, Y_SPLIT + LIP_LEN + 0.5)


def _notch(gap=0.0):
    """Triangular notches on both sides of the lip (gap > 0: recess in the back cover)."""
    xo = XC + (MOD_W + 2 * CLEARANCE) / 2 + LIP_T          # outer face of the lip, right side
    ym = Y_SPLIT + LIP_LEN - 1.6
    half = 0.9 + gap
    base = xo + (CLEARANCE - 0.01 if gap else -0.01)
    tri = [(base, ym - half), (xo + CLIP_H + gap, ym), (base, ym + half)]
    cs = CrossSection([tri]) if CrossSection([tri]).area() > 0 else CrossSection([tri[::-1]])
    right = cs.extrude(CLIP_Z[1] - CLIP_Z[0] + 2 * gap).translate((0, 0, CLIP_Z[0] - gap))
    left = right.mirror((1, 0, 0)).translate((2 * XC, 0, 0))
    return right + left


def lip():
    """U-shaped lip of the shell, with two clip notches."""
    w = MOD_W + 2 * CLEARANCE
    ext = rounded_rect(XC, Z_POCKET / 2, w + 2 * LIP_T, Z_POCKET + 2 * LIP_T, LIP_R)
    inn = rounded_rect(XC, Z_POCKET / 2, w, Z_POCKET, POCKET_R)
    m = extrude_y(ext - inn, Y_SPLIT, Y_SPLIT + LIP_LEN)
    return m.trim_by_plane((0, 0, -1), -LIP_Z_MAX) + _notch()


def back_groove():
    """Seat of the lip in the back cover: sliding clearance outside, relief inside, notch recesses."""
    w = MOD_W + 2 * CLEARANCE
    ext = rounded_rect(XC, Z_POCKET / 2, w + 2 * (LIP_T + CLEARANCE), Z_POCKET + 2 * (LIP_T + CLEARANCE), LIP_R + CLEARANCE)
    inn = rounded_rect(XC, Z_POCKET / 2, w - 2 * RELIEF, Z_POCKET - 2 * RELIEF, 0.3)
    m = extrude_y(ext - inn, Y_SPLIT - 0.5, Y_SPLIT + LIP_LEN + CLEARANCE)
    return m.trim_by_plane((0, 0, -1), -(LIP_Z_MAX + CLEARANCE)) + _notch(0.1)


def button_groove():
    """Groove in the ceiling of the pocket: push button collars and module button caps.
    Open up to the back of the shell, so the button caps (0.8 mm proud) slide in without
    catching; open, it has no overhanging ceiling when printing. The back cover closes it."""
    x0 = BTN_XS["minus"] - PUSH_COLLAR_D / 2 - 1.2
    x1 = BTN_XS["plus"] + PUSH_COLLAR_D / 2 + 1.2
    y0 = BTN_YA - PUSH_COLLAR_D / 2 - CLEARANCE
    return box(x0, x1, y0, Y_SPLIT + LIP_LEN + 1.0, Z_POCKET - 0.5, Z_GROOVE)


def button_holes():
    out = []
    for x in BTN_XS.values():
        out.append(cyl_z(x, BTN_YA, Z_GROOVE - 0.1, Z_CRATER_FLOOR + 0.1, PUSH_D + 2 * CLEARANCE))
        h = 6.0
        out.append(cyl_z(x, BTN_YA, Z_CRATER_FLOOR, Z_CRATER_FLOOR + h, 2 * BTN_CRATER_R, 2 * (BTN_CRATER_R + h)))
    return out


def usb_channel():
    """Channel open towards the table: angled head below the port, cable going backwards.
    Front of the channel set by PLUG_FRONT, width PLUG_W + margins."""
    y0 = USB_YA - PLUG_FRONT - CLEARANCE
    channel = box(USB_X - CHANNEL_W / 2, USB_X + CHANNEL_W / 2, y0, 80, -60, 0.0)
    # 45 deg chamfer on the front edge, at table level, limited to keep CHIN_WALL in front
    zt = z_table(y0)
    C = max(min(CHANNEL_CHAMFER, y0 - Y_FRONT - FRONT_CHAMFER - CHIN_WALL), 0.0)
    if C <= 0:
        return channel
    tri = CrossSection([[(y0 + 0.01, zt + C), (y0 + 0.01, zt - 6), (y0 - C - 6, zt - 6)]])
    return channel + extrude_x(tri, USB_X - CHANNEL_W / 2, USB_X + CHANNEL_W / 2)


def screen_opening():
    slot = extrude_y(rounded_rect(XC, MOD_H / 2, OPENING, OPENING, OPENING_R), -0.01, SKIN + 0.01)
    a = extrude_y(rounded_rect(XC, MOD_H / 2, OPENING, OPENING, OPENING_R), -0.01, 0.0)
    e = FLARE + 1.0
    b = extrude_y(rounded_rect(XC, MOD_H / 2, OPENING + 2 * e, OPENING + 2 * e, OPENING_R + e), Y_FRONT - 1.01, Y_FRONT - 1.0)
    return slot + Manifold.batch_hull([a, b])


def pin_hole():
    x, y = ASTRO_POS
    zh = ROCK_TOP_Z
    return cyl_z(x, y, zh - PIN_DEPTH, zh + 1, PIN_D, None)


# ---------------------------------------------------------------------------
# Cutters for the multicolor decoration. Each cutter starts outside the surface it colors and
# goes INLAY deep, so the booleans never work on coincident faces.
# ---------------------------------------------------------------------------
def screen_ring():
    ext = OPENING / 2 + FLARE + RING_W
    inn = OPENING / 2 - 0.5
    cs = rounded_rect(XC, MOD_H / 2, 2 * ext, 2 * ext, OPENING_R + FLARE + RING_W) - rounded_rect(XC, MOD_H / 2, 2 * inn, 2 * inn, 0.5)
    return extrude_y(cs, Y_FRONT - 1, Y_FRONT + INLAY)


# Front face: craters lit from the top left (light rim + black shadow),
# a rayed crater and footprints crossing the face up to the astronaut's rock.
FRONT_CRATERS = [(-1.8, 18.0, 2.0), (-2.0, 30.5, 2.4), (15.0, -3.5, 1.9), (31.5, -4.0, 2.6), (39.0, 2.0, 1.6)]
RAY_CRATER = (1.5, -4.0, 3.2)          # x, z, radius
FRONT_STEPS = [(7.0, -9.8), (44.0, -9.8), (48.6, -4.0), (48.6, 41.0)]  # polyline followed by the footprints


def _crater_2d(x, z, r):
    """(white, black): light ring and shadow crescent at the top left."""
    white = CrossSection.circle(r + 0.8, SEG).translate((x, z)) - CrossSection.circle(r, SEG).translate((x, z))
    d = 0.6 * r
    black = CrossSection.circle(r, SEG).translate((x, z)) - CrossSection.circle(r, SEG).translate((x + d * 0.7, z - d * 0.7))
    return white, black


def _rays_2d():
    x, z, r = RAY_CRATER
    out = CrossSection()
    for ang, L in [(200, 5.5), (235, 6.0), (160, 4.5), (275, 4.5), (310, 7.0), (115, 9.0), (90, 6.5), (335, 9.5)]:
        t = math.radians(ang)
        ux, uz = math.cos(t), math.sin(t)
        px, pz = -uz, ux
        a0 = (x + ux * (r + 0.9), z + uz * (r + 0.9))
        pts = [(a0[0] + px * 0.55, a0[1] + pz * 0.55), (a0[0] + ux * L, a0[1] + uz * L), (a0[0] - px * 0.55, a0[1] - pz * 0.55)]
        tri = CrossSection([pts])
        if tri.area() <= 0:
            tri = CrossSection([pts[::-1]])
        out = out + tri.offset(0.2, quality=16)
    return out


def _steps_2d():
    pts = FRONT_STEPS
    segs = [(np.array(pts[i]), np.array(pts[i + 1])) for i in range(len(pts) - 1)]
    out, k, stride, acc = CrossSection(), 0, 5.6, 0.0
    for a, b in segs:
        v = b - a
        L = float(np.linalg.norm(v))
        u = v / L
        p = np.array([-u[1], u[0]])
        t = acc
        while t < L:
            c = a + u * t + p * (1.0 if k % 2 else -1.0)
            ang = math.degrees(math.atan2(u[1], u[0]))
            out = out + sole().rotate(ang).translate(tuple(c))
            k += 1
            t += stride
        acc = t - L
    return out


def front_decor():
    """Cutters of the front face: (white, black)."""
    white, black = CrossSection(), CrossSection()
    for x, z, r in FRONT_CRATERS + [RAY_CRATER]:
        w, b = _crater_2d(x, z, r)
        white, black = white + w, black + b
    white = white + _rays_2d()
    black = (black + _steps_2d()) - white
    return extrude_y(white, Y_FRONT - 1, Y_FRONT + INLAY), extrude_y(black, Y_FRONT - 1, Y_FRONT + INLAY)


def button_symbols():
    """Minus, power and plus symbols above the screen, aligned with the buttons."""
    z = (MOD_H / 2 + OPENING / 2 + FLARE + RING_W + Z_TOP) / 2 - 0.3
    t, L = 0.9, 4.6
    xm, xw, xp = BTN_XS["minus"], BTN_XS["pwr"], BTN_XS["plus"]
    minus = rounded_rect(xm, z, L, t, 0.4)
    plus = rounded_rect(xp, z, L, t, 0.4) + rounded_rect(xp, z, t, L, 0.4)
    R = L / 2
    arc = CrossSection.circle(R, SEG).translate((xw, z)) - CrossSection.circle(R - t, SEG).translate((xw, z))
    arc = arc - CrossSection.square((2.4, R + 1)).translate((xw - 1.2, z))
    stem = rounded_rect(xw, z + 0.9, t, R + 0.6, 0.4)
    return [extrude_y(cs, Y_FRONT - 1, Y_FRONT + INLAY) for cs in (minus, plus, arc + stem)]


def sole():
    """Astronaut boot print (2D): rounded front and heel."""
    front = CrossSection.batch_hull([CrossSection.circle(1.0, 32).translate((-0.2, 0)), CrossSection.circle(1.05, 32).translate((1.4, 0))])
    heel = CrossSection.circle(0.9, 32).translate((-2.1, 0))
    return front + heel


def footprints(body):
    """Footprints climbing the back towards the astronaut: cutters along the normal."""
    pts = outline()
    n = 10
    path = []
    for i in range(n):
        f = i / (n - 1)
        path.append((math.radians(22 + 38 * f), 44.0 - 16.5 * f))
    out = []
    for i, (th, y) in enumerate(path):
        q, nrm = surface(th, y, pts)
        if i + 1 < n:
            q2, _ = surface(*path[i + 1], pts)
        else:
            q0, _ = surface(*path[i - 1], pts)
            q2 = 2 * q - q0
        td = q2 - q
        td = td - nrm * td.dot(nrm)
        td /= np.linalg.norm(td)
        side = np.cross(nrm, td)
        c = q + side * (1.3 if i % 2 else -1.3)
        pr = sole().extrude(2.0 + INLAY)        # w from 0 to 2+INLAY
        R = np.c_[td, side, nrm]
        o = c - nrm * INLAY
        pr = pr.transform(np.c_[R, o])
        shifted = body.translate(tuple(-nrm * INLAY))
        out.append(pr - shifted)
    return out


# ---------------------------------------------------------------------------
# Parts
# ---------------------------------------------------------------------------
def pebble_parts():
    """dict part -> dict color -> Manifold (module frame)."""
    body = outer_body()
    cavities = [pocket(), button_groove(), usb_channel(), screen_opening()] + button_holes()
    if DECOR:
        cavities.append(pin_hole())
    cavities = union(cavities)

    shell = body.trim_by_plane((0, -1, 0), -Y_SPLIT)        # y <= Y_SPLIT
    shell = (shell + (lip() ^ body)) - cavities
    back = body.trim_by_plane((0, 1, 0), Y_SPLIT) - back_groove() - usb_channel()

    res = {"shell": {}, "back": {}}
    if DECOR:
        w_front, b_front = front_decor()
        white = union([screen_ring(), w_front] + button_symbols())
        black = b_front - white
        steps = union(footprints(body))
        res["shell"]["Cool White"] = shell ^ white
        res["shell"]["Black"] = shell ^ black
        res["shell"]["Grey"] = shell - (white + black)
        res["back"]["Black"] = back ^ steps
        res["back"]["Grey"] = back - steps
    else:
        res["shell"]["Grey"] = shell
        res["back"]["Grey"] = back
    return res


def push_button(x):
    z0 = MOD_H + BTN_PROTRUSION
    collar = cyl_z(x, BTN_YA, z0, z0 + PUSH_COLLAR_T, PUSH_COLLAR_D)
    zt = Z_CRATER_FLOOR + PUSH_PROTRUSION
    stem = cyl_z(x, BTN_YA, z0 + PUSH_COLLAR_T - 0.01, zt - 0.4, PUSH_D)
    head = cyl_z(x, BTN_YA, zt - 0.4 - 0.01, zt, PUSH_D, PUSH_D - 0.8)
    return collar + stem + head


def astronaut():
    """Seated astronaut, legs forward (about 20 mm). Local frame: seat z = 0, looking towards -Y.
    Printed sitting on the build plate, no supports. Colors: suit Cool White, visor Yellow,
    helmet rim, backpack, belt, gloves, boots and collar in Grey."""
    def rbox(x0, x1, y0, y1, z0, z1, r, seg=24):
        c = [sphere((x, y, z), r, seg) for x in (x0 + r, x1 - r) for y in (y0 + r, y1 - r) for z in (z0 + r, z1 - r)]
        return Manifold.batch_hull(c)

    hc = (0.0, 0.1, 15.2)          # helmet center
    RH = 4.6
    torso = Manifold.batch_hull([rbox(-3.6, 3.6, -1.9, 2.4, -2, 7.0, 1.6), rbox(-3.2, 3.2, -1.7, 2.2, 6.0, 10.8, 1.4)])
    hips = rbox(-3.5, 3.5, -2.4, 2.4, -2, 3.2, 1.2)
    thighs = [capsule((s * 1.75, 0.0, 1.6), (s * 1.85, -8.2, 1.6), 1.6) for s in (-1, 1)]
    knees = [sphere((s * 1.85, -5.0, 1.75), 1.75, 32) for s in (-1, 1)]
    upper_arms = [capsule((s * 4.0, 0.4, 9.4), (s * 4.5, -0.6, 5.4), 1.3) for s in (-1, 1)]
    forearms = [capsule((s * 4.5, -0.6, 5.4), (s * 4.4, -1.6, 1.6), 1.2) for s in (-1, 1)]
    helmet = sphere(hc, RH, 128)
    suit = union([torso, hips, helmet] + thighs + knees + upper_arms + forearms)

    # solid grey parts (they cross the suit: subtracted as they are)
    boots = [Manifold.batch_hull([rbox(s * 1.9 - 1.6, s * 1.9 + 1.6, -11.6, -8.0, -1, 2.6, 0.7),
                                  rbox(s * 1.9 - 1.4, s * 1.9 + 1.4, -10.0, -7.6, -1, 4.2, 0.8)]) for s in (-1, 1)]
    gloves = [sphere((s * 4.4, -1.7, 1.45), 1.45, 32) for s in (-1, 1)]
    wrists = [Manifold.cylinder(1.4, 1.45, 1.45, 32).translate((s * 4.42, -1.45, 1.7)) for s in (-1, 1)]
    backpack = Manifold.batch_hull([rbox(-3.3, 3.3, 2.0, 5.2, -2, 10.2, 0.9)]) - rbox(-1.9, 1.9, 4.6, 6.0, 2.0, 8.0, 0.4)
    belt = rbox(-3.85, 3.85, -2.25, 2.75, 3.2, 4.4, 1.6)
    collar = Manifold.cylinder(1.4, 3.3, 3.0, 64).translate((0, 0.1, 10.4))
    chest_box = rbox(-1.9, 1.9, -2.6, -1.0, 5.6, 8.6, 0.4)     # chest control box
    grey = union(boots + gloves + wrists + [backpack, belt, collar, chest_box])

    # visor and rim: cutters along -Y, limited by the shrunk helmet
    def ell(rx, rz):
        return extrude_y(CrossSection.circle(1.0, SEG).scale((rx, rz)).translate((0, 15.5)), -12, hc[1])
    visor_c = ell(3.3, 2.6) - sphere(hc, RH - 0.9, 128)
    rim_c = (ell(4.1, 3.4) - ell(3.3, 2.6)) - sphere(hc, RH - 0.6, 128)

    whole = (suit + grey).trim_by_plane((0, 0, 1), 0.0)
    whole = whole - cyl_z(0, 0.4, -1, PIN_DEPTH, PIN_D)
    grey_part = (whole ^ grey) + (whole ^ rim_c)
    yellow = whole ^ visor_c
    white = whole - (grey + rim_c + visor_c)
    grey_part = grey_part - visor_c
    return {"Cool White": white, "Yellow": yellow, "Grey": grey_part}


# Colors (SnapSpeed PLA, reference inventory)
COLORS = {"Grey": "8C9099", "Cool White": "D9DFE5", "Black": "080A0D", "Yellow": "F4C032"}
EXTRUDER = {"Grey": 1, "Cool White": 2, "Black": 3, "Yellow": 4}
PUSH_BUTTON_COLOR = {"minus": "Cool White", "pwr": "Yellow", "plus": "Cool White"}
