"""
Generates every deliverable from pebble.py, after the checks of checks.py:
  step/    assembly (separate parts and colors)
  3mf/     Snapmaker U1 multicolor plate (Orca/Bambu format)
  stl/     single-color STL per part, in print orientation (+ plain variant)
  renders/ check renders (ignored by git)
Usage: python src/export.py [output_folder]
The default output folder is enclosure/ itself: the committed files are overwritten.
License CC BY-SA 4.0.
"""
import sys, os, zipfile, json
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import pebble as pb
import render
import checks

VERSION = pb.VERSION
OUT = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, ".."))
DENSITY = 1.23  # g/cm3, SnapSpeed PLA


# ---------------------------------------------------------------------------
def arrays(m):
    me = m.to_mesh()
    return np.asarray(me.vert_properties[:, :3], float), np.asarray(me.tri_verts, np.int64)


def flat(m):
    """Puts the part on z = 0."""
    b = m.bounding_box()
    return m.translate((0, 0, -b[2]))


def print_orientation(name, m):
    """Shell and back: rotated 90 deg about X, so Y of the frame becomes Z. The shell then rests on
    its front face (y = Y_FRONT), the back on its split plane (y = Y_SPLIT), domed back up.
    Other parts are already modeled in print orientation."""
    if name in ("shell", "back"):
        return m.rotate((90, 0, 0))
    return m


def write_stl(path, m):
    V, F = arrays(m)
    T = V[F]
    N = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0])
    N /= np.maximum(np.linalg.norm(N, axis=1)[:, None], 1e-12)
    dt = np.dtype([("n", "<f4", 3), ("v", "<f4", (3, 3)), ("a", "<u2")])
    arr = np.zeros(len(F), dt)
    arr["n"] = N
    arr["v"] = T
    with open(path, "wb") as f:
        f.write(b"MyAstroDisplay lunar pebble".ljust(80, b" "))
        f.write(np.uint32(len(F)).tobytes())
        f.write(arr.tobytes())


# ---------------------------------------------------------------------------
# 3MF (native Orca/Bambu format)
# ---------------------------------------------------------------------------

def _mesh_xml(V, F):
    v = "\n".join(f'<vertex x="{x:.6f}" y="{y:.6f}" z="{z:.6f}"/>' for x, y, z in V)
    t = "\n".join(f'<triangle v1="{a}" v2="{b}" v3="{c}"/>' for a, b, c in F)
    return f"<mesh><vertices>\n{v}\n</vertices><triangles>\n{t}\n</triangles></mesh>"


def write_3mf(objects, title, path, colors=None):
    """objects: [(object_name, [(part_name, manifold, extruder)], (dx, dy))]; parts already flat."""
    res, items, cfg_objs, insts, oid = [], [], [], [], 1
    for name, parts, (dx, dy) in objects:
        comp, cfg_parts = [], []
        arrs = [(pn, *arrays(m), e) for pn, m, e in parts]
        lo = np.min([V.min(0) for _, V, _, _ in arrs], axis=0)
        hi = np.max([V.max(0) for _, V, _, _ in arrs], axis=0)
        for pn, V, F, e in arrs:
            res.append(f'<object id="{oid}" type="model">{_mesh_xml(V, F)}</object>')
            comp.append(f'<component objectid="{oid}" transform="1 0 0 0 1 0 0 0 1 0 0 0"/>')
            cfg_parts.append(f'''    <part id="{oid}" subtype="normal_part">
      <metadata key="name" value="{pn}"/>
      <metadata key="extruder" value="{e}"/>
      <metadata key="matrix" value="1 0 0 0 0 1 0 0 0 0 1 0 0 0 0 1"/>
    </part>''')
            oid += 1
        res.append(f'<object id="{oid}" type="model"><components>{"".join(comp)}</components></object>')
        tx = dx - (lo[0] + hi[0]) / 2
        ty = dy - (lo[1] + hi[1]) / 2
        tz = -lo[2]
        items.append(f'<item objectid="{oid}" transform="1 0 0 0 1 0 0 0 1 {tx:.4f} {ty:.4f} {tz:.4f}" printable="1"/>')
        cfg_objs.append(f'''  <object id="{oid}">
    <metadata key="name" value="{name}"/>
    <metadata key="extruder" value="{parts[0][2]}"/>
{chr(10).join(cfg_parts)}
  </object>''')
        insts.append(f'''    <model_instance>
      <metadata key="object_id" value="{oid}"/>
      <metadata key="instance_id" value="0"/>
    </model_instance>''')
        oid += 1
    model = f'''<?xml version="1.0" encoding="UTF-8"?>
<model unit="millimeter" xml:lang="en-US" xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02" xmlns:BambuStudio="http://schemas.bambulab.com/package/2021">
<metadata name="Application">BambuStudio-01.10.00.00</metadata>
<metadata name="BambuStudio:3mfVersion">1</metadata>
<metadata name="Title">{title}</metadata>
<resources>
{chr(10).join(res)}
</resources>
<build>
{chr(10).join(items)}
</build>
</model>'''
    cfg = f'''<?xml version="1.0" encoding="UTF-8"?>
<config>
{chr(10).join(cfg_objs)}
  <plate>
    <metadata key="plater_id" value="1"/>
    <metadata key="plater_name" value=""/>
    <metadata key="locked" value="false"/>
{chr(10).join(insts)}
  </plate>
</config>'''
    ct = '''<?xml version="1.0" encoding="UTF-8"?>
<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">
 <Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>
 <Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/>
 <Default Extension="config" ContentType="text/xml"/>
</Types>'''
    rels = '''<?xml version="1.0" encoding="UTF-8"?>
<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">
 <Relationship Target="/3D/3dmodel.model" Id="rel-1" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/>
</Relationships>'''
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("[Content_Types].xml", ct)
        z.writestr("_rels/.rels", rels)
        z.writestr("3D/3dmodel.model", model)
        z.writestr("Metadata/model_settings.config", cfg)
        if colors:
            # filament colors 1..4 for the Orca preview (otherwise the slicer default colors)
            z.writestr("Metadata/project_settings.config", json.dumps({
                "filament_colour": ["#" + h for h in colors],
                "filament_type": ["PLA"] * len(colors),
            }, indent=4))


# ---------------------------------------------------------------------------
# STEP (polyhedral solids sewn by OpenCascade)
# ---------------------------------------------------------------------------
def occ_solid(m):
    from OCP.BRepBuilderAPI import BRepBuilderAPI_MakePolygon, BRepBuilderAPI_MakeFace, BRepBuilderAPI_Sewing, BRepBuilderAPI_MakeSolid
    from OCP.gp import gp_Pnt
    from OCP.TopoDS import TopoDS
    from OCP.ShapeFix import ShapeFix_Solid
    V, F = arrays(m)
    sew = BRepBuilderAPI_Sewing(1e-4)
    P = [gp_Pnt(*map(float, v)) for v in V]
    for a, b, c in F:
        poly = BRepBuilderAPI_MakePolygon(P[a], P[b], P[c], True)
        f = BRepBuilderAPI_MakeFace(poly.Wire(), True)
        if f.IsDone():
            sew.Add(f.Face())
    sew.Perform()
    sh = sew.SewedShape()
    from OCP.TopExp import TopExp_Explorer
    from OCP.TopAbs import TopAbs_SHELL
    ex = TopExp_Explorer(sh, TopAbs_SHELL)
    ms = BRepBuilderAPI_MakeSolid()
    while ex.More():
        ms.Add(TopoDS.Shell_s(ex.Current()))
        ex.Next()
    fix = ShapeFix_Solid(ms.Solid())
    fix.Perform()
    from OCP.ShapeUpgrade import ShapeUpgrade_UnifySameDomain
    u = ShapeUpgrade_UnifySameDomain(fix.Solid(), True, True, False)   # merges coplanar facets
    u.Build()
    return u.Shape()


def write_step(colored_parts, path):
    import cadquery as cq
    asm = cq.Assembly(name="MyAstroDisplay_pebble_" + VERSION)
    for name, col, m in colored_parts:
        h = pb.COLORS[col]
        c = cq.Color(int(h[0:2], 16) / 255, int(h[2:4], 16) / 255, int(h[4:6], 16) / 255)
        asm.add(cq.Shape(occ_solid(m)), name=f"{name}_{col.replace(' ', '')}", color=c)
    asm.save(path, "STEP")


# ---------------------------------------------------------------------------
def all_colored_parts():
    """All parts in assembled position: [(part, color, manifold)]."""
    out = []
    for p, d in pb.pebble_parts().items():
        for c, m in d.items():
            out.append((p, c, m))
    for k, x in pb.BTN_XS.items():
        out.append((f"button_{k}", pb.PUSH_BUTTON_COLOR[k], pb.push_button(x)))
    if pb.DECOR:
        x, y = pb.ASTRO_POS
        for c, m in pb.astronaut().items():
            out.append(("astronaut", c, m.translate((x, y, pb.ROCK_TOP_Z))))
    return out


def on_table(m):
    """Position standing on the table (tilted back by TILT)."""
    t = pb.TILT
    return m.translate((0, 0, -pb.Z_TABLE)).rotate((-t, 0, 0))


def renders(pc, sheet_path, section_path):
    L = [(*arrays(on_table(m)), pb.COLORS[c]) for _, c, m in pc]
    screen = pb.box(0.5, 45.5, pb.MOD_Y0, pb.MOD_Y0 + 0.5, 0.5, 45.5)
    L.append((*arrays(on_table(screen)), "05070A"))
    v = [render.view(L, (0, 1, 0)), render.view(L, (-0.6, 1, -0.45)), render.view(L, (-1, 0, 0)), render.view(L, (0.7, -1, -0.6))]
    render.sheet(v, ["front", "3/4 front", "side (standing, tilted by %g deg)" % pb.TILT, "3/4 back"], sheet_path,
                  f"MyAstroDisplay: lunar pebble {VERSION}")
    # section at x = 23 (PWR and USB-C) with module, button caps and angled plug
    f, c = checks.usb_plug()
    extra = [(checks.module(), "2B3A55"), (checks.button_caps(), "E05050"), (f, "3070D0"), (c.trim_by_plane((0, -1, 0), -checks.CABLE_CHECK_Y), "3070D0")]
    cut = lambda m: m.trim_by_plane((-1, 0, 0), -pb.XC)
    L2 = [(*arrays(on_table(cut(m))), pb.COLORS[col]) for _, col, m in pc]
    L2 += [(*arrays(on_table(cut(m))), h) for m, h in extra]
    L2 = [x for x in L2 if len(x[1])]
    vc = render.view(L2, (-1, 0, 0))
    vc2 = render.view(L2, (-0.8, 0.35, -0.35))
    render.sheet([vc, vc2], ["middle section (PWR, USB-C)", "section, 3/4 view"], section_path,
                  "Module (navy), button caps (red), angled USB-C plug (blue)")


def main():
    for d in ("step", "3mf", "stl", "renders"):
        os.makedirs(os.path.join(OUT, d), exist_ok=True)
    print("Checks...")
    peb_parts = pb.pebble_parts()
    buttons = {k: pb.push_button(x) for k, x in pb.BTN_XS.items()}
    x, y = pb.ASTRO_POS
    astro_placed = pb.union(list(pb.astronaut().values())).translate((x, y, pb.ROCK_TOP_Z))
    if not checks.run_checks(peb_parts, buttons, astro_placed):
        sys.exit("checks failed: nothing written")

    ad = pb.astronaut()
    au = pb.union(list(ad.values()))
    if abs(au.volume() - sum(m.volume() for m in ad.values())) >= 0.05:
        sys.exit("astronaut: colors not complementary")
    if not all(x.volume() >= 0.05 for m in ad.values() for x in m.decompose()):
        sys.exit("astronaut: slivers")

    pc = all_colored_parts()
    base = f"myastrodisplay-pebble-{VERSION}"

    # --- masses
    print("\nMax mass (solid part) per color:")
    for col in pb.COLORS:
        v = sum(m.volume() for _, c, m in pc if c == col)
        print(f"  extruder {pb.EXTRUDER[col]} {col:11s} {v / 1000 * DENSITY:6.1f} g")

    # --- multicolor 3MF: the whole plate, in print orientation
    groups = {}
    for p, c, m in pc:
        groups.setdefault(p, []).append((c, m))
    pos = {"shell": (95, 165), "back": (170, 165), "astronaut": (95, 95),
           "button_minus": (140, 95), "button_pwr": (155, 95), "button_plus": (170, 95)}
    objects = []
    for p, lst in groups.items():
        parts = []
        for c, m in lst:
            m2 = print_orientation(p, m)
            if p == "astronaut":
                m2 = m2.translate((-x, -y, -pb.ROCK_TOP_Z))
            parts.append((f"{p}_{c.replace(' ', '')}", m2, pb.EXTRUDER[c]))
        objects.append((p, parts, pos[p]))
    order = sorted(pb.EXTRUDER, key=pb.EXTRUDER.get)
    write_3mf(objects, base, os.path.join(OUT, "3mf", base + "-multicolor-U1.3mf"), [pb.COLORS[c] for c in order])

    # --- single-color STL (light relief: inlays recessed by INLAY)
    for p, lst in groups.items():
        if p == "astronaut":
            # suit + grey parts; only the visor stays recessed (0.9 mm) for painting
            d = dict(lst)
            m = (d["Cool White"] + d["Grey"]).translate((-x, -y, -pb.ROCK_TOP_Z))
        elif p in ("shell", "back"):
            m = print_orientation(p, dict(lst)["Grey"])
        else:
            m = lst[0][1]
        write_stl(os.path.join(OUT, "stl", f"{base}-{p}.stl"), flat(m))

    # --- STEP assembly
    print("STEP...")
    # lighter faceted STEP (same source, lower resolution), then zipped
    saved = pb.SEG, pb.N_OUTLINE, pb.N_BACK_RINGS
    pb.SEG, pb.N_OUTLINE, pb.N_BACK_RINGS = 32, 96, 18
    try:
        st = os.path.join(OUT, "step", base + ".step")
        write_step(all_colored_parts(), st)
        with zipfile.ZipFile(st + ".zip", "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
            z.write(st, os.path.basename(st))
        os.remove(st)
    finally:
        pb.SEG, pb.N_OUTLINE, pb.N_BACK_RINGS = saved

    # --- renders
    print("Renders...")
    renders(pc, os.path.join(OUT, "renders", base + "-views.png"), os.path.join(OUT, "renders", base + "-section.png"))
    L_astro = [(*arrays(m), pb.COLORS[c]) for c, m in ad.items()]
    render.sheet([render.view(L_astro, (0, 1, 0)), render.view(L_astro, (-0.7, 1, -0.35)), render.view(L_astro, (-1, 0, 0)), render.view(L_astro, (0.6, -1, -0.4))],
                  ["front", "3/4", "side", "back"], os.path.join(OUT, "renders", base + "-astronaut.png"), "Astronaut (about 20 mm)")

    # --- plain variant: smooth pebble, no decoration, no astronaut
    print("Plain variant...")
    pb.DECOR = False
    try:
        plain = pb.pebble_parts()
        if not checks.run_checks(plain, buttons, None):
            sys.exit("plain variant: checks failed")
    finally:
        pb.DECOR = True
    for p, d in plain.items():
        write_stl(os.path.join(OUT, "stl", f"{base}-plain-{p}.stl"), flat(print_orientation(p, d["Grey"])))
    plain_parts = [(p, "Grey", d["Grey"]) for p, d in plain.items()] + [(f"button_{k}", "Grey", m) for k, m in buttons.items()]
    L = [(*arrays(on_table(m)), pb.COLORS[c]) for _, c, m in plain_parts]
    render.sheet([render.view(L, (0, 1, 0)), render.view(L, (-0.6, 1, -0.45)), render.view(L, (0.7, -1, -0.6))],
                  ["front", "3/4 front", "3/4 back"], os.path.join(OUT, "renders", base + "-plain.png"),
                  "Plain variant (no decoration)")
    print("Done:", OUT)


if __name__ == "__main__":
    main()
