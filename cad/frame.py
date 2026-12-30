"""Generate the modular DualityRF V2.2 stack using FreeCAD's Python API.

All dimensions in mm. Run under Python with the FreeCAD libraries on sys.path.
See README.md for assembly, hardware and component measurement conventions.
"""

from itertools import combinations, product
from shutil import copyfile
import sys

import FreeCAD as App

# FreeCAD startup clears a global named Path when run as a script.
from pathlib import Path
import Mesh
import MeshPart
import Part
from layout import (
    pi_x,
    pi_y,
    sd_x,
    sd_mouth,
    sd_w,
    sd_l,
    sd_t,
    sd_tail,
    sd_travel,
    sd_window,
    post_height,
    guard_drop,
    pi_stack,
    hat_w,
    hat_l,
    rim_w,
    rim_l,
    lcd_x,
    lcd_y,
    window_w,
    window_l,
    radio_y,
    radio_holes,
    ant_x,
    ant_y,
    rtl_x,
    rtl_y,
    rtl_size,
    rtl_radius,
    rtl_leaf_profile,
    rtl_end_gap,
    rtl_preload,
    rtl_springs,
    elbow_x,
    elbow_y,
    hinge,
    whip,
    pen_x,
    pen_mouth,
    pen_tip,
    pen_length,
    pen_d,
    pen_tail,
    pen_bore,
    pen_depth,
    pen_grip,
    light_grip,
    pen_recess,
    finger_drop,
    finger_run,
    pen_end,
    pen_trials,
)
from fasteners import (
    insert_drill,
    insert_length,
    insert_od,
    socket_depth,
    screw_length,
    washer_t,
)

V = App.Vector

# Positive Y is the USB/Ethernet end. The outside edge is fixed by the bolt grid.
X, Y = 42.0, 75.0
corners = list(product((-38.7, 38.7), (-71.25, 71.25)))
bolt_d = 3.4
# NOBIS 90 W envelope. Allow for both this model and the wider V1 pocket.
bank_w, bank_l, bank_h = 70.0, 137.0, 28.6
bank_space = (max(70.5, bank_w) + 0.6, max(137.5, bank_l) + 0.6, bank_h + 0.8)
radio_size = (75.4, 120.4, 11.4)  # includes the board and assumed components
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
rtl_space = (rtl_size[0] + 1.0, rtl_size[1] + 2 * rtl_end_gap, post_height)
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
sd_z = board_seat - 0.18 - sd_t
hat_seat = board_seat + 18.0
glass_z = board_seat + pi_stack
guard_z = tray_z + rtl_space[2]
height = guard_z + guard_t

pen_z = tray_z + 22.4
rail_height = 26.4  # above the deck floor
ant_z = radio_seat + 1.6 + 0.635
rtl_z = tray_z + 13.5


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


def pen_passage(x, y, z, diameter, length):
    """Octagon circumscribed around the shaft. Short, flat bridge at the crown."""
    r = diameter / 2
    b = r * (2**0.5 - 1)
    section = [(-b, -r), (b, -r), (r, -b), (r, b), (b, r), (-b, r), (-r, b), (-r, -b)]
    return prism([(x + u, y, z + v) for u, v in section], (0, length, 0))


def pen_holder(grip=pen_grip, flex=0.0):
    """Right sill with a bottom entry and open tab, above the cable plugs."""
    left, right = pen_x - 4.3, pen_x + 4.3

    # Cut the cable arches in the side elevation. The flanks print at 45°.
    def side(points):
        return prism([(left - 1, y, tray_z + z) for y, z in points], (10.6, 0, 0))

    def span(x0, x1, y0, y1, z0, z1):
        return box(
            pen_x + (x0 + x1) / 2, (y0 + y1) / 2, tray_z + z0, x1 - x0, y1 - y0, z1 - z0
        )

    rail = chamfered(pen_x, -22, top_z, right - left, 106, top_t + rail_height, 1.3)
    # Slope the two cheeks down beside the raised tab. Keep the mouth rim
    # and the roof of the bore intact. The spring is added after this cut.
    start = pen_mouth + 1.5
    end = pen_mouth + pen_recess
    low = rail_height - finger_drop
    cuts = [
        # Separate bearing surface for the last support above the HDMI leads.
        side([(16, 27), (16, 25), (29, 12), (32, 12), (32, 27)]),
        pen_passage(pen_x, pen_mouth - 1, pen_z, pen_bore, pen_depth + 1),
        # Open recess for the pull fin. Relief under the fin accepts a lug.
        span(-pen_bore / 2, pen_bore / 2, pen_mouth - 1, end, 19.1, 28),
        span(-1.6, 1.6, -76, -54, 18.7, 20.0),
        side(
            [
                (start, rail_height + 1),
                (start, rail_height),
                (start + finger_run, low),
                (end - finger_run, low),
                (end, rail_height),
                (end, rail_height + 1),
            ]
        ),
        # Finger access and spring relief. The floor is joined to the inside wall.
        span(0.9, 5, -76, -62.2, 5.6, 28),
        span(0.9, 5, -76, -69.4, -3, 6.6),
    ]
    for low, high, ceiling in [(-62, -30, 15.2), (-15, -1.7, 12.2), (-0.2, 26.2, 12.2)]:
        run = min((high - low) / 2 - 0.8, 18 - ceiling)
        cuts.append(
            side(
                [
                    (low, -3),
                    (low, ceiling),
                    (low + run, ceiling + run),
                    (high - run, ceiling + run),
                    (high, ceiling),
                    (high, -3),
                ]
            )
        )
    # Three witness ports double as clean-out openings above the bore.
    for y in (-46, -26, -6):
        cuts.append(span(-1, 1, y, y + 11, 24.5, 28))
    # Clearance from the original corner post is provided by the inboard wall.
    rail = subtract(rail, cuts)
    # Keep both lead-ins and the outside profile. Moving only the contact
    # face inward thickens the centre of the leaf and adds preload.
    offset = grip - pen_bore / 2
    back = 3.05
    assert 0.9 < offset < back and back - offset >= 1.2 - 1e-6
    profile = [
        (2.95, -68.5),
        (offset, -66.8),
        (offset, -65.2),
        (2.95, -63.5),
        (4.15, -63.5),
        (back, -65.2),
        (back, -66.8),
        (4.15, -68.5),
    ]
    # For the travel check only, lean the whole leaf out from its fixed root.
    # flex is the lateral displacement at shaft height, not a force estimate.
    root = tray_z + 5.5
    leaf = prism(
        [(pen_x + x, y, root) for x, y in profile],
        (flex * 18.9 / (pen_z - root), 0, 18.9),
    )
    return join(rail, [leaf])


def pen_gauge():
    """Short bridge samples. One to four marks identify ascending bore sizes."""
    part = chamfered(0, 0, 0, 42, 16, 8.4, 1)
    cuts = []
    for i, d in enumerate(pen_trials):
        x = (i - 1.5) * 10
        cuts.append(pen_passage(x, -9, 4.2, d, 18))
        for j in range(i + 1):
            cuts.append(box(x + (j - i / 2) * 1.8, -5.7, 7.8, 0.9, 2.4, 1))
    return subtract(part, cuts)


def clip_gauge(grip=pen_grip):
    """The actual mouth and leaf with a short, flat support under the exit."""
    marks = {light_grip: 1, pen_grip: 2}[grip]
    end = pen_holder(grip).common(box(pen_x, -61, top_z - 1, 12, 28, 32))
    sample = join(end, [box(pen_x, -54.5, top_z, 8.6, 15, 20.4)])
    # Recessed marks on the disposable support stay clear of the spring.
    return subtract(
        sample,
        [
            box(pen_x + 4.3, -54.5 + (i - (marks - 1) / 2) * 3, top_z + 5, 1.6, 1.4, 7)
            for i in range(marks)
        ],
    )


def pen_reference():
    """Measured envelope with illustrative fin length, taper and locating lug."""
    axis = V(0, 1, 0)
    origin = V(pen_x, pen_end, pen_z)
    shaft = Part.makeCylinder(pen_d / 2, pen_length - 10, origin, axis)
    tip = Part.makeCone(pen_d / 2, 0.6, 10, origin + axis * (pen_length - 10), axis)
    fin = prism(
        [
            (pen_x - 1, pen_end + y, pen_z + h)
            for y, h in [
                (0, 1),
                (0, 3.8),
                (1.6, pen_tail - pen_d / 2),
                (13, pen_tail - pen_d / 2),
                (15, 3.5),
                (15, 1),
            ]
        ],
        (2, 0, 0),
    )
    lug = Part.makeSphere(0.8, V(pen_x, pen_end + 5.4, pen_z - 2.2))
    return join(shaft, [tip, fin, lug])


def check_pen(grip=pen_grip):
    assert pen_bore > pen_d > grip
    assert pen_end - pen_mouth > 2
    # Leave support above the shaft centreline and reach the tab before
    # the slopes meet. The spring remains taller than the lowered cheeks.
    assert 0 < 2 * finger_run < pen_recess - 1.5
    assert pen_z < tray_z + rail_height - finger_drop < tray_z + 24.4
    # At full deflection the ramp lip just clears the centred barrel.
    loaded = pen_holder(grip, flex=(pen_d + pen_bore) / 2 - grip + 0.02)
    pen = pen_reference()
    assert pen.isValid() and pen.BoundBox.YMin >= pen_mouth
    # A fingernail can reach the inner end of the stowed fin from the side.
    access = box(pen_x + 4, pen_end + 13, pen_z + 2.5, 6, 4, 3.2)
    assert loaded.common(access).Volume < 1e-5
    barrel = Part.makeCylinder(
        pen_d / 2, 2 * pen_length, V(pen_x, pen_tip, pen_z), V(0, -1, 0)
    )
    tail = box(
        pen_x, pen_end - pen_length / 2 + 9, pen_z - 3.1, 2.6, pen_length + 18, 8.9
    )
    for label, item in {
        **references(),
        **cable_clearances(),
        "Guard": guard(),
        "Loaded rail": loaded,
    }.items():
        for sweep in (pen, barrel, tail):
            if item.BoundBox.intersect(sweep.BoundBox):
                assert item.common(sweep).Volume < 1e-5, label
    contact = pen_holder(grip).common(pen)
    assert contact.Volume > 0
    assert contact.BoundBox.YMin >= -68.5 and contact.BoundBox.YMax <= -63.5


def rtl_profile(y, length):
    """V3 extrusion. The top corner is the bearing surface for both clips."""
    case = box(rtl_x, y, tray_z, rtl_size[0], length, rtl_size[2])
    return case.makeFillet(
        rtl_radius, [e for e in case.Edges if abs(e.tangentAt(0).y) > 0.999]
    )


def rtl_leaf(y, flex=0.0):
    """Replace a vent rib with a ramped spring. Positive flex opens the jaw."""
    side = rtl_x - rtl_size[0] / 2
    profile = rtl_leaf_profile(flex)
    return prism([(side + x, y - 2.5, tray_z + z) for x, z in profile], (0, 5, 0))


def rtl_stop(y):
    """Fixed pads opposite the two clips centre the V3 on its connectors."""
    x = rtl_x + rtl_size[0] / 2
    h = post_height
    return prism(
        [
            (x + dx, y - 2.5, tray_z + z)
            for dx, z in [(0, 4), (0, h - 1), (0.5, h - 0.5), (0.5, 4)]
        ],
        (0, 5, 0),
    )


def compute_deck(grip=pen_grip, rtl_flex=0.0):
    # Add a two-sided cage along the GPIO edge. End ledges retain the dongle
    # without crossing the connector centreline. The guard keeps it captive.
    w, length, h = rtl_space
    right = rtl_x + w / 2 + 1.4
    left = -X
    cage = box((right + left) / 2, rtl_y, tray_z, right - left, 76.0, h)
    shell = [cage, pen_holder(grip)] + posts(tray_z, h)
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
        box(rtl_x, rtl_y, tray_z + 3.8, 12.4, length + 6.0, h + 1),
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
    for y in rtl_springs:
        cuts.append(box(left + 3, y, tray_z + 4, 8, 6, h))
    # The card window replaces the nearest pair of vents on each board.
    # Preserve the centre spine outside the opening and both rows of risers.
    cuts.append(polygon(sd_window, top_z - 1, top_t + 2))
    for i in range(1, 6):
        cuts.extend(louvers(-12 + i * 11.8, pi_x, 6, 19, 4.0, top_z - 1, top_t + 2))
    for i in range(2):
        cuts.extend(
            louvers(-63 + i * 10.4, power_x, 5.2, 19, 3.6, top_z - 1, top_t + 2)
        )
    for i in range(4):
        cuts.append(
            chamfered(rtl_x, rtl_y - 24 + 16 * i, top_z - 1, 8, 10, top_t + 2, 1.5)
        )
    return join(
        drill(subtract(part, cuts)),
        [piece for y in rtl_springs for piece in (rtl_leaf(y, rtl_flex), rtl_stop(y))],
    )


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


def screen_opening():
    """Lead-in on the underside, straight visible walls and free glass edges."""

    def profile(z, extra):
        a, b = window_w / 2 + extra, window_l / 2 + extra
        c = 0.5 + extra / 2
        xy = [
            (a - c, b),
            (-a + c, b),
            (-a, b - c),
            (-a, -b + c),
            (-a + c, -b),
            (a - c, -b),
            (a, -b + c),
            (a, b - c),
        ]
        pts = [V(lcd_x + x, lcd_y + y, z) for x, y in xy]
        return Part.makePolygon(pts + pts[:1])

    return Part.makeLoft(
        [profile(guard_z, 0.8), profile(guard_z + 0.8, 0), profile(height + 1, 0)],
        True,
        True,
    )


def pi_spacer(lift=guard_drop):
    """Only for an old deck with 28 mm corner posts, one per Pi screw."""
    return hole(0, 0, 0, 5.8, lift).cut(hole(0, 0, -1, 2.9, lift + 2))


def guard():
    z, h = guard_z - 1, guard_t + 2
    cuts = [screen_opening()]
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


def rtl_gauge(deck):
    """Crop the actual vented bay, including the end stops and both springs."""
    right = rtl_x + rtl_space[0] / 2 + 1.4
    return deck.common(
        box((right - X) / 2, rtl_y, top_z, right + X, 76, top_t + post_height)
    )


def check_rtl(deck, case):
    # Only the two cam faces should interfere at rest. Test a seated receiver
    # with deflected clips and the entire vertical insertion path with them open.
    contacts = sorted(deck.common(case).Solids, key=lambda a: a.CenterOfMass.y)
    for y, patch in zip(rtl_springs, contacts, strict=True):
        assert abs(patch.CenterOfMass.y - y) < 1e-5
        assert patch.BoundBox.ZMin > tray_z + rtl_size[2] - rtl_radius
        leaf = rtl_leaf(y, rtl_preload)
        assert leaf.common(case).Volume < 1e-5 and leaf.distToShape(case)[0] < 1e-5
    seated = compute_deck(rtl_flex=rtl_preload)
    assert seated.common(case).Volume < 1e-5
    assert guard_z - case.BoundBox.ZMax >= 0.5 - 1e-6
    opened = compute_deck(rtl_flex=1.3)
    sweep = box(rtl_x, rtl_y, tray_z, rtl_size[0], rtl_size[1], 2 * post_height)
    assert opened.common(sweep).Volume < 1e-5
    assert opened.optimalBoundingBox(False).XMin >= -X - 1e-5
    for d in (-1, 1):
        shifted = case.copy()
        shifted.translate(V(0, d * (rtl_end_gap + 0.05), 0))
        assert seated.common(shifted).Volume > 0


def card_paths():
    # With the deck lifted, slide toward the Geekworm board, then down through
    # the floor. Keep the centre accessible to a fingertip or nail throughout.
    withdrawn = sd_tail - sd_travel
    assert withdrawn + sd_l < sd_mouth
    slide = box(
        sd_x, withdrawn + (sd_l + sd_travel) / 2, sd_z, sd_w, sd_l + sd_travel, sd_t
    )
    drop = box(
        sd_x,
        withdrawn + sd_l / 2,
        top_z - 1,
        sd_w + 2,
        sd_l + 2,
        sd_z + sd_t - top_z + 1,
    )
    reach = box(sd_x, sd_mouth - 9.5, top_z - 1, 17, 18, sd_z - top_z + 1)
    return slide, drop, reach


def references():
    """Conservative fit blocks for the validation pass. Never exported as printable parts."""
    return {
        "Bank": box(0, 0, floor_t, bank_w, bank_l, bank_h),
        "HackRF": box(0, radio_y, radio_seat, *radio_size),
        "Pi5": box(pi_x, pi_y, board_seat, 56.0, 85.0, 18.0),
        "Power": box(power_x, power_y, board_seat, *power_size),
        "HAT PCB": box(pi_x, pi_y, hat_seat, hat_w, hat_l, 1.6),
        "LCD": box(
            lcd_x, lcd_y, hat_seat + 1.6, rim_w, rim_l, glass_z - hat_seat - 1.6
        ),
        "RTL": rtl_profile(rtl_y, rtl_size[1]),
    }


def cable_clearances():
    """Simple keep-outs used only for clearance checks. Plug mouldings vary."""
    # Compact elbow between the V3 and the power input. The straight whip
    # extends left. Its alternative hinged position runs along the outside.
    sma = Part.makeCylinder(
        5.3, rtl_y - 35.5 - elbow_y + 4, V(rtl_x, rtl_y - 35.5, rtl_z), V(0, -1, 0)
    )
    elbow = Part.makeCylinder(
        5.4, rtl_x - elbow_x + hinge + whip, V(rtl_x, elbow_y, rtl_z), V(-1, 0, 0)
    )
    upper = Part.makeCylinder(
        5.6, hinge + whip + 5, V(ant_x, ant_y - 5, ant_z), V(0, 1, 0)
    )
    return {
        "RTL_USB": box(rtl_x, rtl_y + 59.5, tray_z + 4.5, 11.8, 48.0, 18.0),
        "RTL_SMA": sma.fuse(elbow),
        "Bank_ports": box(0, -81.0, 6.0, 59.0, 24.0, 21.0),
        "Radio_ports_A": box(0, radio_y - 75.2, radio_seat - 3.2, 63.0, 30.0, 13.0),
        "HackRF_ANT": upper,
        "HackRF_buttons": box(19, radio_y + 75.2, radio_seat, 25, 30, 10),
        # External plugs start at the jack faces, 44 mm above the Pi centre.
        "Pi_USB_Ethernet": box(7.5, pi_y + 56.0, board_seat + 1.6, 53.0, 24.0, 16.8),
        "Pi_USB_C": box(
            pi_x + 40.0, pi_y - 42.5 + 11.2, board_seat - 1.0, 24.0, 13.0, 9.0
        ),
        "Pi_HDMI": box(
            pi_x + 40.0, pi_y - 42.5 + 32.5, board_seat - 1.0, 24.0, 26.0, 9.0
        ),
        "Module_in": box(power_x - 42.5, power_y, board_seat - 1.0, 30.0, 32.0, 15.0),
        "Module_out": box(power_x + 42.5, power_y, board_seat - 1.0, 30.0, 32.0, 12.0),
        "Switch_access": box(
            power_x + 15.0, power_y + 17.5, board_seat + 22.0, 12.0, 7.0, 8.0
        ),
    }


def check_antennas(solids):
    """Bound the entire outward quarter-turn of each arm, including its tip."""
    # Lower-left corner of the upper arm's sweep is the swivel. Its bounding
    # square covers both endpoint poses and all the in-between angles. Ditto
    # for the left whip, alongside the receiver. Include 5.5 mm on all sides.
    span = whip + 11
    upper = box(ant_x + whip / 2, ant_y + hinge + whip / 2, ant_z - 5.5, span, span, 11)
    side = box(
        elbow_x - hinge - whip / 2, elbow_y + whip / 2, rtl_z - 5.5, span, span, 11
    )
    assert not upper.BoundBox.intersect(side.BoundBox)
    # The folded upper arm crosses the *finger reach*, not the buttons.
    # Check the real switch tips separately. Use the upright pose for DFU.
    switches = box(19, radio_y + 62, radio_seat, 25, 4, 10)
    assert not upper.BoundBox.intersect(switches.BoundBox)
    for arm, socket in [(upper, "HackRF_ANT"), (side, "RTL_SMA")]:
        for label, item in solids.items():
            if label not in (socket, "HackRF_buttons") and item.BoundBox.intersect(
                arm.BoundBox
            ):
                assert arm.common(item).Volume < 1e-5, label


def validate(parts):
    check_pen()
    solids = {**parts, **references(), **cable_clearances()}
    check_antennas(solids)
    # Give the touch assembly room to float through the entire opening.
    surround = parts["03_Guard"]
    assert abs(glass_z - height) < 0.001
    assert surround.distToShape(solids["LCD"])[0] >= 0.5
    assert surround.distToShape(solids["HAT PCB"])[0] >= 0.5
    # Four corner pillars and the cage must sit in exactly the same plane.
    deck = parts["02_Deck_V3"]
    for path in card_paths():
        for name in ("02_Deck_V3", "Pi5", "Power"):
            assert solids[name].common(path).Volume < 1e-5, name
    check_rtl(deck, solids["RTL"])
    assert abs(deck.optimalBoundingBox(False).ZMax - guard_z) < 1e-5
    for x, y in corners:
        seat = hole(x, y, guard_z - 0.2, 5.6, 0.2).cut(hole(x, y, guard_z - 1, 3.5, 2))
        assert seat.cut(deck).Volume < 1e-5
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
    # Both screw tips stay clear of the 1.2 mm web, including 0.4 mm
    # allowance at each blind end. Nominal screw-to-screw gap is 2.5 mm.
    web = top_z - radio_z - 2 * socket_depth
    assert height + 2 * washer_t - 2 * screw_length > web + 2 * 0.4
    for (n1, a), (n2, b) in combinations(solids.items(), 2):
        if {n1, n2} == {"02_Deck_V3", "RTL"}:
            continue  # check_rtl accounts for the two flexible contacts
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
    bounds = shape.optimalBoundingBox(False)
    on_bed.translate(V(0, 0, -bounds.ZMin))
    mesh = MeshPart.meshFromShape(
        Shape=on_bed,
        LinearDeflection=0.04,
        AngularDeflection=0.10 if shape.Volume < 100 else 0.22,
        Relative=False,
    )
    path = out / (name + ".stl")
    mesh.write(str(path))
    # Reload exactly what the slicer sees.
    m = Mesh.Mesh(str(path))
    assert (
        abs(m.BoundBox.ZMin) < 1e-4 and abs(m.BoundBox.ZLength - bounds.ZLength) < 1e-4
    ), name
    assert m.isSolid() and m.countComponents() == 1, name
    assert not m.hasNonManifolds() and not m.hasSelfIntersections(), name
    assert m.Volume > 0 and abs(m.Volume / shape.Volume - 1) < 0.001, name
    print(
        f"{name:20s} {m.CountFacets:5d} triangles  {shape.Volume / 1000:6.2f} cm³   {bounds.ZLength:5.1f} mm tall"
    )


def export_plate(out, filename, names):
    batch = App.newDocument("Plate")
    xs = (79.0, 171.0) if len(names) == 2 else (125.0,)
    if len(names) == 4:
        xs = (110.0, 120.0, 130.0, 140.0)
    if filename == "D_Stylus_tests.3mf":
        xs = (116.0, 150.0)
    if filename == "G_Clip_comparison.3mf":
        xs = (115.0, 135.0)
    for x, name in zip(xs, names, strict=True):
        mesh = Mesh.Mesh(str(out / "STL" / (name + ".stl")))
        center = mesh.BoundBox.Center
        mesh.translate(x - center.x, 125.0 - center.y, 0.0)
        obj = batch.addObject("Mesh::Feature", "Print")
        obj.Label = name
        obj.Mesh = mesh
    Mesh.export(batch.Objects, str(out / filename))
    App.closeDocument(batch.Name)


def frame(rtl_flex=0.0):
    return {
        "01_HackRF_base": radio_sled(),
        "02_Deck_V3": compute_deck(rtl_flex=rtl_flex),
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
    export_stl("05_Stylus_fit", pen_gauge(), stls)
    check_pen(light_grip)
    export_stl("06_Stylus_clip", clip_gauge(light_grip), stls)
    export_stl("07_Pi_spacer", pi_spacer(), stls)
    export_stl("08_Stylus_clip_firm", clip_gauge(), stls)
    export_stl("10_V3_clip_test", rtl_gauge(parts["02_Deck_V3"]), stls)
    for name, part in parts.items():
        export_stl(name, part, stls)
    # Keep the previously distributed two-mark filename identical to plate B.
    copyfile(stls / "02_Deck_V3.stl", stls / "09_Deck_V3_firm.stl")
    export_plate(out, "A_Base_and_guard.3mf", ["01_HackRF_base", "03_Guard"])
    export_plate(out, "B_Deck_V3.3mf", ["02_Deck_V3"])
    export_plate(out, "C_Optional_cradle.3mf", ["04_Optional_cradle"])
    export_plate(out, "D_Stylus_tests.3mf", ["05_Stylus_fit", "08_Stylus_clip_firm"])
    export_plate(out, "E_Pi_spacers.3mf", ["07_Pi_spacer"] * 4)
    export_plate(out, "F_Guard_only.3mf", ["03_Guard"])
    export_plate(
        out, "G_Clip_comparison.3mf", ["06_Stylus_clip", "08_Stylus_clip_firm"]
    )


if __name__ == "__main__":
    export(Path(sys.argv[1]).resolve())
