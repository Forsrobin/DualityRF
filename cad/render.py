"""Blender 5.3 studio views, using the meshes from models.py.

Pass the intermediate mesh folder, destination and view name after --.
All dimensions are in millimetres. The rig in Layers.blend shares the named
component groups with FreeCAD. Scrub frames 1 to 100 to separate the levels.
"""

import json
import os
import sys
from pathlib import Path
from math import radians, pi, sin, cos
import bpy
from mathutils import Vector

src, dest, mode = sys.argv[sys.argv.index("--") + 1 :][:3]
manifest = json.loads((Path(src) / "scene.json").read_text())
dest = Path(dest)
dest.mkdir(exist_ok=True, parents=True)
base_path = Path(__file__).parent
screen = base_path / "refs" / "screen.png"
views = manifest["views"]
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
sc.unit_settings.system = "METRIC"
sc.unit_settings.scale_length = 0.001
sc.unit_settings.length_unit = "MILLIMETERS"
sc.render.engine = "CYCLES"
sc.cycles.samples = int(os.getenv("SAMPLES", 14))
sc.cycles.use_denoising = True
sc.cycles.max_bounces = 4
sc.render.resolution_percentage = int(os.getenv("PCT", 100))
sc.render.image_settings.file_format = "JPEG"
sc.render.image_settings.quality = 96
sc.render.filepath = str(dest / (mode + ".jpg"))
sc.view_settings.view_transform = "AgX"
sc.view_settings.look = "AgX - Medium High Contrast"
sc.world = bpy.data.worlds.new("Sky")
sc.world.color = (0.43, 0.49, 0.59)
sc.frame_start = 1
sc.frame_end = 100
materials = {}
ACCENT = "c396ff"


def mat(c, printable=False, emit=0):
    c = c.strip("#")
    key = c, printable, emit
    if key in materials:
        return materials[key]
    rgba = [pow(int(c[i : i + 2], 16) / 255, 2.2) for i in [0, 2, 4]] + [1.0]
    m = bpy.data.materials.new(c)
    m.diffuse_color = rgba
    m.use_nodes = True
    tree = m.node_tree
    b = tree.nodes.get("Principled BSDF")
    b.inputs["Base Color"].default_value = rgba
    metal = c.lower() in [
        "dbab45",
        "d49b43",
        "e8ba65",
        "a3afba",
        "bcc5c9",
        "e2a947",
        "9babad",
        "cbd0ce",
        "b2a488",
    ]
    b.inputs["Roughness"].default_value = 0.31 if metal else 0.5
    b.inputs["Metallic"].default_value = 0.72 if metal else 0.08
    if printable:
        tex = tree.nodes.new("ShaderNodeTexCoord")
        noise = tree.nodes.new("ShaderNodeTexNoise")
        noise.inputs["Scale"].default_value = 4.0
        tree.links.new(tex.outputs["Object"], noise.inputs["Vector"])
        bump = tree.nodes.new("ShaderNodeBump")
        bump.inputs["Strength"].default_value = 0.22
        bump.inputs["Distance"].default_value = 0.092
        tree.links.new(noise.outputs["Fac"], bump.inputs["Height"])
        tree.links.new(bump.outputs["Normal"], b.inputs["Normal"])
    if emit:
        glow = tree.nodes.new("ShaderNodeEmission")
        glow.inputs["Color"].default_value = rgba
        glow.inputs["Strength"].default_value = emit
        tree.links.new(glow.outputs[0], tree.nodes.get("Material Output").inputs[0])
    materials[key] = m
    return m


def empty(name, parent=None):
    o = bpy.data.objects.new(name, None)
    sc.collection.objects.link(o)
    o.empty_display_size = 2
    o.parent = parent
    return o


def apply(obj, material, parent=None, bev=0):
    obj.parent = parent
    obj.data.materials.append(material)
    if bev:
        b = obj.modifiers.new("Edges", "BEVEL")
        b.width = bev
        b.segments = 3
        b.use_clamp_overlap = True
        obj.modifiers.new("Normals", "WEIGHTED_NORMAL")
    return obj


def block(pos, dim, c, parent=None, bev=0.1):
    bpy.ops.mesh.primitive_cube_add(size=1, location=pos)
    o = bpy.context.object
    o.dimensions = dim
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    return apply(o, mat(c), parent, bev)


def text3(label, pos, size, ink, parent, rot=(0, 0, 0), align="CENTER", emit=0):
    data = bpy.data.curves.new(label, "FONT")
    data.body = label
    data.size = size
    data.align_x = align
    data.align_y = "CENTER"
    data.space_character = 1.13
    o = bpy.data.objects.new(label, data)
    sc.collection.objects.link(o)
    o.rotation_euler = rot
    o.location = pos
    return apply(o, mat(ink, emit=emit), parent)


def display(parent):
    p = mat("070809")
    tree = p.node_tree
    img = tree.nodes.new("ShaderNodeTexImage")
    img.image = bpy.data.images.load(str(screen), check_existing=True)
    b = tree.nodes.get("Principled BSDF")
    tree.links.new(img.outputs["Color"], b.inputs["Emission Color"])
    b.inputs["Emission Strength"].default_value = 1.45
    b.inputs["Specular IOR Level"].default_value = 0.15
    bpy.ops.mesh.primitive_plane_add(size=1, location=manifest["screen"])
    o = bpy.context.object
    o.name = "Live launcher"
    o.dimensions = (49.2, 73.8, 0)
    apply(o, p, parent)


def cable(parent, stacked=False):
    # Illustration of the incoming USB-C lead with the battery off the deck.
    port = (-20.4, -37, manifest["screen"][2] - 24.65)
    x, y, z = port
    block((x - 8.3, y, z), (16.4, 11.8, 6.6), "222934", parent, 1.56)
    block((x - 17.8, y, z), (4.1, 7.6, 5.6), ACCENT, parent, 0.88)
    curve = bpy.data.curves.new("USB-C lead", "CURVE")
    curve.dimensions = "3D"
    curve.resolution_u = 18
    curve.bevel_depth = 2.15
    curve.bevel_resolution = 5
    path = curve.splines.new("BEZIER")
    pts = [
        (x - 18, y, z),
        (-65, -37, z - 1),
        (-95, -31, z - 11),
        (-135, -18, z - 18),
        (-190, -14, z - 23),
    ]
    if stacked:
        block((10, -76.8, 16.5), (11.8, 16.4, 6.6), "222934", parent, 1.56)
        block((10, -86.3, 16.5), (7.6, 4.1, 5.6), ACCENT, parent, 0.88)
        pts = [
            (x - 18, y, z),
            (-58, -37, z - 2),
            (-66, -52, z - 14),
            (-56, -86, 21),
            (-29, -106, 12),
            (1, -106, 14),
            (10, -97, 16.4),
            (10, -86, 16.5),
        ]
    path.bezier_points.add(len(pts) - 1)
    for pt, xyz in zip(path.bezier_points, pts):
        pt.co = xyz
        pt.handle_left_type = pt.handle_right_type = "AUTO"
    obj = bpy.data.objects.new("Pocket cable", curve)
    sc.collection.objects.link(obj)
    apply(obj, mat("232931"), parent)


meshes = {}


def unit(name, offsets, pos=(0, 0, 0), angle=31, animate=False, hidebolts=False):
    root = empty(name)
    root.rotation_euler.z = radians(angle)
    root.location = pos
    parents = {}
    for group in offsets:
        g = empty(group, root)
        parents[group] = g
        g.location.z = offsets[group]
        if animate:
            g.keyframe_insert(data_path="location", frame=1)
            g.location.z = views["Exploded"][group]
            g.keyframe_insert(data_path="location", frame=100)
    for group, label, col, filename in manifest["items"]:
        if group not in parents:
            continue
        if hidebolts and (label.startswith("M3 x 40") or label == "Washers"):
            continue
        if mode == "Radios" and label == "Board screws":
            continue
        if filename in meshes:
            original = meshes[filename]
            o = original.copy()
            sc.collection.objects.link(o)
            o.parent = parents[group]
            continue
        bpy.ops.wm.stl_import(filepath=str(Path(src) / filename))
        o = bpy.context.object
        o.name = label
        meshes[filename] = o
        printpart = label[:2].isdigit()
        if printpart:
            md = o.modifiers.new("Flat faces", "DECIMATE")
            md.decimate_type = "DISSOLVE"
            md.angle_limit = 0.001
        apply(
            o,
            mat(col, printpart),
            parents[group],
            0.105 if printpart else 0.04 if len(o.data.polygons) < 3500 else 0,
        )
    if "LCD" in parents:
        display(parents["LCD"])
    if "RTL" in parents:
        x, y, z = manifest["rtl"]
        rot = (pi / 2, 0, -pi / 2)
        text3(
            "RTL-SDR BLOG", (x - 6.78, y, z + 1.6), 5.7, "e5e3d8", parents["RTL"], rot
        )
        text3(
            "V3    /    R820T2",
            (x - 6.78, y, z - 5.3),
            2.85,
            "ced1d2",
            parents["RTL"],
            rot,
        )
    if "Battery" in parents:
        text3("NOBIS", (0, 14, 30.82), 9, "abb7bc", parents["Battery"])
        text3(
            "90 W     /     20 000 mAh",
            (0, 3, 30.82),
            2.8,
            "c4cbd0",
            parents["Battery"],
        )
    if "Power" in parents:
        text3("5V  5A", (7, -46, 70.78), 1.38, "ede7d6", parents["Power"])
    return root, parents


def light(loc, energy, size, c, target=36):
    bpy.ops.object.light_add(type="AREA", location=loc)
    o = bpy.context.object
    o.data.energy = energy
    o.data.shape = "DISK"
    o.data.size = size
    o.data.color = c
    o.rotation_euler = (
        (Vector((0, 0, target)) - o.location).to_track_quat("-Z", "Y").to_euler()
    )


def camera(w, h, scale, elev, center):
    sc.render.resolution_x = w
    sc.render.resolution_y = h
    bpy.ops.object.camera_add()
    cam = bpy.context.object
    d = radians(elev)
    cam.location = Vector(center) + Vector((0, -620 * cos(d), 620 * sin(d)))
    cam.rotation_euler = (pi / 2 - d, 0, 0)
    cam.data.type = "ORTHO"
    cam.data.ortho_scale = scale
    cam.data.clip_end = 4000
    sc.camera = cam
    return cam


def lights(target=36):
    light((-190, -210, 420 + target), 2650000, 280, (1.0, 0.86, 0.74), target)
    light((240, 130, 320 + target), 2250000, 175, (0.78, 0.86, 1.0), target)
    light((-190, 140, 200 + target), 990000, 134, (1.0, 0.84, 0.6), target)
    light((-90, -330, 100 + target), 740000, 135, (1.0, 0.96, 0.97), target)


def annotations(cam):
    def note(s, x, y, size, color, emit=1.5):
        obj = text3(s, (x, y, -270), size, color, cam, align="LEFT", emit=emit)
        obj.visible_shadow = False

    def rule(x, y, length, weight, ink):
        bar = block((x + length / 2, y, -270), (length, weight, 0.04), ink, cam, 0)
        bar.data.materials[0] = mat(ink, emit=1.35)
        bar.visible_shadow = False

    note("DUALITY RF", -167, 244, 16, "bf88ff", 2.0)
    note("2.1   /   ASSEMBLY", -44, 244, 7.3, "eaece5")
    rule(-167, 229, 166, 0.55, "7c8c95")
    rows = [
        (191, "03", "Display guard", "Four M3 screws from above", "Vented screen surround"),
        (98, "", "Touch display", "3.5-inch IPS HAT", "Mounts to the Pi GPIO"),
        (
            7,
            "02",
            "Compute deck",
            "RTL-SDR Blog V3 on the left",
            "Pi 5 and Geekworm power board",
        ),
        (
            -89,
            "01",
            "HackRF base",
            "HackRF One on four risers",
            "Supports the entire handheld",
        ),
        (
            -187,
            "04",
            "Optional cradle",
            "NOBIS 90 W power bank",
            "Four M3 screws from below",
        ),
    ]
    for y, num, title, line1, line2 in rows:
        tone = ACCENT if num != "04" else "6fdcc3"
        tag = "PART   " + num if num else "LCD"
        note(tag, -167, y + 19, 7.25, tone, 1.95)
        rule(-116, y + 19, 115, 0.46, "899495")
        rule(-4, y + 19, 3, 3, tone)
        note(title, -167, y + 3, 13.3, "f6f0dc", 1.65)
        note(line1, -167, y - 13, 7.4, "dfe8ec")
        note(line2, -167, y - 24, 7.4, "dfe8ec")
    rule(-167, -241, 328, 0.55, "7c8c95")
    note("POCKET     50.4 mm", -167, -249, 7, ACCENT)
    note("STACKED     82.0 mm", -10, -249, 7, "75dec4")


if mode == "Guide":
    root, groups = unit("Assembly", views["Exploded"], (80, 0, 2.2), 32)
    cam = camera(1880, 2710, 544, 26, (0, 0, 223))
    lights(157)
    light((-265, -72, 91), 1130000, 230, (0.86, 0.91, 1.0), 98)
    annotations(cam)
elif mode == "Preview":
    root, groups = unit("Pocket", views["Pocket"], (-80, -5, 0.08), 32)
    cable(groups["Power"])
    root, groups = unit("Stacked", views["Stacked"], (80, 8, 2.24), 32)
    cable(groups["Power"], True)
    camera(2100, 1210, 366, 32, (3, 0, 37))
    lights()
elif mode == "Stylus":
    # Right edge facing the camera. The NTR-004 is partway out of its sleeve.
    root, groups = unit(
        "Stylus", dict.fromkeys(["Deck", "Pi", "RTL", "Power", "Pen"], -49.6),
        (0, 0, 0.1), -32,
    )
    groups["Pen"].location.x = 57
    camera(1740, 1130, 210, 32, (0, -2, 20))
    lights()
elif mode == "Layers":
    unit("01  Short chassis", {"Base": -31.6, "HackRF": -31.6}, (-170, 0, 0.1), 15)
    unit(
        "02  Compute",
        dict.fromkeys(["Deck", "Pi", "RTL", "Power"], -49.6),
        (-55, 0, 0.1),
        15,
    )
    unit("03  Screen", {"Guard": -59.7, "LCD": -59.7}, (58, 0, 0.1), 15, hidebolts=True)
    unit(
        "04  Battery",
        dict.fromkeys(["Cradle", "Battery"], 0),
        (170, 0, 0.1),
        15,
        hidebolts=True,
    )
    camera(2880, 1200, 492, 57, (0, 0, 12))
    lights()
elif mode == "Radios":
    unit("HackRF", {"HackRF": -manifest["seat"] + 3.1}, (-32, 0, 0), 17)
    root, groups = unit("V3", {"RTL": 0}, (60, 0, 0), 17)
    rtl = groups["RTL"]
    rtl.rotation_euler.y = pi / 2
    rtl.location = (
        -manifest["rtl"][2],
        -manifest["rtl"][1],
        -manifest["rtl"][0] - 58.4 + 6.85,
    )
    camera(1720, 1520, 191, 57, (0, 0, 7))
    lights()
elif mode == "Exploded":
    root, groups = unit("DualityRF V2.1", views["Stacked"], (0, 0, 2.2), 32, True)
    cam = camera(1170, 2370, 547, 26, (0, 0, 223))
    # Keep a close view in the folded position.
    cam.keyframe_insert(data_path="location", frame=100)
    cam.data.keyframe_insert(data_path="ortho_scale", frame=100)
    cam.location.z -= 179
    cam.data.ortho_scale = 360
    cam.keyframe_insert(data_path="location", frame=1)
    cam.data.keyframe_insert(data_path="ortho_scale", frame=1)
    lights(157)
    light((-265, -72, 91), 1130000, 230, (0.86, 0.91, 1.0), 98)
    sc.frame_set(100)
    # Store a fully portable scene, including the embedded screen texture.
    for area in bpy.context.screen.areas:
        if area.type == "VIEW_3D":
            area.spaces.active.region_3d.view_perspective = "CAMERA"
            area.spaces.active.overlay.show_overlays = False
            area.spaces.active.shading.color_type = "MATERIAL"
    bpy.ops.object.select_all(action="DESELECT")
else:
    raise ValueError(mode)

block((0, 0, -1.03), (4400, 4400, 2), "303740", None, 0).name = "Studio floor"
if mode == "Exploded" and os.getenv("PACK"):
    bpy.ops.file.pack_all()
    bpy.ops.wm.save_as_mainfile(filepath=str(dest / "Layers.blend"), compress=True)
bpy.ops.render.render(write_still=True)
