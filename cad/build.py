"""Generate V3 from a pair of checksummed reference STEPs and V2.2 datums."""

from os.path import abspath, dirname, join
import sys

# V3 shares the V2.2 lower frame, receiver cage and hardware references.
sys.path.insert(0, join(dirname(abspath(__file__)), "legacy"))

import chassis as c
import frame as f
import electronics as e
import hardware
import models
import layout as v2
import pathlib
import json

LABELS = {
    **models.LABELS,
    "Deck": "03   Pi deck with left receiver bay",
    "LCD": "07   Waveshare 4.3 DSI and screws",
    "Ribbon": "14   DSI flex routing study",
}
VIEWS = {name: {**v, "Ribbon": v["Deck"]} for name, v in models.VIEWS.items()}


def meshes(out, items):
    data = models.tessellate(
        out,
        {
            **items,
            "Pen": [("Original pen reference", "#c396ff", f.pen_reference())],
            "UpperBent": list(e.antenna(True, True)),
            "SideBent": hardware.shifted(e.antenna(False, True), c.rtl_dx),
        },
    )
    # Show the existing portrait launcher at 2:3 inside the real pixel area.
    # This is an illustration of the face, not a change to the kiosk.
    scene = {
        "items": data,
        "views": VIEWS,
        "variant": "V3",
        "screen": [*c.pixels, c.screen_z + 0.02],
        "active_size": [53.86, 80.79],
        "rtl": [c.rtl_x, v2.rtl_y, f.rtl_z],
        "card": [0, v2.sd_tail, f.sd_z],
        "card_travel": v2.sd_travel,
        "base": f.radio_z,
        "height": c.guard_top,
        "seat": f.radio_seat,
    }
    (out / "scene.json").write_text(json.dumps(scene, indent=1))


def portable(out, refs):
    import FreeCADGui as Gui
    import ImportGui

    lcd, pi5 = hardware.source_parts(refs, out / "pi.brp")
    items = hardware.assembly(c.frame(v2.rtl_preload), lcd, pi5)
    App = f.App
    folder = out / "CAD"
    folder.mkdir(exist_ok=True, parents=True)
    for title, offsets in VIEWS.items():
        doc = App.newDocument(title)
        models.populate(doc, items, offsets, LABELS)
        view = Gui.activeDocument().activeView()
        view.setCameraOrientation(
            App.Rotation(f.V(0, 0, 1), -32).multiply(
                App.Rotation(f.V(1, 0, 0), 57 if title == "Exploded" else 42)
            )
        )
        view.fitAll()
        doc.saveAs(str(folder / (title + ".FCStd")))
        print("Saved", title, len(doc.Objects), flush=True)
        App.closeDocument(doc.Name)
    doc = App.newDocument("Upper")
    subset = {
        "Deck": [("02_DSI_deck", models.BLACK, c.deck())],
        "Guard": items["Guard"][:1],
    }
    models.populate(doc, subset, dict.fromkeys(subset, -f.top_z), LABELS)
    target = folder / "Upper_frame.step"
    ImportGui.export(
        [o for o in doc.Objects if o.TypeId == "Part::Feature"], str(target)
    )
    models.clean_step(target)
    App.closeDocument(doc.Name)


def generate(out, refs):
    out.mkdir(parents=True, exist_ok=True)
    lcd, pi5 = hardware.source_parts(refs, out / "pi.brp")
    prints = c.frame()
    seated = {**prints, "02_DSI_deck": c.deck(v2.rtl_preload)}
    items = hardware.assembly(seated, lcd, pi5)
    meshes(out / "meshes", items)
    print("Scene ready", flush=True)
    (out / "STL").mkdir(exist_ok=True)
    for name, filename in [
        ("02_DSI_deck", "B_DSI_deck.3mf"),
        ("03_DSI_guard", "F_DSI_guard.3mf"),
    ]:
        f.export_stl(name, prints[name], out / "STL")
        f.export_plate(out, filename, [name])
    import checks

    checks.validate(items, prints, seated, lcd, pi5)


if __name__ == "__main__":
    generate(pathlib.Path(sys.argv[1]).resolve(), pathlib.Path(sys.argv[2]).resolve())
