"""Bare HackRF One reference for the F1B02 enclosure, in mm.

The PCB is centred on (0, 5), underside at Z=0, P4 ANT toward +Y.
Measurements from Great Scott Gadgets HackRF One r9, Copyright 2012-2022
Great Scott Gadgets, CERN-OHL-P v2. See refs/hackrf-LICENSE.txt.
https://github.com/greatscottgadgets/hackrf/blob/ec254ff7cf63326f263c4bc68dd933c15c7f1926/hardware/hackrf-one/hackrf-one.kicad_pcb

Modified 2026-12-30 for DualityRF. The outline, holes and placements use
local X = KiCad Y - 137.5 and Y = KiCad X - 115. Rotate about the board
centre in parts() to put ANT at the top. All FreeCAD solids are new.
The commercial F1B02 can differ. This is a mechanical reference, with
simplified packages, threads, solder tails and hardware positions. No
optional screen, shield cover, original case, wiring or expansion boards.
"""

import csv
from layout import mounts, radio_y
from math import cos, sin, pi

import FreeCAD as App
import Part
from pathlib import Path

V = App.Vector
Z = V(0, 0, 1)
PCB = 1.6
MOUNTS = [(y - 137.5, x - 115) for x, y in (*mounts, (126, 104), (131, 144))]
BRASS = "#D49B43"
GOLD = "#E8BA65"
STEEL = "#A3AFBA"
MOULDING = "#1B1F25"


def block(x, y, z, w, d, h):
    """XY centred, base at z."""
    return Part.makeBox(w, d, h, V(x - w / 2, y - d / 2, z))


def extrude(vertices, offset):
    return Part.Face(Part.makePolygon(vertices + vertices[:1])).extrude(offset)


def footprint():
    """Board perimeter, including the three connector recesses and USB notches."""
    # Two coordinates give a line endpoint. Four give an arc midpoint and endpoint.
    path = [
        (-33.5, -55),
        (-36.328427, -53.828427, -37.5, -51),
        (-37.5, 61),
        (-36.328427, 63.828427, -33.5, 65),
        (-16.325, 65),
        (-16.325, 63.85),
        (-15.875, 63.4, -15.425, 63.85),
        (-15.425, 65),
        (-11.575, 65),
        (-11.575, 63.85),
        (-11.125, 63.4, -10.675, 63.85),
        (-10.675, 65),
        (1.24, 65),
        (1.814, 64.886, 2.30, 64.561),
        (2.44, 64.419),
        (2.926, 64.094, 3.5, 63.98),
        (29.5, 63.98),
        (30.074, 64.094, 30.56, 64.419),
        (30.70, 64.561),
        (31.186, 64.886, 31.76, 65),
        (33.5, 65),
        (36.328427, 63.828427, 37.5, 61),
        (37.5, -51),
        (36.328427, -53.828427, 33.5, -55),
        (29.76, -55),
        (29.186, -54.886, 28.70, -54.561),
        (28.56, -54.419),
        (28.074, -54.094, 27.5, -53.98),
        (19.5, -53.98),
        (18.926, -54.094, 18.44, -54.419),
        (18.30, -54.561),
        (17.814, -54.886, 17.24, -55),
    ]
    edges = []
    start = V(*path[0], 0)
    for entry in path[1:] + path[:1]:
        end = V(*entry[-2:], 0)
        edges.append(
            Part.makeLine(start, end)
            if len(entry) == 2
            else Part.Arc(start, V(*entry[:2], 0), end).toShape()
        )
        start = end
    return Part.Face(Part.Wire(edges)).extrude(Z * PCB)


def board():
    drills, plating, sockets, tails = [], [], [], []

    def pierce(x, y, radius, pad=None):
        drills.append(Part.makeCylinder(radius, PCB + 2, V(x, y, -1)))
        if pad:
            plating.append(Part.makeCylinder(pad, 0.035, V(x, y, PCB)).cut(drills[-1]))

    for x, y in MOUNTS:
        pierce(x, y, 1.6002, 2.8)
    # P9, P20, P22 and P28. Sullins PPPC082/112/132LFBN-RC, 8.51 body, 3.2 post.
    for x, y, nx, ny in [
        (-8.22, -16.9, 2, 8),
        (5.75, 56.76, 11, 2),
        (27.34, 37.71, 2, 13),
        (5.75, 8.5, 11, 2),
    ]:
        housing = block(x, y, PCB, nx * 2.54, ny * 2.54, 8.51)
        slots = []
        for u, v in grid(x, y, nx, ny):
            pierce(u, v, 0.508)
            slots.append(block(u, v, PCB + 4.0, 1.24, 1.24, 5.0))
            tails.append(block(u, v, PCB - 3.2, 0.46, 0.46, 3.2))
        sockets.append(housing.cut(slots))

    # Unpopulated headers, including the half-pitch P26.
    for origin in [
        (-31.08, -25.79, 2, 3),
        (-31.08, 33.9, 2, 10),
        (20.99, 28.82, 1, 6),
        (-4.41, 16.12, 1, 2),
        (-18.38, 30.09, 2, 1),
        (-5.68, 63.11, 2, 1),
        (-24.73, 31.36, 1, 2),
        (-24.73, 44.06, 1, 2),
        (-10.76, -30.87, 2, 1),
    ]:
        for x, y in grid(*origin):
            pierce(x, y, 0.508, 0.762)
    for x, y in grid(-20.4934, 37.2976, 5, 2, 1.27):
        pierce(x, y, 0.3556, 0.5334)
    for side in (-1, 1):
        for x in (-26.1, -13.1):
            pierce(x + side * 2.25, -52.3, 0.495)
            pierce(x + side * 3.505, -49.81, 0.65)
        pierce(-13.5 + side * 4.125, 63.8, 0.45)
        pierce(-13.5 + side * 2.49, 60.77, 0.35)
    # Optional BMI-S-230 shield lands, split into the individual solder pads.
    for side in (-1, 1):
        for step in range(-4, 5):
            plating.append(
                block(14.5 + side * 18.95, -22 + 6 * step, PCB, 1, 3.6, 0.035)
            )
        for step in range(-2, 3):
            plating.append(
                block(14.5 + step * 6, -22 + side * 25.3, PCB, 3.8, 1, 0.035)
            )

    return [
        ("PCB", "#144A42", footprint().cut(drills)),
        ("Mounting and shield lands", GOLD, Part.makeCompound(plating)),
        ("Expansion sockets", MOULDING, Part.makeCompound(sockets)),
        ("Socket pins", STEEL, Part.makeCompound(tails)),
    ]


def grid(x, y, nx, ny, pitch=2.54):
    for i in range(nx):
        for j in range(ny):
            yield x + (i - (nx - 1) / 2) * pitch, y + (j - (ny - 1) / 2) * pitch


def coax():
    """Three Molex 73251-2121 jacks, sales drawing SD-73251-212.

    Each local origin is the PCB seat. The centre tab rests on the top
    copper. Use annular crests for the 1/4-36 thread to limit STEP size.
    """
    axis = V(0, 1, 0)
    z = PCB + 0.635

    def tube(r, start, length):
        return Part.makeCylinder(r, length, V(0, start, z), axis)

    flange = block(0, 0.51, z - 3.175, 6.35, 1.02, 6.35)
    jack = [flange, block(0, -1.905, PCB, 1.27, 3.81, 1.27)]
    for x in (-2.665, 2.665):
        for base in (1.705, -0.835):
            jack.append(block(x, -1.905, base, 1.02, 3.81, 0.76))
    # Revolve an axial section, leaving a hollow mating face.
    profile = [(0, 1.02), (2.84, 1.02)]
    for i in range(15):
        y = 1.28 + i * 25.4 / 36
        profile.extend(
            [(2.84, y), (3.175, y + 0.23), (3.175, y + 0.31), (2.84, y + 0.55)]
        )
    profile.extend([(2.84, 12.45), (2.32, 12.45), (2.32, 10.48), (0, 10.48)])
    wire = Part.makePolygon([V(r, y, z) for r, y in profile + profile[:1]])
    jack.append(Part.Face(wire).revolve(V(0, 0, z), axis))
    jack.append(tube(0.59, 10.48, 0.21).cut(tube(0.32, 10.46, 0.3)))
    insert = tube(2.32, 10.48, 0.2).cut(tube(0.59, 10.45, 0.3))
    nut_r = 7.87 / (2 * cos(pi / 6))
    hexagon = [
        V(nut_r * cos(i * pi / 3), 3.86, z + nut_r * sin(i * pi / 3)) for i in range(6)
    ]
    nut = extrude(hexagon, axis * 1.93).cut(tube(3.2, 3.8, 2.1))
    washer = tube(5.13, 3.43, 0.43).cut(tube(3.325, 3.4, 0.5))

    def place(group):
        solids = []
        for x, y in [(23.5, -53.98), (7.5, 63.98), (25.5, 63.98)]:
            for shape in group:
                s = shape.copy()
                if y < 0:
                    s.rotate(V(), Z, 180)
                s.translate(V(x, y, 0))
                solids.append(s)
        return Part.makeCompound(solids)

    return [
        ("SMA jacks", BRASS, place(jack)),
        ("SMA locking hardware", GOLD, place([washer, nut])),
        ("SMA insulators", "#EAE6D3", place([insert])),
    ]


def front_panel():
    # TE FSMRA3JH, A=3.25, B=5.84. Actuator height measured from board face.
    frames, cases, buttons = [], [], []
    for x in (-26.1, -13.1):
        cases.append(block(x, -52.905, PCB + 1.01, 6, 3.29, 6))
        frames.append(block(x, -54.72, PCB + 1.01, 6, 0.34, 6))
        for side in (-1, 1):
            frames.append(block(x + side * 3.32, -51.55, PCB, 0.40, 6.56, 7.01))
            frames.append(block(x + side * 3.505, -49.81, PCB - 3.50, 0.65, 0.65, 3.5))
            frames.append(block(x + side * 2.25, -52.3, PCB - 3.50, 0.4, 0.4, 4.51))
        buttons.append(
            Part.makeCylinder(1.75, 3.25, V(x, -58.14, PCB + 4.01), V(0, 1, 0))
        )
    groups = [
        ("Switch frames", STEEL, Part.makeCompound(frames)),
        ("Switch bodies", MOULDING, Part.makeCompound(cases)),
        ("Reset and DFU", "#3276AE", Part.makeCompound(buttons)),
    ]
    leds = [
        (-19.60, -54.0),
        (-6.95, -53.73),
        (-2.378, -53.73),
        (2.194, -53.73),
        (6.766, -53.73),
        (11.338, -53.73),
    ]
    groups.append(
        (
            "LED bodies",
            "#E4E1CF",
            Part.makeCompound([block(x, y + 0.22, PCB, 2, 0.8, 0.9) for x, y in leds]),
        )
    )
    for i, (name, colour) in enumerate(
        [("Green", "#7ECF70"), ("Amber", "#F0B428"), ("Red", "#E04D36")]
    ):
        groups.append(
            (
                name + " lenses",
                colour,
                Part.makeCompound(
                    [
                        block(x, y - 0.385, PCB + 0.1, 1.48, 0.41, 0.69)
                        for x, y in leds[i::3]
                    ]
                ),
            )
        )
    return groups


def usb():
    # Reverse Micro-B, FCI 10103592. Mouth 6.90 × 1.85.
    x = -13.5

    def profile(y, w, h, depth):
        pts = [
            (-w + 0.74, -h),
            (w - 0.74, -h),
            (w, -h + 0.74),
            (w, h),
            (-w, h),
            (-w, -h + 0.74),
        ]
        return extrude([V(x + u, y, PCB + 1.225 + v) for u, v in pts], V(0, depth, 0))

    shell = profile(60.66, 3.75, 1.225, 5).cut(profile(61.06, 3.45, 0.925, 5))
    feet = [block(x + side * 4.075, 63.8, PCB, 0.65, 1.9, 0.45) for side in (-1, 1)]
    tongue = block(x, 63.06, PCB + 1.36, 4, 4, 0.37)
    pins = [
        block(x + 0.65 * i, 63.0, PCB + 1.24, 0.25, 3.7, 0.12) for i in range(-2, 3)
    ]
    return [
        ("Micro USB shell", STEEL, Part.makeCompound([shell] + feet)),
        ("Micro USB tongue", MOULDING, tongue),
        ("Micro USB contacts", GOLD, Part.makeCompound(pins)),
    ]


# Nominal envelopes used for the visible SMD population, length × width × height.
PACKAGES = {
    "0402": (1, 0.5, 0.5),
    "0603": (1.6, 0.8, 0.82),
    "0805": (2, 1.25, 1.25),
    "B0310J50100AHF": (2, 1.25, 0.84),
    "2500BL14M100": (1.6, 0.8, 0.7),
    "DSN1006-2": (1, 0.6, 0.4),
    "HP-DEA": (1.6, 0.8, 0.65),
    "LP0603": (1.6, 0.8, 0.67),
    "LXES1TBCC2-004": (1.6, 1, 0.65),
    "S-PVSON-N10": (3, 3, 1),
    "QFN32": (5, 5, 1),
    "QFN56": (8, 8, 0.95),
    "XQFN10": (1.4, 1.8, 0.5),
    "XSON6": (1.0, 1.45, 0.5),
    "SC70": (2.1, 1.25, 1.0),
    "QFN48-7": (7, 7, 0.95),
    "MSOP10": (3, 3, 1.1),
    "SKY13317-373LF": (2, 2, 0.75),
    "SKY13350-385LF": (1.5, 1.5, 0.65),
    "LQFP144": (20, 20, 1.6),
    "VQ100": (14, 14, 1.45),
    "SOIC8-208": (5.3, 5.3, 2),
    "SOT23-3": (2.9, 1.3, 1.2),
    "SOT363": (2, 1.25, 1),
    "NRG4026": (4, 4, 1.8),
    "XTAL3.2x2.5mm": (3.2, 2.5, 0.8),
}


def smd():
    """Package centres from the board file. Keep small passives as single blocks."""
    ic, leads, ceramics, resistors, metal, dots = [], [], [], [], [], []
    coords = Path(__file__).with_name("refs") / "hackrf.csv"
    with coords.open() as file:
        for ref, package, u, v, angle in csv.reader(
            line for line in file if not line.startswith(("#", "ref,"))
        ):
            x, y, a = float(u), float(v), int(angle)
            w, d, h = PACKAGES[package]
            z = PCB
            case = block(x, y, z, w, d, h)
            case.rotate(V(x, y, 0), Z, a)
            if ref.startswith("X"):
                metal.append(case)
            elif ref.startswith("R"):
                resistors.append(case)
            elif ref.startswith("C"):
                ceramics.append(case)
            else:
                ic.append(case)
            if package in ("LQFP144", "VQ100"):
                count = 36 if package == "LQFP144" else 25
                for side in range(4):
                    for i in range(count):
                        leg = block(
                            x + 0.5 * (i - (count - 1) / 2),
                            y + w / 2 + 0.5,
                            z,
                            0.23,
                            1,
                            0.34,
                        )
                        leg.rotate(V(x, y, 0), Z, a + 90 * side)
                        leads.append(leg)
                dot = Part.makeCylinder(
                    0.47, 0.035, V(x - w / 2 + 1.5, y - w / 2 + 1.5, z + h)
                )
                dot.rotate(V(x, y, 0), Z, a)
                dots.append(dot)
    metal.append(Part.makeCylinder(1, 5.95, V(16, 47.25, PCB + 1), V(0, 1, 0)))
    return [
        ("ICs and magnetics", "#27292B", Part.makeCompound(ic)),
        ("IC leads", STEEL, Part.makeCompound(leads)),
        ("Pin one marks", "#AEB5AB", Part.makeCompound(dots)),
        ("Ceramic capacitors", "#B99770", Part.makeCompound(ceramics)),
        ("Resistors", "#68655D", Part.makeCompound(resistors)),
        ("Crystal cans", "#CBD0CE", Part.makeCompound(metal)),
    ]


def parts():
    """Return (label, colour, shape) triples at the PCB seat datum."""
    rows = board() + coax() + front_panel() + usb() + smd()
    for _, _, shape in rows:
        shape.rotate(V(0, 5, 0), Z, 180)
        shape.translate(V(0, radio_y - 5, 0))
    return rows
