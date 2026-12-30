"""Generate populated FreeCAD views and engineering references.

Run build_views.FCMacro in FreeCAD for colors. Plain Python with FreeCAD on
PYTHONPATH can also emit the reference meshes for render.py and run fit checks.
"""

import sys
import frame as f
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
    out.mkdir(exist_ok=True, parents=True)
    data = []
    # Separate visual reference. The printed clip is shown at rest, while
    # check_pen() allows for the two cheeks flexing around the barrel.
    scene = {**items, "Pen": [("NTR-004 reference", "#c396ff", f.pen_reference())]}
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
    (out / "scene.json").write_text(
        json.dumps(
            {
                "items": data,
                "views": VIEWS,
                "screen": [f.pi_x, f.pi_y, f.board_seat + 28.02],
                "rtl": [f.rtl_x, f.rtl_y, f.tray_z + 13.5],
                "base": f.radio_z,
                "seat": f.radio_seat,
                "height": f.height,
            },
            indent=1,
        )
    )


def populate(doc, items, offsets):
    for key in offsets:
        group = doc.addObject("App::DocumentObjectGroup", key + "Group")
        group.Label = LABELS[key]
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


def export_views(out):
    import FreeCADGui as Gui
    import ImportGui

    App = f.App
    out.mkdir(parents=True, exist_ok=True)
    printables = f.frame()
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
        App.closeDocument(doc.Name)
    for title in ["Stacked", "Pocket"]:
        doc = App.newDocument(title + "Frame")
        subset = {key: items[key][:1] for key in FRAME if key in VIEWS[title]}
        populate(doc, subset, {key: VIEWS[title][key] for key in subset})
        ImportGui.export(
            [o for o in doc.Objects if o.TypeId == "Part::Feature"],
            str(out / (title + "_frame.step")),
        )
        App.closeDocument(doc.Name)


if __name__ == "__main__":
    printables = f.frame()
    items = parts(printables)
    verify(items, printables)
    meshes(Path(sys.argv[1]), items)
