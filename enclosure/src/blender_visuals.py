"""
Documentation visuals (Blender Cycles renders) of the lunar pebble, built from pebble.py.
  - hero   : showcase render of the assembled enclosure, with the real screen image
  - steps  : one image per assembly step
  - gif    : assembly animation (exploded view closing up, then the screen turns on)

Dependencies: Python 3.11 + `pip install bpy manifold3d numpy pillow` (bpy = Blender as a module).
Usage: python src/blender_visuals.py <hero|steps|gif|all> [screen_image.png] [output_folder]
       (default: docs/images/now.png of the repository, and enclosure/docs/).
Environment: DRAFT=1 fast low-resolution renders; ONLY_STEPS=step-3-module,... only these steps
(and no print plate image); GIF_FRAMES=0,32,63 only these GIF frames (no GIF assembled).
License CC BY-SA 4.0.
"""
import sys, os, math
import numpy as np
import bpy
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import pebble as pb
import checks

MODE = sys.argv[1] if len(sys.argv) > 1 else "hero"
# real screen image: docs/images/now.png in the repository
SCREEN_PNG = os.path.abspath(sys.argv[2] if len(sys.argv) > 2 else os.path.join(HERE, "..", "..", "docs", "images", "now.png"))
OUT = os.path.abspath(sys.argv[3] if len(sys.argv) > 3 else os.path.join(HERE, "..", "docs"))
os.makedirs(OUT, exist_ok=True)

SCREEN_ACTIVE = 27.72   # active area of the 240 px 1.54" panel (mm), centered on the opening

# ---------------------------------------------------------------------------
# Helpers
# ---------------------------------------------------------------------------
def lin(h):
    c = [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return tuple(((x + 0.055) / 1.055) ** 2.4 if x > 0.04045 else x / 12.92 for x in c) + (1.0,)


def arrays(m):
    me = m.to_mesh()
    return np.asarray(me.vert_properties[:, :3], np.float32), np.asarray(me.tri_verts, np.int32)


def make_object(name, m, mat, parent, smooth=40):
    V, F = arrays(m) if not isinstance(m, tuple) else m
    me = bpy.data.meshes.new(name)
    me.vertices.add(len(V)); me.vertices.foreach_set("co", V.ravel())
    me.loops.add(F.size); me.loops.foreach_set("vertex_index", F.ravel())
    me.polygons.add(len(F))
    me.polygons.foreach_set("loop_start", np.arange(0, F.size, 3, dtype=np.int32))
    me.update(); me.validate()
    if smooth:
        me.shade_smooth()
        me.set_sharp_from_angle(angle=math.radians(smooth))
    ob = bpy.data.objects.new(name, me)
    ob.data.materials.append(mat)
    bpy.context.scene.collection.objects.link(ob)
    ob.parent = parent
    return ob


def pla(name, h, rough=0.42):
    m = bpy.data.materials.new(name); m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = lin(h)
    b.inputs["Roughness"].default_value = rough
    b.inputs["Specular IOR Level"].default_value = 0.45
    return m


def screen_material(img_path):
    m = bpy.data.materials.new("screen"); m.use_nodes = True
    nt = m.node_tree; nt.nodes.clear()
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    tex = nt.nodes.new("ShaderNodeTexImage"); tex.image = bpy.data.images.load(img_path); tex.interpolation = "Cubic"
    em = nt.nodes.new("ShaderNodeEmission"); em.name = "em"; em.inputs["Strength"].default_value = 1.25
    gl = nt.nodes.new("ShaderNodeBsdfPrincipled")
    gl.inputs["Base Color"].default_value = (0.0, 0.0, 0.0, 1); gl.inputs["Roughness"].default_value = 0.15
    gl.inputs["Specular IOR Level"].default_value = 0.12   # coated glass: few reflections washing out the image
    hs = nt.nodes.new("ShaderNodeHueSaturation"); hs.inputs["Saturation"].default_value = 1.2
    add = nt.nodes.new("ShaderNodeAddShader")
    nt.links.new(tex.outputs["Color"], hs.inputs["Color"]); nt.links.new(hs.outputs["Color"], em.inputs["Color"])
    nt.links.new(em.outputs[0], add.inputs[0]); nt.links.new(gl.outputs[0], add.inputs[1])
    nt.links.new(add.outputs[0], out.inputs[0])
    return m


def screen_plane(mat, parent):
    """Textured quad in the plane of the module glass (module frame), image upright seen from the front."""
    s = SCREEN_ACTIVE / 2
    xc, zc, y = pb.XC, pb.MOD_H / 2, pb.MOD_Y0 - 0.02
    me = bpy.data.meshes.new("screen")
    me.from_pydata([(xc - s, y, zc - s), (xc + s, y, zc - s), (xc + s, y, zc + s), (xc - s, y, zc + s)], [], [(0, 3, 2, 1)])
    uv = me.uv_layers.new()
    for li, (u, v) in zip(range(4), [(0, 0), (0, 1), (1, 1), (1, 0)]):
        uv.data[li].uv = (u, v)
    ob = bpy.data.objects.new("screen", me); ob.data.materials.append(mat)
    bpy.context.scene.collection.objects.link(ob); ob.parent = parent
    return ob


def rounded_box(x0, x1, y0, y1, z0, z1, r):
    from manifold3d import Manifold
    c = [pb.sphere((x, y, z), r, 24) for x in (x0 + r, x1 - r) for y in (y0 + r, y1 - r) for z in (z0 + r, z1 - r)]
    return Manifold.batch_hull(c)


# ---------------------------------------------------------------------------
# Scene
# ---------------------------------------------------------------------------
def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 6
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.look = "AgX - Medium High Contrast"
    sc.render.film_transparent = False
    return sc


def world(sc, stars=True):
    w = bpy.data.worlds.new("sky"); sc.world = w; w.use_nodes = True
    nt = w.node_tree; nt.nodes.clear()
    out = nt.nodes.new("ShaderNodeOutputWorld")
    tc = nt.nodes.new("ShaderNodeTexCoord")
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    ramp = nt.nodes.new("ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].position = 0.0; ramp.color_ramp.elements[0].color = lin("101628")
    ramp.color_ramp.elements[1].position = 0.5; ramp.color_ramp.elements[1].color = lin("03040A")
    nt.links.new(tc.outputs["Generated"], sep.inputs[0]); nt.links.new(sep.outputs["Z"], ramp.inputs[0])
    bg = nt.nodes.new("ShaderNodeBackground"); bg.inputs["Strength"].default_value = 1.0
    nt.links.new(ramp.outputs[0], bg.inputs[0])
    if stars:
        vor = nt.nodes.new("ShaderNodeTexVoronoi"); vor.inputs["Scale"].default_value = 260
        nt.links.new(tc.outputs["Generated"], vor.inputs["Vector"])
        lt = nt.nodes.new("ShaderNodeMath"); lt.operation = "LESS_THAN"; lt.inputs[1].default_value = 0.035
        nt.links.new(vor.outputs["Distance"], lt.inputs[0])
        mul = nt.nodes.new("ShaderNodeMath"); mul.operation = "MULTIPLY"
        nt.links.new(lt.outputs[0], mul.inputs[0]); nt.links.new(vor.outputs["Color"], mul.inputs[1])
        mul2 = nt.nodes.new("ShaderNodeMath"); mul2.operation = "MULTIPLY"; mul2.inputs[1].default_value = 3.0
        nt.links.new(mul.outputs[0], mul2.inputs[0])
        add = nt.nodes.new("ShaderNodeMixRGB"); add.blend_type = "ADD"; add.inputs[0].default_value = 1.0
        nt.links.new(ramp.outputs[0], add.inputs[1]); nt.links.new(mul2.outputs[0], add.inputs[2])
        # only camera rays see the stars, lighting stays the gradient
        lp = nt.nodes.new("ShaderNodeLightPath")
        mix = nt.nodes.new("ShaderNodeMixRGB")
        nt.links.new(lp.outputs["Is Camera Ray"], mix.inputs[0])
        nt.links.new(ramp.outputs[0], mix.inputs[1]); nt.links.new(add.outputs[0], mix.inputs[2])
        nt.links.new(mix.outputs[0], bg.inputs[0])
    nt.links.new(bg.outputs[0], out.inputs[0])


def ground(sc, lunar=True, color="2C2D31"):
    """Dark regolith ground fading into black in the distance (meters)."""
    bpy.ops.mesh.primitive_plane_add(size=3.0, location=(0, 0, 0))
    p = bpy.context.object; p.name = "ground"
    m = bpy.data.materials.new("ground"); m.use_nodes = True; nt = m.node_tree
    b = nt.nodes["Principled BSDF"]; b.inputs["Roughness"].default_value = 0.85
    tc = nt.nodes.new("ShaderNodeTexCoord")
    grad = nt.nodes.new("ShaderNodeTexGradient"); grad.gradient_type = "SPHERICAL"
    mp = nt.nodes.new("ShaderNodeMapping"); mp.inputs["Scale"].default_value = (4.0, 4.0, 4.0)
    nt.links.new(tc.outputs["Object"], mp.inputs[0]); nt.links.new(mp.outputs[0], grad.inputs[0])
    ramp = nt.nodes.new("ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].color = lin("05060A"); ramp.color_ramp.elements[1].color = lin(color)
    ramp.color_ramp.elements[1].position = 0.75
    nt.links.new(grad.outputs[0], ramp.inputs[0])
    if lunar:
        noise = nt.nodes.new("ShaderNodeTexNoise"); noise.inputs["Scale"].default_value = 160; noise.inputs["Detail"].default_value = 8
        vor = nt.nodes.new("ShaderNodeTexVoronoi"); vor.inputs["Scale"].default_value = 18
        sm = nt.nodes.new("ShaderNodeMath"); sm.operation = "SMOOTH_MIN"; sm.inputs[1].default_value = 0.18; sm.inputs[2].default_value = 0.12
        nt.links.new(tc.outputs["Object"], vor.inputs["Vector"]); nt.links.new(vor.outputs["Distance"], sm.inputs[0])
        add = nt.nodes.new("ShaderNodeMath"); add.operation = "ADD"
        nt.links.new(sm.outputs[0], add.inputs[0])
        sc2 = nt.nodes.new("ShaderNodeMath"); sc2.operation = "MULTIPLY"; sc2.inputs[1].default_value = 0.15
        nt.links.new(noise.outputs["Fac"], sc2.inputs[0]); nt.links.new(sc2.outputs[0], add.inputs[1])
        bump = nt.nodes.new("ShaderNodeBump"); bump.inputs["Strength"].default_value = 0.35; bump.inputs["Distance"].default_value = 0.002
        nt.links.new(add.outputs[0], bump.inputs["Height"]); nt.links.new(bump.outputs["Normal"], b.inputs["Normal"])
    nt.links.new(ramp.outputs[0], b.inputs["Base Color"])
    p.data.materials.append(m)
    return p


def light(name, loc, target, power, size, color=(1, 1, 1)):
    l = bpy.data.lights.new(name, "AREA"); l.energy = power; l.size = size; l.color = color
    o = bpy.data.objects.new(name, l); bpy.context.scene.collection.objects.link(o)
    o.location = loc
    d = Vector(target) - Vector(loc)
    o.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
    return o


def camera(sc, loc, target, focal=70, dof=None):
    c = bpy.data.cameras.new("cam"); c.lens = focal; c.clip_start = 0.005; c.clip_end = 20
    o = bpy.data.objects.new("cam", c); sc.collection.objects.link(o); sc.camera = o
    o.location = loc
    o.rotation_euler = (Vector(target) - Vector(loc)).to_track_quat("-Z", "Y").to_euler()
    if dof:
        c.dof.use_dof = True; c.dof.focus_distance = (Vector(target) - Vector(loc)).length; c.dof.aperture_fstop = dof
    return o


# ---------------------------------------------------------------------------
# Geometry (module frame, mm) -> Blender objects under a root in meters standing on the table
# ---------------------------------------------------------------------------
COLORS = {k: v for k, v in pb.COLORS.items()}
COLORS["Black"] = "17191D"   # matte black PLA (pure black 080A0D looks like a hole)


def build(sc, mat_screen):
    root = bpy.data.objects.new("root", None); sc.collection.objects.link(root)
    t = math.radians(pb.TILT)
    root.matrix_world = Matrix.Scale(0.001, 4) @ Matrix.Rotation(-t, 4, "X") @ Matrix.Translation((0, 0, -pb.Z_TABLE))
    mats = {c: pla(c, h, 0.5 if c == "Grey" else 0.4) for c, h in COLORS.items()}
    groups = {}

    def group(name):
        e = bpy.data.objects.new(name, None); sc.collection.objects.link(e); e.parent = root
        groups[name] = e
        return e

    group("shell"), group("back")
    for p, d in pb.pebble_parts().items():
        for c, m in d.items():
            make_object(f"{p}_{c}", m, mats[c], groups[p])
    for k, x in pb.BTN_XS.items():
        make_object(f"button_{k}", pb.push_button(x), mats[pb.PUSH_BUTTON_COLOR[k]], group(f"button_{k}"))
    ga = group("astronaut")
    x, y = pb.ASTRO_POS
    for c, m in pb.astronaut().items():
        make_object(f"astro_{c}", m.translate((x, y, pb.ROCK_TOP_Z)), mats[c], ga)
    # 1.75 mm filament pin (7 mm)
    zh = pb.ROCK_TOP_Z
    make_object("pin", pb.cyl_z(x, y, zh - 3.5, zh + 3.5, 1.75), pla("pin", "D9DFE5"), ga)

    # Waveshare module (indicative look: dark case, black glass, button caps, USB-C socket)
    gm = group("module")
    body = rounded_box(0, pb.MOD_W, pb.MOD_Y0, pb.MOD_Y1, 0, pb.MOD_H, 2.0)
    glass = pb.box(2.0, pb.MOD_W - 2.0, pb.MOD_Y0 - 0.001, pb.MOD_Y0 + 0.4, 2.0, pb.MOD_H - 2.0)
    port = pb.box(pb.USB_X - 4.5, pb.USB_X + 4.5, pb.USB_YA - 1.6, pb.USB_YA + 1.6, -0.01, 6)
    make_object("module_body", (body - glass) - port, pla("module", "3A3D44", 0.55), gm)
    make_object("module_glass", glass ^ body, pla("glass", "050608", 0.06), gm)
    make_object("module_caps", checks.button_caps(3.6), pla("caps", "2C2F35"), gm)
    screen_plane(mat_screen, gm)

    # 90 deg angled USB-C cable going backwards (indicative look, inside the envelope of checks.usb_plug)
    gu = group("cable")
    head = rounded_box(pb.USB_X - 6.0, pb.USB_X + 6.0, pb.USB_YA - 5.5, pb.USB_YA + 7.5, -9.5, -2.2, 2.0)
    plug = rounded_box(pb.USB_X - 4.1, pb.USB_X + 4.1, pb.USB_YA - 1.25, pb.USB_YA + 1.25, -2.4, 4.5, 1.2)
    mat_cable = pla("cable", "1E2024", 0.6)
    make_object("cable_head", head, mat_cable, gu)
    make_object("cable_plug", plug, pla("plug", "B8BCC2", 0.25), gu)
    # flat cable lying on the table, going backwards
    zt = pb.Z_TABLE
    c = rounded_box(pb.USB_X - 5.0, pb.USB_X + 5.0, pb.USB_YA + 4, 120, zt + 0.05, zt + 2.6, 1.2)
    c = c.translate((0, 0, -zt)).rotate((pb.TILT, 0, 0)).translate((0, 0, zt))
    make_object("cable_flat", c, mat_cable, gu)
    return root, groups


def lighting(intensity=0.075):
    light("key", (-0.25, -0.30, 0.32), (0, 0.02, 0.03), 55 * intensity, 0.22, (1.0, 0.95, 0.88))
    light("rim", (0.22, 0.28, 0.18), (0, 0.02, 0.04), 70 * intensity, 0.15, (0.55, 0.7, 1.0))
    light("fill", (0.30, -0.25, 0.05), (0, 0.02, 0.03), 12 * intensity, 0.3, (0.8, 0.85, 1.0))
    light("top", (0.0, 0.05, 0.40), (0, 0.02, 0.0), 18 * intensity, 0.25)


def center():
    return Vector((pb.XC / 1000, 0.012, 0.032))


# ---------------------------------------------------------------------------
DRAFT = os.environ.get("DRAFT") == "1"


def render(sc, path, w, h, samples):
    if DRAFT:
        w, h, samples = int(w / 2.5), int(h / 2.5), 12
    sc.render.resolution_x, sc.render.resolution_y = w, h
    sc.render.resolution_percentage = 100
    sc.cycles.samples = samples
    sc.render.filepath = path
    sc.render.image_settings.file_format = "PNG"
    bpy.ops.render.render(write_still=True)
    print("written", path, flush=True)


def base_scene(stars=True):
    sc = reset()
    world(sc, stars)
    ground(sc)
    me = screen_material(SCREEN_PNG)
    root, gr = build(sc, me)
    lighting()
    return sc, root, gr, me


def hero():
    sc, root, gr, _ = base_scene()
    gr["cable"].hide_render = False
    c = center()
    camera(sc, (c.x - 0.16, -0.25, 0.115), (c.x + 0.004, c.y + 0.01, 0.040), focal=70, dof=4.0)
    render(sc, os.path.join(OUT, "hero.png"), 1600, 1200, 192)
    # front, full frame
    for o in sc.objects:
        if o.type == "CAMERA":
            bpy.data.objects.remove(o)
    camera(sc, (c.x, -0.30, 0.045), (c.x, 0.0, 0.033), focal=85, dof=5.6)
    render(sc, os.path.join(OUT, "hero-front.png"), 1200, 1200, 160)


# ---------------------------------------------------------------------------
# Exploded positions (module frame, mm): local offset of each group
# ---------------------------------------------------------------------------
def place(gr, offs):
    for name, e in gr.items():
        d = offs.get(name, (0, 0, 0))
        e.location = Vector(d)


def arrow(name, a, b, root, color="FF8A1F", r=0.9):
    """Arrow from point a to b (module frame, mm)."""
    from manifold3d import Manifold
    a, b = np.array(a, float), np.array(b, float)
    d = b - a; L = np.linalg.norm(d); u = d / L
    shaft = Manifold.cylinder(L - 4 * r, r, r, 32)
    tip = Manifold.cylinder(4 * r, 2.4 * r, 0.0, 32).translate((0, 0, L - 4 * r))
    m = shaft + tip
    z = np.array([0, 0, 1.0])
    v = np.cross(z, u); s = np.linalg.norm(v); c = z @ u
    if s < 1e-9:
        R = np.eye(3) if c > 0 else np.diag([1, -1, -1.0])
    else:
        vx = np.array([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]])
        R = np.eye(3) + vx + vx @ vx * ((1 - c) / s ** 2)
    T = np.c_[R, a]
    m = m.transform(T)
    mat = bpy.data.materials.get("arrow_" + color)
    if mat is None:
        mat = bpy.data.materials.new("arrow_" + color); mat.use_nodes = True
        bb = mat.node_tree.nodes["Principled BSDF"]
        bb.inputs["Base Color"].default_value = lin(color)
        bb.inputs["Emission Color"].default_value = lin(color); bb.inputs["Emission Strength"].default_value = 0.6
    return make_object(name, m, mat, root, smooth=0)


Y_P = pb.BTN_YA
STEPS = {
    # name: (offsets, arrows [(a, b)], camera (position, target) in mm module frame, hidden groups, ground)
    "step-2-buttons": (
        {"button_minus": (0, 34, -3.5), "button_pwr": (0, 34, -3.5), "button_plus": (0, 34, -3.5)},
        [((pb.XC, Y_P + 30, pb.MOD_H - 1), (pb.XC, Y_P + 6, pb.MOD_H - 1))],
        ((105, 165, 115), (23, 22, 38)), ["back", "module", "cable"], True),
    "step-3-module": (
        {"module": (0, 48, 0)},
        [((pb.MOD_W + 6, pb.MOD_Y1 + 46, pb.MOD_H / 2), (pb.MOD_W + 6, pb.MOD_Y1 + 8, pb.MOD_H / 2))],
        ((150, 175, 95), (23, 45, 25)), ["back", "cable"], True),
    "step-4-back": (
        {"back": (0, 40, 0)},
        [((pb.MOD_W + 8, pb.Y_SPLIT + 40, 20), (pb.MOD_W + 8, pb.Y_SPLIT + 8, 20))],
        ((150, 165, 85), (23, 42, 25)), ["cable"], True),
    "step-5-astronaut": (
        {"astronaut": (0, 0, 26)},
        [((pb.ASTRO_POS[0] - 12, pb.ASTRO_POS[1], pb.ROCK_TOP_Z + 30), (pb.ASTRO_POS[0] - 12, pb.ASTRO_POS[1], pb.ROCK_TOP_Z + 8))],
        ((-85, -170, 175), (30, 10, 48)), ["cable"], True),
    "step-6-usb-plug": (
        {"cable": (0, 0, -20)},
        [((pb.USB_X + 13, pb.USB_YA, -32), (pb.USB_X + 13, pb.USB_YA, -12))],
        ((-150, 230, -60), (23, 28, -2)), [], False),
    "step-6-usb": (
        {},
        [],
        ((-190, 250, 120), (23, 30, 14)), [], True),
}


def to_world(root, p):
    return root.matrix_world @ Vector(p)


def steps():
    sc, root, gr, _ = base_scene(stars=False)
    ground_obj = sc.objects["ground"]
    rim = sc.objects["rim"]; rim.data.energy *= 0.3
    sc.view_settings.exposure = -1.2
    only = os.environ.get("ONLY_STEPS")
    for name, (offs, arrows, cam, hidden, with_ground) in STEPS.items():
        if only and name not in only.split(","):
            continue
        place(gr, offs)
        ground_obj.hide_render = not with_ground
        for k, e in gr.items():
            hide = k in hidden
            for o in [e] + list(e.children):
                o.hide_render = hide
        f = [arrow(f"arrow_{name}_{i}", a, b, root) for i, (a, b) in enumerate(arrows)]
        pc, cc = to_world(root, cam[0]), to_world(root, cam[1])
        cobj = camera(sc, pc, cc, focal=55)
        # key light on the camera side, a bit above and to the left
        d = (pc - cc)
        left = d.cross(Vector((0, 0, 1))).normalized()
        lp = cc + d * 1.1 + Vector((0, 0, 0.12)) + left * 0.08
        key = light("key_step", lp, cc, 1.6, 0.25, (1.0, 0.97, 0.92))
        render(sc, os.path.join(OUT, name + ".png"), 1000, 760, 96)
        for o in f + [cobj, key]:
            bpy.data.objects.remove(o)
    place(gr, {})


def build_plate():
    """Step 1: the parts in print orientation, as on the build plate."""
    sc = reset(); world(sc, False)
    # textured PEI plate
    bpy.ops.mesh.primitive_plane_add(size=0.24, location=(0, 0, 0))
    p = bpy.context.object
    m = pla("plate", "2A2622", 0.7)
    nt = m.node_tree; b = nt.nodes["Principled BSDF"]
    nz = nt.nodes.new("ShaderNodeTexNoise"); nz.inputs["Scale"].default_value = 900
    bump = nt.nodes.new("ShaderNodeBump"); bump.inputs["Strength"].default_value = 0.15
    nt.links.new(nz.outputs["Fac"], bump.inputs["Height"]); nt.links.new(bump.outputs["Normal"], b.inputs["Normal"])
    p.data.materials.append(m)
    root = bpy.data.objects.new("root", None); sc.collection.objects.link(root)
    root.scale = (0.001, 0.001, 0.001)
    mats = {c: pla(c, h, 0.5 if c == "Grey" else 0.4) for c, h in COLORS.items()}

    def lay(lst, dx, dy):
        whole = pb.union([m for _, m in lst])
        bb = whole.bounding_box()
        t = (dx - (bb[0] + bb[3]) / 2, dy - (bb[1] + bb[4]) / 2, -bb[2])
        for c, m in lst:
            make_object(f"p_{c}_{dx}", m.translate(t), mats[c], root)

    pp = pb.pebble_parts()
    lay([(c, m.rotate((90, 0, 0))) for c, m in pp["shell"].items()], -38, 10)
    lay([(c, m.rotate((90, 0, 0))) for c, m in pp["back"].items()], 36, 10)
    lay(list(pb.astronaut().items()), -30, -55)
    for i, (k, x) in enumerate(pb.BTN_XS.items()):
        lay([(pb.PUSH_BUTTON_COLOR[k], pb.push_button(x))], 12 + 14 * i, -52)
    light("key", (-0.15, -0.2, 0.3), (0, 0, 0), 3.0, 0.3, (1.0, 0.95, 0.9))
    light("fill", (0.2, -0.1, 0.15), (0, 0, 0), 2.0, 0.3, (0.8, 0.85, 1.0))
    light("rim", (0.1, 0.25, 0.15), (0, 0, 0), 2.5, 0.2, (0.6, 0.7, 1.0))
    sc.view_settings.exposure = -0.8
    camera(sc, (0.0, -0.16, 0.15), (0.0, -0.014, 0.0), focal=50)
    render(sc, os.path.join(OUT, "step-1-print.png"), 1000, 760, 96)


# ---------------------------------------------------------------------------
# GIF: exploded -> assembled, then the screen turns on, rotating camera
# ---------------------------------------------------------------------------
def smoothstep(t):
    t = min(max(t, 0.0), 1.0)
    return t * t * (3 - 2 * t)


def anim_offsets(f, n):
    """f: frame 0..n-1. Order: buttons, module, back, astronaut, cable."""
    T = f / (n - 1)

    def phase(a, b):
        return smoothstep((T - a) / (b - a))
    o = {}
    # buttons: slide into the groove from the back, then go up into their holes
    p1, p2 = phase(0.00, 0.12), phase(0.12, 0.18)
    for k in ("button_minus", "button_pwr", "button_plus"):
        o[k] = (0, 40 * (1 - p1), -3.5 * (1 - p2))
    o["module"] = (0, 70 * (1 - phase(0.18, 0.36)), 0)
    o["back"] = (0, 95 * (1 - phase(0.36, 0.52)), 0)
    o["astronaut"] = (0, 0, 35 * (1 - phase(0.52, 0.64)))
    o["cable"] = (0, 0, -30 * (1 - phase(0.64, 0.76)))
    return o


def gif(n=64, w=640, h=480, samples=16):
    sc, root, gr, mat_screen = base_scene()
    em = mat_screen.node_tree.nodes["em"]
    c = center()
    pivot = bpy.data.objects.new("pivot", None); sc.collection.objects.link(pivot); pivot.location = (c.x, c.y + 0.02, 0.03)
    sc.view_settings.exposure = -0.8
    cam = camera(sc, (c.x + 0.23, 0.27, 0.20), (c.x, c.y + 0.03, 0.042), focal=48)
    # camera in coordinates relative to the pivot
    cam.parent = pivot; cam.location = cam.location - pivot.location
    sc.render.use_persistent_data = True
    sc.cycles.max_bounces = 4
    folder = os.path.join(OUT, "_gif"); os.makedirs(folder, exist_ok=True)
    frames = os.environ.get("GIF_FRAMES")
    for f in (map(int, frames.split(",")) if frames else range(n)):
        T = f / (n - 1)
        place(gr, anim_offsets(f, n))
        # camera: 3/4 back view during assembly, then turns towards the front
        a = smoothstep((T - 0.70) / 0.30)
        pivot.rotation_euler = (0, 0, math.radians(-160 * a))
        cam.data.lens = 48 + 14 * a
        em.inputs["Strength"].default_value = 0.02 + 1.6 * smoothstep((T - 0.85) / 0.12)
        render(sc, os.path.join(folder, f"f{f:03d}.png"), w, h, samples)


def assemble_gif(n=64, path=None):
    """Assembles the frames into a GIF: pause at the start, long pause on the lit screen."""
    from PIL import Image
    folder = os.path.join(OUT, "_gif")
    ims = [Image.open(os.path.join(folder, f"f{f:03d}.png")).convert("RGB") for f in range(n)]
    pal = ims[-1].quantize(colors=255, method=Image.Quantize.MEDIANCUT)
    q = [im.quantize(palette=pal, dither=Image.Dither.FLOYDSTEINBERG) for im in ims]
    durations = [900] + [70] * (n - 2) + [2600]
    q[0].save(path or os.path.join(OUT, "assembly.gif"), save_all=True, append_images=q[1:], duration=durations, loop=0, optimize=True)


if __name__ == "__main__":
    if MODE in ("hero", "all"):
        hero()
    if MODE in ("steps", "all"):
        if not os.environ.get("ONLY_STEPS"):
            build_plate()
        steps()
    if MODE in ("gif", "all"):
        gif()
        assemble_gif()
