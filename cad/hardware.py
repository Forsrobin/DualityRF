"""Populate the V3 deck with the vendor hardware and the existing V2.2 references."""

from hashlib import sha256
from math import cos, sin, pi
from pathlib import Path

import chassis as c
import frame as f
import electronics as e
import layout as v2
import models
from frame import Part, V, hole

# Index maps below are specific to these files. Fail closed on a vendor update.
LCD_SHA = "01eef9172ff4364691f4de37ff98f95437e96caa647b94b4bd4a1c54ac4519ed"
PI_SHA = "78164070c1cc7ab854382950d2e85926c6e35432f1e5a146b733397a7c6afb44"


def load(path, digest, count, cache=None):
    if sha256(path.read_bytes()).hexdigest() != digest:
        raise ValueError(
            f"{path} changed. Check the component map against the new STEP."
        )
    if cache and cache.exists():
        shape = Part.read(str(cache))
    else:
        shape = Part.read(str(path))
        if cache:
            shape.exportBrep(str(cache))
    assert len(shape.Solids) == count
    return shape


def source_parts(refs, cache):
    refs = Path(refs)
    panel = load(refs / "display.stp", LCD_SHA, 394)
    pi5 = load(refs / "pi.step", PI_SHA, 2689, cache)
    # Rotate the Pi and the screen together. Their origins differ.
    lcd = c.move(panel, *c.pixels, c.screen_z - 4.8, angle=90)
    board = c.move(pi5, 28, v2.pi_y - 42.5, f.board_seat - 0.03, angle=90)
    return lcd.Solids, board.Solids


def display(s):
    yield "Touch glass", "#10161e", s[1]
    yield "IPS cell", e.DARK, s[0]
    yield "Waveshare 4.3 DSI PCB", "#143a61", s[2]
    yield "Controller and passives", e.TIN, e.group(s[3:336] + s[342:381])
    yield "Panel flex connector", e.WHITE, e.group(s[336:342])
    yield "M2.5 mounting bosses", e.STEEL, e.group(s[381:389])
    yield "15-pin DSI", e.DARK, s[389]
    yield "Touch connector", e.WHITE, s[390]
    yield "Bonding strips", e.CHIP, e.group(s[391:])
    # Represent the screw minor diameter in the threaded portion only.
    start = f.top_z + c.head_depth
    yield (
        "M2.5 x 25 display screws",
        e.TIN,
        e.group(
            obj
            for x, y in c.bosses
            for obj in (
                hole(x, y, start - 1.65, 4.7, 1.65),
                hole(x, y, start, 2.5, c.lcd_foot - start),
                hole(x, y, c.lcd_foot, 1.98, start + c.lcd_screw - c.lcd_foot),
            )
        ),
    )


def raspberry(s):
    # Keep the actual ports and headers. Omit small passives from the portable
    # documents only. The clearance pass uses every solid from Raspberry Pi.
    yield "Raspberry Pi 5", "#197956", s[2688]
    yield "Pads", e.GOLD, e.pads(c.pi_holes, f.board_seat + 1.276, 2.7)
    yield "GPIO and PoE", e.CHIP, e.group([s[1341], s[1382]])
    yield "Header pins", e.GOLD, e.group(s[1342:1382] + s[1383:1387])
    yield "USB and Ethernet", e.STEEL, e.group([s[1339], s[1340], s[1601]])
    yield "Ethernet block", e.DARK, s[1600]
    yield "DSI sockets", e.WHITE, e.group([s[1259], s[1307]])
    yield "FPC locks", e.DARK, e.group([s[1262], s[1310]])
    yield (
        "Power and ribbon connectors",
        e.WHITE,
        e.group(s[i] for i in [398, 491, 546, 1209, 1877, 1911, 1913]),
    )
    yield "USB-C and card socket", e.TIN, e.group([s[1940], s[2681]])
    yield "SoC and wireless shield", e.TIN, e.group([s[554], s[1417]])
    yield "ICs", e.CHIP, e.group([s[0], s[555], s[1314], s[1602], s[1939], s[2680]])
    # This Pi STEP revision omits the two micro HDMI shells.
    yield (
        "Micro HDMI envelopes",
        e.STEEL,
        e.group(
            f.box(24.8, v2.pi_y - 42.5 + pos, f.board_seat + 1.31, 8, 7.4, 3.4)
            for pos in (25.8, 39.2)
        ),
    )
    yield (
        "microSD",
        "#db5147",
        e.rounded(0, v2.sd_tail + v2.sd_l / 2, f.sd_z, v2.sd_w, v2.sd_l, v2.sd_t, 0.55),
    )


def ribbon():
    """Illustrative slack loop between the actual two FPC mouths.

    Check the space occupied by a bent strip. This is a route study, not a
    developed flex drawing or an assertion about the permissible bend radius.
    """
    sections = []
    centers = []

    def section(x, y, z, width, angle):
        # section normal in YZ is perpendicular to the local path
        dy, dz = 0.1 * cos(angle), 0.1 * sin(angle)
        centers.append(V(x, y, z))
        v = [
            V(x + a * width / 2, y + b * dy, f.tray_z + z + b * dz)
            for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))
        ]
        sections.append(Part.makePolygon(v + v[:1]))

    def bend(x, y, z, r, a, b, w):
        for i in range(17):
            t = a + (b - a) * i / 16
            section(x, y + r * cos(t), z + r * sin(t), w, t)

    section(19.5, 35.6, 9.40, 11.5, 0)
    bend(19.5, 33.4, 10.2, 2.2, 0, pi / 2, 11.5)
    section(18, 22, 12.4, 12, pi / 2)
    section(2, -10, 9.8, 15, pi / 2)
    bend(0, -17, 12, -2.2, pi / 2, -pi / 2, 16)
    bend(0, -5.7, 16.4, 2.2, -pi / 2, pi / 2, 16)
    end = c.panel_y - 49.75
    bend(0, end + 2.2, 20.8, -2.2, pi / 2, 0, 16)
    section(0, end, c.screen_z - 13.82 - f.tray_z - 0.04, 16, 0)
    length = sum((p - q).Length for p, q in zip(centers, centers[1:]))
    print(f"DSI route {length:.2f} mm outside sockets", flush=True)
    assert 108 < length < 112  # allow approximately 5 mm of tail at each end
    return Part.makeLoft(sections, True, True)


def shifted(rows, dx):
    return [(name, color, c.move(sh, dx)) for name, color, sh in rows]


def assembly(prints, lcd, pi5):
    import hackrf

    items = {k: [] for k in models.LABELS}
    for key, (name, part) in zip(models.FRAME, prints.items(), strict=True):
        items[key].append((name, models.FILAMENT[key], part))
    items["HackRF"] = [
        (n, col, c.move(sh, z=f.radio_seat)) for n, col, sh in hackrf.parts()
    ]
    items["Power"] = [(n, col, c.power(sh)) for n, col, sh in e.geekworm()]
    items["LCD"] = list(display(lcd))
    items["Pi"] = list(raspberry(pi5))
    items["Ribbon"] = [("DSI route study", "#e38e36", ribbon())]
    items["RTL"] = shifted(e.rtl_v3(), c.rtl_dx)
    items["Elbow"] = shifted(e.sma_elbow(), c.rtl_dx)
    items["Upper"] = list(e.antenna(True))
    items["Side"] = shifted(e.antenna(False), c.rtl_dx)
    items["Battery"] = list(e.battery())
    for key, name, col, shape in e.fittings():
        if key == "Power":
            shape = c.power(shape)
        elif key == "Pi":
            shape = c.move(shape, c.pi_dx)
        items[key].append((name, col, shape))
    return items
