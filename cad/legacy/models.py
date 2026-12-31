"""Generate populated FreeCAD views and engineering references.

Run build_views.FCMacro in FreeCAD for colors. Plain Python with FreeCAD on
PYTHONPATH can also emit the reference meshes for render.py and run fit checks.
"""

import sys
import frame as f
from layout import view_x, view_y, view_w, view_l, sd_x, sd_tail, sd_travel
import electronics as e
import MeshPart
from pathlib import Path
import json

LABELS = {
    "Base": "01   HackRF base",
    "HackRF": "02   HackRF One",
    "Deck": "03   Compute deck",
    "RTL": "04   RTL-SDR Blog V3",
    "Pi": "05   Raspberry Pi 5",
    "Power": "06   Geekworm PD module",
    "LCD": "07   Touch display",
    "Guard": "08   Display guard",
    "Cradle": "09   Optional cradle",
    "Battery": "10   NOBIS 90 W",
    "Elbow": "11   RTL SMA elbow",
    "Upper": "12   HackRF antenna",
    "Side": "13   RTL antenna",
}
FRAME = ("Base", "Deck", "Guard", "Cradle")
PURPLE = "#8141c9"
BLACK = "#191b20"
FILAMENT = {"Base": PURPLE, "Deck": BLACK, "Guard": PURPLE, "Cradle": PURPLE}
BATTERY = ("Cradle", "Battery")
VIEWS = {
    "Pocket": dict.fromkeys([k for k in LABELS if k not in BATTERY], -f.radio_z),
    "Stacked": dict.fromkeys(LABELS, 0),
    "Exploded": {
        "Cradle": 0,
        "Battery": 0,
        "Base": 82,
        "HackRF": 82,
        "Upper": 82,
        "Elbow": 164,
        "Side": 164,
        "Deck": 164,
        "RTL": 164,
        "Pi": 164,
        "Power": 164,
        "LCD": 241,
        "Guard": 367,
    },
}


def move(shape, z):
    s = shape.copy()
    s.translate(f.V(0, 0, z))
    return s


def parts(printables):
    import hackrf

    items = {key: [] for key in LABELS}
    for key, (name, sh) in zip(FRAME, printables.items()):
        items[key].append((name, FILAMENT[key], sh))
    for title, fn in [
        ("RTL", e.rtl_v3),
        ("Pi", e.pi5),
        ("Power", e.geekworm),
        ("LCD", e.lcd),
        ("Battery", e.battery),
    ]:
        items[title].extend(fn())
    items["HackRF"] = [
        (label, col, move(shape, f.radio_seat)) for label, col, shape in hackrf.parts()
    ]
    items["Elbow"] = list(e.sma_elbow())
    items["Upper"] = list(e.antenna(True))
    items["Side"] = list(e.antenna(False))
    for key, name, col, shape in e.fittings():
        items[key].append((name, col, shape))
    return items


def verify(items, printables):
    # Intersect *detailed* electronics against each print, and different devices
    # against each other. The cylinder/plug envelopes in frame.validate are
    # separately checked because they intersect their own mating connectors.
    # Cache BRep bounds once. A detailed board can have hundreds of solids.
    geometries = {
        id(o): (o.BoundBox, [(s, s.BoundBox) for s in o.Solids])
        for rows in items.values()
        for _, _, o in rows
    }

    def check(label, shape, othername, other):
        box1, solids1 = geometries[id(shape)]
        box2, solids2 = geometries[id(other)]
        if not box1.intersect(box2):
            return
        for sa, a in solids1:
            if not a.intersect(box2):
                continue
            for sb, b in solids2:
                if not a.intersect(b):
                    continue
                if any(
                    min(getattr(a, c + "Max"), getattr(b, c + "Max"))
                    - max(getattr(a, c + "Min"), getattr(b, c + "Min"))
                    < 1e-6
                    for c in "XYZ"
                ):
                    continue
                volume = abs(sa.common(sb).Volume)
                if volume > 1e-5:
                    raise ValueError(f"{label} vs {othername}: {volume:.3f} mm3")

    for key, rows in items.items():
        for label, col, shape in rows:
            assert shape.isValid() and len(shape.Solids), (key, label)
            if label in printables:
                continue
            for name, printed in printables.items():
                check(key + " " + label, shape, name, printed)
            for other in items:
                if key >= other:
                    continue
                for ol, oc, osh in items[other]:
                    if ol not in printables:
                        check(key + " " + label, shape, other + " " + ol, osh)
        print("Checked", key, len(rows), flush=True)


def meshes(out, items):
    # The stylus, folded antenna poses and test pieces are viewer references.
    scene = {
        **items,
        "Pen": [("Measured stylus", "#c396ff", f.pen_reference())],
        "UpperBent": list(e.antenna(True, True)),
        "SideBent": list(e.antenna(False, True)),
        "Tests": [
            ("Bore gauge", BLACK, f.pen_gauge()),
            ("Clip test", BLACK, f.clip_gauge()),
        ],
        "LightClip": [("Light clip", BLACK, f.clip_gauge(f.light_grip))],
    }
    data = tessellate(out, scene)
    (out / "scene.json").write_text(
        json.dumps(
            {
                "items": data,
                "views": VIEWS,
                "screen": [view_x, view_y, f.glass_z + 0.02],
                "active_size": [view_w, view_l],
                "grip": [f.pen_x, f.pen_mouth + f.pen_recess / 2, f.pen_z],
                "clip_gaps": [f.light_grip, f.pen_grip],
                "rtl": [f.rtl_x, f.rtl_y, f.tray_z + 13.5],
                "card": [sd_x, sd_tail, f.sd_z],
                "card_travel": sd_travel,
                "base": f.radio_z,
                "seat": f.radio_seat,
                "height": f.height,
            },
            indent=1,
        )
    )


def tessellate(out, scene):
    """Render references only, separate from the printable STL directory."""
    out.mkdir(exist_ok=True, parents=True)
    data = []
    for group, rows in scene.items():
        for i, (name, col, shape) in enumerate(rows):
            filename = f"{group}{i:02}.stl"
            mesh = MeshPart.meshFromShape(
                Shape=shape,
                LinearDeflection=0.052,
                AngularDeflection=0.25,
                Relative=False,
            )
            mesh.write(str(out / filename))
            data.append([group, name, col, filename])
    return data


def populate(doc, items, offsets, labels=LABELS):
    for key in offsets:
        group = doc.addObject("App::DocumentObjectGroup", key + "Group")
        group.Label = labels[key]
        for name, color, shape in items[key]:
            obj = doc.addObject("Part::Feature", key + "Part")
            group.addObject(obj)
            obj.Label = name
            obj.Shape = move(shape, offsets[key])
            obj.ViewObject.DisplayMode = "Shaded"
            obj.ViewObject.ShapeColor = tuple(
                n / 255 for n in bytes.fromhex(color.lstrip("#"))
            )
    doc.recompute()


def clean_step(path):
    # OpenCascade adds padding at line ends. Keep the text exports diffable.
    path.write_bytes(
        b"".join(line.rstrip() + b"\n" for line in path.read_bytes().splitlines())
    )


def export_views(out):
    import FreeCADGui as Gui
    import ImportGui

    App = f.App
    out.mkdir(parents=True, exist_ok=True)
    printables = f.frame(f.rtl_preload)
    items = parts(printables)
    for title, offsets in VIEWS.items():
        doc = App.newDocument(title)
        populate(doc, items, offsets)
        view = Gui.activeDocument().activeView()
        # Choose a front-left perspective that shows the upright receiver.
        view.setCameraOrientation(
            App.Rotation(f.V(0, 0, 1), -33).multiply(
                App.Rotation(f.V(1, 0, 0), 58 if title == "Exploded" else 48)
            )
        )
        view.fitAll()
        doc.saveAs(str(out / (title + ".FCStd")))
        print("Saved", title, len(doc.Objects), flush=True)
        App.closeDocument(doc.Name)
    for title, key in [("HackRF_One", "HackRF"), ("RTL_SDR_Blog_V3", "RTL")]:
        doc = App.newDocument(title)
        z = -f.radio_seat if key == "HackRF" else -f.tray_z
        subset = {
            key: [
                (name, col, sh)
                for name, col, sh in items[key]
                if name != "Board screws"
            ]
        }
        populate(doc, subset, {key: z})
        ImportGui.export(
            [o for o in doc.Objects if o.TypeId == "Part::Feature"],
            str(out / (title + ".step")),
        )
        clean_step(out / (title + ".step"))
        App.closeDocument(doc.Name)
    # Frame-only STEP exports have no receiver. Export the relaxed clips,
    # exactly as printed. Populated documents above show the seated position.
    items["Deck"][0] = ("02_Deck_V3", BLACK, f.compute_deck())
    for title in ["Stacked", "Pocket"]:
        doc = App.newDocument(title + "Frame")
        subset = {key: items[key][:1] for key in FRAME if key in VIEWS[title]}
        populate(doc, subset, {key: VIEWS[title][key] for key in subset})
        ImportGui.export(
            [o for o in doc.Objects if o.TypeId == "Part::Feature"],
            str(out / (title + "_frame.step")),
        )
        clean_step(out / (title + "_frame.step"))
        App.closeDocument(doc.Name)


if __name__ == "__main__":
    printables = f.frame(f.rtl_preload)
    items = parts(printables)
    verify(items, printables)
    verify(
        {
            **items,
            "Upper": list(e.antenna(True, True)),
            "Side": list(e.antenna(False, True)),
        },
        printables,
    )
    meshes(Path(sys.argv[1]), items)
