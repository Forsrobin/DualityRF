"""Generate the modular DualityRF V2.1 stack using FreeCAD's Python API.

All dimensions in mm. Run under Python with the FreeCAD libraries on sys.path.
See README.md for assembly, hardware and component measurement conventions.
"""

from itertools import combinations, product
import sys

import FreeCAD as App

# FreeCAD startup clears a global named Path when run as a script.
from pathlib import Path
import Mesh
import MeshPart
import Part
from fasteners import insert_drill, insert_length, insert_od, socket_depth, screw_length, washer_t

V = App.Vector

# Positive Y is the USB/Ethernet end. The outside edge is fixed by the bolt grid.
X, Y = 42.0, 75.0
corners = list(product((-38.7, 38.7), (-71.25, 71.25)))
bolt_d = 3.4
# NOBIS 90 W envelope. Allow for both this model and the wider V1 pocket.
bank_w, bank_l, bank_h = 70.0, 137.0, 28.6
bank_space = (max(70.5, bank_w) + 0.6, max(137.5, bank_l) + 0.6, bank_h + 0.8)
radio_y = 5.0
radio_holes = [(x, radio_y + y) for x, y in product((-33.50, 33.50), (-56.00, 56.00))]
radio_size = (75.4, 120.4, 11.4)  # includes the board and assumed components
pi_x, pi_y = 8.0, 23.0
pi_holes = [(pi_x + x, pi_y - 39 + y) for x, y in product((-24.5, 24.5), (0.0, 58.0))]
power_x, power_y = pi_x, -46.0
power_holes = [
    (power_x + x, power_y + y) for x, y in product((-24.5, 24.5), (-16.55, 16.55))
]
power_size = (
    55.0,
    40.0,
    22.0,
)  # Geekworm PCB without its stand. Include fan clearance.
lcd_w, lcd_l = 56.0, 85.0
lcd_margin = 1.0  # on each side of the through-opening
rtl_x, rtl_y = -29.2, 29.0
rtl_size = (13.5, 71.0, 27.0)  # upright, connector faces at ±Y
rtl_space = (rtl_size[0] + 1.0, rtl_size[1] + 1.0, rtl_size[2] + 1.0)
# Drill pilots for plastic threads. Measure a printed gauge before adapting to inserts.
radio_pilot = 2.5
top_pilot = 2.1
floor_t, radio_t, top_t, guard_t = 2.2, 2.8, 2.2, 2.2
radio_riser, board_riser = 3.6, 3.8
radio_z = floor_t + bank_space[2]
radio_seat = radio_z + radio_t + radio_riser
top_z = radio_seat + radio_size[2] + 0.2
tray_z = top_z + top_t
board_seat = tray_z + board_riser
guard_z = tray_z + rtl_space[2]
height = guard_z + guard_t

# Original DS NTR-004. The pen enters from +X, with the pull fin facing the
# display. The sleeve occupies the 6.5 mm gap between the Pi and the PD board.
pen_y = ((pi_y - 42.5) + (power_y + power_size[1] / 2)) / 2
pen_z = tray_z + 22.8
pen_length, pen_d = 75.0, 4.0
pen_stop = 28.8
pen_end = pen_stop + 12.4  # estimated fin length
pen_grip = 3.6  # resting gap between the two flexible cheeks


def box(x, y, z, w, length, h):
    """Centre in XY, bottom at z."""
    return Part.makeBox(w, length, h, V(x - w / 2, y - length / 2, z))


def hole(x, y, z, diameter, length):
    return Part.makeCylinder(diameter / 2, length, V(x, y, z))


def slot(x, y, z, diameter, travel, h):
    """Obround with the screw centre free to move along the Y axis."""
    return join(
        box(x, y, z, diameter, travel, h),
        [hole(x, y + dy, z, diameter, h) for dy in (-travel / 2, travel / 2)],
    )


def prism(points, delta):
    wire = Part.makePolygon([V(*p) for p in points + [points[0]]])
    return Part.Face(wire).extrude(V(*delta))


def polygon(points, z, h):
    return prism([(x, y, z) for x, y in points], (0, 0, h))


def chamfered(x, y, z, w, length, h, c):
    a, b = w / 2, length / 2
    path = [
        (a - c, b),
        (-a + c, b),
        (-a, b - c),
        (-a, -b + c),
        (-a + c, -b),
        (a - c, -b),
        (a, -b + c),
        (a, b - c),
    ]
    return polygon([(x + u, y + v) for u, v in path], z, h)


def plate(z, thickness):
    return chamfered(0, 0, z, 2 * X, 2 * Y, thickness, 2.8)


def join(shape, extras):
    return shape.fuse(list(extras)).removeSplitter()


def subtract(shape, cuts):
    return shape.cut(list(cuts)).removeSplitter()


def drill(shape):
    return subtract(shape, [hole(x, y, -1, bolt_d, height + 2) for x, y in corners])


def posts(z, h):
    return [chamfered(x, y, z, 6.6, 7.5, h, 2.8) for x, y in corners]


def louvers(cy, cx, depth, width, rise, z, h):
    """Paired slanted vents. Keep the centre spine for longitudinal stiffness."""
    for side in (-1, 1):
        yield polygon(
            [
                (cx + side * u, cy + v)
                for u, v in [(2, 0), (width, rise), (width, rise + depth), (2, depth)]
            ],
            z,
            h,
        )


def bank_cradle():
    # The long scallops taper down to a captive floor lip. Ends are open for plugs.
    w, length, h = bank_space
    part = plate(0, radio_z)
    cuts = [
        box(0, 0, floor_t, w, length, h + 1),
        box(0, 0, 4.6, 62.0, 2 * Y + 2, radio_z),
    ]
    profile = [
        (-60, radio_z + 1),
        (-60, 16),
        (-49, 5),
        (49, 5),
        (60, 16),
        (60, radio_z + 1),
    ]
    for sign in (-1, 1):
        cuts.append(
            prism([(sign * (X + 1), y, z) for y, z in profile], (-sign * 9, 0, 0))
        )
        # Three recessed impact ribs on each end of both long faces.
        for end in (-1, 1):
            for i in range(3):
                cuts.append(box(sign * X, end * (62.5 + i * 3.4), 4, 2.0, 1.6, radio_z))
    for i in range(9):
        cuts.extend(louvers(-58 + i * 12.7, 0, 7, 29, 7, -1, floor_t + 2))
    return drill(subtract(part, cuts))


def insert_pockets(x, y, z0, z1):
    return [
        hole(x, y, z0 - 1, insert_drill, socket_depth + 1),
        hole(x, y, z1 - socket_depth, insert_drill, socket_depth + 1),
    ]


def radio_sled():
    base = radio_z + radio_t
    # The end faces are independent. Each pillar takes two M3 heat-set inserts
    # in opposed blind bores. Eight-millimetre pillars stiffen the free base.
    pillars = [chamfered(x, y, base, 8, 8, top_z - base, 2.1) for x, y in corners]
    for x, y in radio_holes:
        pillars.append(hole(x, y, base, 6.6, radio_riser))
    part = join(chamfered(0, 0, radio_z, 85.4, 150.5, radio_t, 2.1), pillars)
    # Blind bores leave 0.6 mm of unbroken plastic above the battery.
    cuts = [
        hole(x, y, radio_z + 0.6, radio_pilot, radio_t + radio_riser)
        for x, y in radio_holes
    ]
    # End relief allows collars on low, edge-mounted connectors to extend
    # below the PCB plane without bearing on the tray or the power bank.
    for sign in (-1, 1):
        cy = radio_y + sign * (radio_size[1] / 2 + 11.0)
        cuts.append(chamfered(0, cy, radio_z - 1, 60.0, 24.0, radio_t + 2, 2.0))
    for i in range(7):
        cuts.extend(louvers(-49 + i * 16.0, 0, 9.0, 26, 5.0, radio_z - 1, radio_t + 2))
    # Openings flank the mounting bosses without encroaching on their feet.
    for sign in (-1, 1):
        for i in range(4):
            cuts.append(
                chamfered(
                    33.5 * sign, -33 + i * 25, radio_z - 1, 7, 18, radio_t + 2, 1.8
                )
            )
    for x, y in corners:
        cuts.extend(insert_pockets(x, y, radio_z, top_z))
    return subtract(part, cuts)


def pen_holder(grip=pen_grip):
    """Transverse NTR-004 sleeve. Local heights are above the tray floor."""

    def span(x0, x1, z0, z1, width=6.0):
        return box((x0 + x1) / 2, pen_y, tray_z + z0, x1 - x0, width, z1 - z0)

    def elevation(points, width=6.0):
        return prism(
            [(x, pen_y - width / 2, tray_z + z) for x, z in points], (0, width, 0)
        )

    # The closed tip bridges the left-facing SMA elbow. Relieve the roof
    # over both floor slots so wires and the card can pass under the sleeve.
    tube = span(-36, pen_stop, 19.6, 25.8)
    # Keep the power switch opening clear of the sleeve's upper corner.
    relief = box(23, pen_y - 2.5, tray_z + 25.6, 14, 2, 1)
    # 45° shoulders support the bore roof. Short transverse straps interrupt
    # the slot so the slicer cannot try to bridge the full length of the pen.
    section = [
        (-2.25, 20.6),
        (2.25, 20.6),
        (2.25, 23.8),
        (1.05, 25),
        (-1.05, 25),
        (-2.25, 23.8),
    ]
    bore = prism(
        [(-35, pen_y + y, tray_z + z) for y, z in section], (pen_stop + 36, 0, 0)
    )
    windows = [span(x, x + 13, 24.9, 26, 2.1) for x in (-34, -18.3, -2.6, 13.1)]
    parts = [
        span(-22.8, -10.5, 0, 19.6),
        span(26.4, pen_stop, 0, 19.6),
        box(-36.5, -21.4, tray_z + 18.4, 2.6, 15.8, 1.2),
    ]
    for y in (-27.8, -15.0):
        parts.append(box(-36.5, y, tray_z, 2.6, 3, 18.4))
    for x, slope in [(-10.5, 1), (26.4, -1)]:
        parts.append(elevation([(x, 5.6), (x, 19.6), (x + slope * 14, 19.6)]))

    # The last 12 mm stay open for the fin. Opposed upright springs grip
    # the barrel, independent of the exact location of a replacement's lug.
    parts.append(span(pen_stop, 35, 0, 11))
    for side in (-1, 1):
        outline = [
            (29.6, 2.2),
            (30.9, grip / 2),
            (33.6, grip / 2),
            (35, 2.2),
            (35, 2.8),
            (29.6, 2.8),
        ]
        parts.append(
            polygon([(x, pen_y + side * y) for x, y in outline], tray_z + 11, 13.4)
        )
    # A low step catches the underside bump. The outer ramp admits the
    # bump tip-first, leaving the last few mm of the grip exposed to a nail.
    parts.append(
        elevation(
            [
                (35, 0),
                (X, 0),
                (X, 17.8),
                (39.6, 20.5),
                (38.4, 20.5),
                (37.5, 19.6),
                (35.8, 19.6),
                (35.8, 11),
                (35, 11),
            ]
        )
    )
    return join(subtract(tube, [bore, relief, *windows]), parts)


def pen_gauge(deck):
    """Same bed orientation, guide, fin stop and clip as the finished deck."""
    sample = deck.common(box(29, pen_y, top_z - 1, 26, 10, guard_z - top_z + 2))
    return sample.removeSplitter()


def pen_reference():
    """Approximate NTR-004, for the fit check and illustration only."""
    origin = V(pen_end - pen_length, pen_y, pen_z)
    axis = V(1, 0, 0)
    tip = Part.makeCone(0.7, 1, 3, origin, axis)
    taper = Part.makeCone(1, pen_d / 2, 8, origin + axis * 3, axis)
    shaft = Part.makeCylinder(pen_d / 2, pen_length - 11, origin + axis * 11, axis)
    fin = prism(
        [
            (x, pen_y - 0.9, pen_z + h)
            for x, h in [
                (pen_stop, 1),
                (pen_stop, 3.2),
                (pen_stop + 0.6, 3.8),
                (pen_end - 1, 3.8),
                (pen_end, 2),
                (pen_end, 1),
            ]
        ],
        (0, 1.8, 0),
    )
    bump = Part.makeSphere(0.8, V(pen_end - 5.4, pen_y, pen_z - 1.8))
    return join(shaft, [tip, taper, fin, bump])


def check_pen():
    # Allow for spring deflection at the shaft. Check the actual available
    # space alongside both cheeks separately from the relaxed print shape.
    flex = (pen_d - pen_grip) / 2
    assert 0 < flex and 2.8 + flex < (pi_y - 42.5) - pen_y
    loaded = pen_holder(grip=pen_d)
    pen = pen_reference()
    assert pen.isValid() and pen.BoundBox.XMax <= X
    assert loaded.common(pen).Volume < 1e-5
    # The barrel slides horizontally. The bump intentionally rides over
    # the small ramp at the mouth, so test its full sweep outside the clip.
    barrel = Part.makeCylinder(
        pen_d / 2, 2 * pen_length, V(pen_end - pen_length, pen_y, pen_z), V(1, 0, 0)
    )
    assert loaded.common(barrel).Volume < 1e-5
    tail = box(pen_stop + pen_length / 2, pen_y, pen_z - 2.6, pen_length, pen_d, 6.9)
    for label, item in {**references(), **cable_clearances(), "Guard": guard()}.items():
        for sweep in (barrel, tail):
            assert item.common(sweep).Volume < 1e-5, label
    # Both original feed-through slots stay open underneath the raised guide.
    for x in (-2.0, 18.0):
        assert loaded.common(box(x, pen_y, tray_z, 16, 5.2, 5.6)).Volume < 1e-5


def compute_deck():
    # Add a two-sided cage along the GPIO edge. End ledges retain the dongle
    # without crossing the connector centreline. The guard keeps it captive.
    w, length, h = rtl_space
    right = rtl_x + w / 2 + 1.4
    left = -X
    cage = box((right + left) / 2, rtl_y, tray_z, right - left, length + 4.0, h)
    shell = [cage, pen_holder()] + posts(tray_z, h)
    for x, y in pi_holes:
        shell.append(hole(x, y, tray_z, 5.8, board_riser))
    # Elongated module seats preserve the original 32.18 mm pitch while
    # accommodating revisions whose holes are closer to the board corners.
    for x, y in power_holes:
        shell.append(slot(x, y, tray_z, 6.0, 2.2, board_riser))
    part = join(plate(top_z, top_t), shell)
    cuts = [hole(x, y, top_z + 1, top_pilot, top_t + board_riser) for x, y in pi_holes]
    for x, y in power_holes:
        # M2.5 low button head inserted from underneath, nut on the PCB.
        cuts.extend(
            [
                slot(x, y, top_z - 1, 2.9, 2.2, top_t + board_riser + 2),
                slot(x, y, top_z - 1, 5.4, 2.2, 2.8),
            ]
        )
    cuts += [
        box(rtl_x, rtl_y, tray_z, w, length, h + 1),
        box(rtl_x, rtl_y, tray_z + 2.0, 12.4, length + 6.0, h + 1),
    ]
    # Open-topped, tapered ventilation slots print vertically with no support.
    for i in range(5):
        cy = rtl_y - 26 + 13 * i
        pts = [
            (cy - 4.0, guard_z + 1),
            (cy - 4.0, tray_z + 7),
            (cy - 1.0, tray_z + 4),
            (cy + 4.0, tray_z + 4),
            (cy + 4.0, guard_z + 1),
        ]
        cuts.append(prism([(left - 1, y, z) for y, z in pts], (right - left + 2, 0, 0)))
    for i in range(6):
        cuts.extend(louvers(-12 + i * 11.8, pi_x, 6, 19, 4.0, top_z - 1, top_t + 2))
    for i in range(3):
        cuts.extend(
            louvers(-63 + i * 10.4, power_x, 5.2, 19, 3.6, top_z - 1, top_t + 2)
        )
    for i in range(4):
        cuts.append(
            chamfered(rtl_x, rtl_y - 24 + 16 * i, top_z - 1, 8, 10, top_t + 2, 1.5)
        )
    # Open cable passages between the power module and the Pi, across the
    # underside of the deck. Verify clearance from the HackRF before routing.
    for x in (-2.0, 18.0):
        cuts.append(chamfered(x, -22.8, top_z - 1, 16.0, 5.2, top_t + 2, 1.4))
    return drill(subtract(part, cuts))


# A through-cut stencil with open counters so there are no loose islands.
GLYPHS = {
    "D": [
        [(0, 0), (1.6, 0), (1.6, 8), (0, 8)],
        [
            (2.8, 0),
            (4.5, 0),
            (6, 1.5),
            (6, 6.5),
            (4.5, 8),
            (2.8, 8),
            (2.8, 6.4),
            (4.4, 6.4),
            (4.4, 1.6),
            (2.8, 1.6),
        ],
    ],
    "U": [
        [
            (0, 8),
            (1.6, 8),
            (1.6, 1.6),
            (4.4, 1.6),
            (4.4, 8),
            (6, 8),
            (6, 1.5),
            (4.5, 0),
            (1.5, 0),
            (0, 1.5),
        ]
    ],
    "A": [[(0, 0), (1.7, 0), (3, 5.6), (4.3, 0), (6, 0), (4, 8), (2, 8)]],
    "L": [[(0, 0), (6, 0), (6, 1.6), (1.6, 1.6), (1.6, 8), (0, 8)]],
    "I": [[(0, 0), (1.6, 0), (1.6, 8), (0, 8)]],
    "T": [
        [(0, 8), (6, 8), (6, 6.4), (3.8, 6.4), (3.8, 0), (2.2, 0), (2.2, 6.4), (0, 6.4)]
    ],
    "Y": [
        [
            (0, 8),
            (1.8, 8),
            (3, 5.4),
            (4.2, 8),
            (6, 8),
            (3.8, 3.8),
            (3.8, 0),
            (2.2, 0),
            (2.2, 3.8),
        ]
    ],
    "R": [
        [(0, 0), (1.6, 0), (1.6, 8), (0, 8)],
        [
            (2.8, 8),
            (4.6, 8),
            (6, 6.6),
            (6, 4.4),
            (4.6, 3),
            (6, 0),
            (4.2, 0),
            (2.8, 3),
            (2.8, 4.6),
            (4.4, 4.6),
            (4.4, 6.4),
            (2.8, 6.4),
        ],
    ],
    "F": [
        [
            (0, 0),
            (1.6, 0),
            (1.6, 3.2),
            (5, 3.2),
            (5, 4.8),
            (1.6, 4.8),
            (1.6, 6.4),
            (6, 6.4),
            (6, 8),
            (0, 8),
        ]
    ],
}


def guard():
    z, h = guard_z - 1, guard_t + 2
    cuts = [box(pi_x, pi_y, z, lcd_w + 2 * lcd_margin, lcd_l + 2 * lcd_margin, h)]
    for i in range(10):
        y = rtl_y - 32 + 6.6 * i
        cuts.append(
            polygon(
                [
                    (rtl_x - 5, y),
                    (rtl_x + 5, y + 3),
                    (rtl_x + 5, y + 6.2),
                    (rtl_x - 5, y + 3.2),
                ],
                z,
                h,
            )
        )
    # Vent the module fan and leave access directly above its slide switch.
    for i in range(7):
        y = -59.0 + i * 5.0
        left, right = louvers(y, 0, 2.7, 35, 4.3, z, h)
        if i >= 4:
            _, right = louvers(y, 0, 2.7, 12.5, 1.4, z, h)
        cuts.extend([left, right])
    cuts.append(chamfered(power_x + 15.0, power_y + 17.5, z, 16.0, 10.0, h, 1.6))
    x = -32.4
    for ch in "DUALITYRF":
        if ch == "R":
            x += 2.2
        for path in GLYPHS[ch]:
            cuts.append(polygon([(x + u, -70.5 + v) for u, v in path], z, h))
        x += 3.3 if ch == "I" else 7.7
    return drill(subtract(plate(guard_z, guard_t), cuts))


def gauge():
    # Pilot, clearance, double-ended pillar and a section of the vertical RTL bay.
    part = chamfered(0, 0, 0, 60, 14, radio_t, 1.5)
    w = rtl_space[0]
    part = join(
        part,
        [
            chamfered(-24, 0, radio_t, 8, 8, top_z - radio_z - radio_t, 2.1),
            hole(-14, 0, radio_t, 6.6, radio_riser),
            hole(-5, 0, radio_t, 5.8, board_riser),
            *[box(17 + sign * (w / 2 + 1), 0, radio_t, 2, 14, 7) for sign in (-1, 1)],
        ],
    )
    return subtract(
        part,
        [
            *insert_pockets(-24, 0, 0, top_z - radio_z),
            hole(-14, 0, 0.6, radio_pilot, 8),
            hole(-5, 0, radio_t + board_riser - 5, top_pilot, 8),
            hole(4, 0, -1, bolt_d, 6),
        ],
    )


def references():
    """Conservative fit blocks for the validation pass. Never exported as printable parts."""
    return {
        "Bank": box(0, 0, floor_t, bank_w, bank_l, bank_h),
        "HackRF": box(0, radio_y, radio_seat, *radio_size),
        "Pi5": box(pi_x, pi_y, board_seat, 56.0, 85.0, 18.0),
        "Power": box(power_x, power_y, board_seat, *power_size),
        "LCD": box(pi_x, pi_y, board_seat + 18.0, lcd_w, lcd_l, 10.0),
        "RTL": box(rtl_x, rtl_y, tray_z, *rtl_size),
    }


def cable_clearances():
    """Simple keep-outs used only for clearance checks. Plug mouldings vary."""
    # Point the USB end directly out, route SMA to the left before the
    # Geekworm input. Test physical plug widths before final assembly.
    sma = Part.makeCylinder(
        5.5, 19.0, V(rtl_x, rtl_y - 35.5, tray_z + 13.5), V(0, -1, 0)
    )
    elbow = box(rtl_x - 10.0, rtl_y - 50.0, tray_z + 9.6, 20.0, 8.0, 8.0)
    return {
        "RTL_USB": box(rtl_x, rtl_y + 59.5, tray_z + 4.5, 11.8, 48.0, 18.0),
        "RTL_SMA": sma.fuse(elbow),
        "Bank_ports": box(0, -81.0, 6.0, 59.0, 24.0, 21.0),
        "Radio_ports_A": box(0, radio_y - 75.2, radio_seat - 3.2, 63.0, 30.0, 13.0),
        "Radio_ports_B": box(0, radio_y + 75.2, radio_seat - 3.2, 63.0, 30.0, 13.0),
        "Pi_USB_Ethernet": box(7.5, pi_y + 54.5, board_seat + 1.6, 53.0, 24.0, 16.8),
        "Pi_USB_C": box(
            pi_x + 40.0, pi_y - 42.5 + 11.2, board_seat - 1.0, 24.0, 13.0, 9.0
        ),
        "Pi_HDMI": box(
            pi_x + 40.0, pi_y - 42.5 + 32.5, board_seat - 1.0, 24.0, 26.0, 9.0
        ),
        "Module_in": box(power_x - 42.5, power_y, board_seat - 1.0, 30.0, 32.0, 15.0),
        "Module_out": box(power_x + 42.5, power_y, board_seat - 1.0, 30.0, 32.0, 15.0),
        "Switch_access": box(
            power_x + 15.0, power_y + 17.5, board_seat + 22.0, 12.0, 7.0, 8.0
        ),
    }


def validate(parts):
    check_pen()
    solids = {**parts, **references(), **cable_clearances()}
    for name, shape in solids.items():
        assert shape.isValid() and len(shape.Solids) == 1, name
        for x, y in corners:
            # Independent screws from opposite faces with 0.5 mm washers.
            for screw_z in (-washer_t, height + washer_t - screw_length):
                assert (
                    shape.common(hole(x, y, screw_z, 3, screw_length)).Volume < 1e-5
                ), (name, x, y)
    assert 3 < insert_drill < insert_od
    assert top_z - radio_z - 2 * socket_depth >= 1.19
    for run in (height - top_z, radio_z):
        grip = screw_length - washer_t - run
        assert insert_length < grip < socket_depth - 0.4, grip
    assert (height + 2 * washer_t - 2 * screw_length) > 2.9
    for (n1, a), (n2, b) in combinations(solids.items(), 2):
        if a.BoundBox.intersect(b.BoundBox):
            vol = a.common(b).Volume
            assert abs(vol) < 1e-5, (n1, n2, vol)

    # Verify both the V1 pattern and the alternate 34 mm pattern through the
    # finished seats, including clearance for low-profile screw heads.
    for pitch in (32.18, 34.0):
        for dx, dy in product((-24.5, 24.5), (-pitch / 2, pitch / 2)):
            x, y = power_x + dx, power_y + dy
            screw = hole(x, y, top_z, 2.5, 7).fuse(hole(x, y, top_z + 0.1, 4.7, 1.6))
            assert parts["02_Deck_V3"].common(screw).Volume < 1e-5, (x, y)


def export_stl(name, shape, out):
    assert shape.isValid() and len(shape.Solids) == 1, name
    on_bed = shape.copy()
    on_bed.translate(V(0, 0, -shape.BoundBox.ZMin))
    mesh = MeshPart.meshFromShape(
        Shape=on_bed, LinearDeflection=0.04, AngularDeflection=0.22, Relative=False
    )
    path = out / (name + ".stl")
    mesh.write(str(path))
    # Reload exactly what the slicer sees.
    m = Mesh.Mesh(str(path))
    assert m.isSolid() and m.countComponents() == 1, name
    assert not m.hasNonManifolds() and not m.hasSelfIntersections(), name
    assert m.Volume > 0 and abs(m.Volume / shape.Volume - 1) < 0.001, name
    print(
        f"{name:20s} {m.CountFacets:5d} triangles  {shape.Volume / 1000:6.2f} cm³   {shape.BoundBox.ZLength:5.1f} mm tall"
    )


def export_plate(out, filename, names):
    batch = App.newDocument("Plate")
    for x, name in zip((79.0, 171.0) if len(names) == 2 else (125.0,), names):
        mesh = Mesh.Mesh(str(out / "STL" / (name + ".stl")))
        mesh.translate(x, 125.0, 0.0)
        obj = batch.addObject("Mesh::Feature", "Print")
        obj.Label = name
        obj.Mesh = mesh
    Mesh.export(batch.Objects, str(out / filename))
    App.closeDocument(batch.Name)


def frame():
    return {
        "01_HackRF_base": radio_sled(),
        "02_Deck_V3": compute_deck(),
        "03_Guard": guard(),
        "04_Optional_cradle": bank_cradle(),
    }


def export(out):
    parts = frame()
    validate(parts)
    print(f"Pocket {height - radio_z:.1f} mm, stack {height:.1f} mm")
    stls = out / "STL"
    stls.mkdir(parents=True, exist_ok=True)
    export_stl("00_Fit_gauge", gauge(), stls)
    export_stl("05_Stylus_fit", pen_gauge(parts["02_Deck_V3"]), stls)
    for name, part in parts.items():
        export_stl(name, part, stls)
    export_plate(out, "A_Base_and_guard.3mf", ["01_HackRF_base", "03_Guard"])
    export_plate(out, "B_Deck_V3.3mf", ["02_Deck_V3"])
    export_plate(out, "C_Optional_cradle.3mf", ["04_Optional_cradle"])


if __name__ == "__main__":
    export(Path(sys.argv[1]).resolve())
