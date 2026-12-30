"""Non-printing mechanical references in assembled coordinates, in millimetres.

The interface is an iterable of (part label, #sRGB, shape). Colors and solid
positions are shared by the engineering views and the display renderer.
"""

from math import sin, cos, pi
import Part
from layout import (
    glass_w,
    glass_l,
    hat_w,
    hat_l,
    rim_w,
    rim_l,
    lcd_x,
    lcd_y,
    sd_x,
    sd_mouth,
    sd_tail,
    sd_l,
    sd_w,
    sd_t,
)
from frame import (
    hat_seat,
    glass_z,
    V,
    box,
    hole,
    subtract,
    rtl_x,
    rtl_y,
    rtl_profile,
    sd_z,
    card_paths,
    tray_z,
    board_seat,
    pi_x,
    pi_y,
    pi_holes,
    power_x,
    power_y,
    power_holes,
    bank_l,
    bank_w,
    bank_h,
    floor_t,
    radio_seat,
    radio_holes,
    corners,
    radio_z,
    top_z,
    height,
)
from fasteners import insert_drill, insert_length, washer_t, screw_length

DARK = "#181e23"
STEEL = "#bcc5c9"
GOLD = "#e2a947"
CHIP = "#282d32"
TIN = "#9babad"
WHITE = "#e9e9d8"


def group(shapes):
    return Part.makeCompound(list(shapes))


def fillet(part, axis, r):
    return part.makeFillet(
        r, [e for e in part.Edges if abs(e.tangentAt(0).dot(axis)) > 0.999]
    )


def rounded(x, y, z, w, length, h, r):
    return fillet(box(x, y, z, w, length, h), V(0, 0, 1), r)


def cylinder(x, y, z, d, length, axis):
    return Part.makeCylinder(d / 2, length, V(x, y, z), axis)


def hexprism(x, y, z, af, h):
    r = af / 3**0.5
    pts = [V(x + r * cos(t * pi / 3), y + r * sin(t * pi / 3), z) for t in range(6)]
    return Part.Face(Part.makePolygon(pts + [pts[0]])).extrude(V(0, 0, h))


def rtl_v3():
    """RTL-SDR Blog V3, upright. Model screw crowns in the 71 mm envelope."""
    x, y, z = rtl_x, rtl_y, tray_z
    along = V(0, 1, 0)

    yield "Black anodised extrusion", "#262b31", rtl_profile(y, 68)
    yield "End plates", "#373e46", group(rtl_profile(y + s * 34.5, 1) for s in (-1, 1))
    caps = []
    for s in (-1, 1):
        for side in (-1, 1):
            caps.append(
                cylinder(
                    x + side * 4.5, y + s * 35, z + 13.5 + side * 11, 3, 0.5, V(0, s, 0)
                )
            )
    yield "End screws", DARK, group(caps)
    # USB-A plug with hollow shell and retention apertures.
    usb = box(x, y + 41.5, z + 7.5, 4.5, 13, 12)
    usb = subtract(
        usb,
        [box(x, y + 42, z + 7.8, 3.94, 14, 11.4)]
        + [box(x, y + 43.5, z + 13.5 + side * 3 - 1, 6, 2.2, 2) for side in (-1, 1)],
    )
    yield "USB A shell", STEEL, usb
    yield "USB tongue", WHITE, box(x + 1.08, y + 41, z + 7.94, 1.66, 12, 11.12)
    yield (
        "Gold contacts",
        GOLD,
        group(
            box(x + 0.18, y + 42, z + 13.5 + i - 0.44, 0.14, 9, 0.88)
            for i in (-3.5, -1, 1, 3.5)
        ),
    )

    # External connector silhouette. Threads are represented by relief rings.
    def axial(off, d, length):
        return cylinder(x, y - 35 - off, z + 13.5, d, length, -along)

    nut = hexprism(0, 0, 0, 8, 2.3)
    nut.rotate(V(), V(1, 0, 0), 90)
    nut.translate(V(x, y - 35.5, z + 13.5))
    core = axial(2.8, 5.86, 6.2).cut(axial(7.7, 4.6, 1.5))
    yield (
        "SMA bulkhead",
        GOLD,
        group(
            [axial(0, 9, 0.5), nut, core]
            + [
                axial(3.2 + i * 0.71, 6.34, 0.3).cut(axial(3.2 + i * 0.71, 5.86, 0.3))
                for i in range(8)
            ]
        ),
    )
    yield "SMA dielectric", WHITE, axial(7.7, 4.44, 1).cut(axial(7.7, 1.2, 1.1))
    yield "SMA socket", GOLD, axial(7.7, 1.1, 1).cut(axial(7.8, 0.72, 1))


def pcb(x, y, z, w, length, holes, d):
    plate = rounded(x, y, z, w, length, 1.6, 2.75)
    return subtract(plate, [hole(u, v, z - 1, d, 4) for u, v in holes])


def pads(centers, z, d):
    return group(
        hole(x, y, z, 5.5, 0.05).cut(hole(x, y, z, d, 0.06)) for x, y in centers
    )


def pi5():
    x, y, z = pi_x, pi_y, board_seat
    yield "Pi 5 8 GB", "#247454", pcb(x, y, z, 56, 85, pi_holes, 2.7)
    yield "Mounting pads", GOLD, pads(pi_holes, z + 1.6, 2.7)
    z += 1.6
    ports = []
    mouths = []
    vanes = []
    ss = []
    # Viewed portrait, the Ethernet pair of LEDs is on the GPIO side.
    for i, cx in enumerate((x - 18.9, x - 0.9, x + 17.8)):
        w = 16.2 if i == 0 else 14.5
        a = box(cx, y + 34.0, z, w, 20, 15.8)
        if i == 0:
            a = a.cut(box(cx, y + 41, z + 1, 13.5, 7, 12.4))
            mouths.append(box(cx, y + 38.5, z + 1, 13.3, 1.9, 12.3))
        else:
            for dz in (1.1, 9.1):
                a = a.cut(box(cx, y + 41, z + dz, 13.1, 7, 5.55))
                mouths.append(box(cx, y + 38, z + dz, 13, 0.9, 5.4))
                (ss if i == 1 else vanes).append(
                    box(cx, y + 41, z + dz + 0.7, 12, 4.95, 1.65)
                )
        ports.append(a)
    for pos, w in ((11.2, 9.4), (25.8, 7.4), (39.2, 7.4)):
        cy = y - 42.5 + pos
        a = box(x + 24.8, cy, z, 7.8, w, 3.36)
        ports.append(a.cut(box(x + 28, cy, z + 0.36, 2.6, w - 0.72, 2.64)))
        mouths.append(box(x + 27.1, cy, z + 0.4, 0.76, w - 0.8, 2.56))
    yield "Ethernet USB and video shells", STEEL, group(ports)
    yield "Port cavities", DARK, group(mouths + vanes)
    yield "SuperSpeed", "#2984c0", group(ss)
    yield "GPIO carrier", DARK, box(x - 24.5, y - 10, z, 5.1, 50.8, 2.54)
    yield (
        "40 GPIO pins",
        GOLD,
        group(
            box(x - 24.5 + dx, y - 10 + (i - 9.5) * 2.54, z + 2.54, 0.6, 0.6, 6)
            for i in range(20)
            for dx in (-1.27, 1.27)
        ),
    )
    yield (
        "IC packages",
        CHIP,
        group(
            [
                box(x - 6, y - 12, z, 16, 16, 1.6),
                box(x + 10.7, y - 14, z, 11, 15, 1.2),
                box(x + 5, y + 10, z, 13, 13, 1.4),
                box(x - 12, y + 7, z, 9, 10, 1.3),
                box(x + 17, y - 30, z, 7, 8, 1.4),
            ]
        ),
    )
    yield (
        "BCM2712 and wireless shield",
        TIN,
        group(
            [
                box(x - 6, y - 12, z + 1.6, 14, 14, 0.62),
                box(x - 12, y - 32, z, 13, 12, 2.15),
            ]
        ),
    )
    yield (
        "Ribbon sockets",
        WHITE,
        group(box(x + 21, y + dy, z, 12, 2.5, 4.5) for dy in (6, 15)),
    )
    yield (
        "Passive components",
        "#b2a488",
        group(
            box(x + dx, y + dy + i * 1.7, z, 1.6, 0.8, 0.58)
            for dx, dy in [(-18, 1), (14, 3), (-1, -36), (3, -36), (-18, -16)]
            for i in range(7)
        ),
    )
    # Simplified Pi 5 underside reader envelope from the official STEP.
    reader = box(sd_x, sd_mouth + 5.7, board_seat - 1.45, 11.95, 11.4, 1.45)
    channel = box(sd_x, sd_mouth + 5.15, sd_z - 0.06, sd_w + 0.3, 12.3, sd_t + 0.12)
    reader = reader.cut(channel)
    for path in card_paths():
        assert path.common(reader).Volume < 1e-5
    yield "Card reader", STEEL, reader
    card = rounded(sd_x, sd_tail + sd_l / 2, sd_z, sd_w, sd_l, sd_t, 0.55)
    yield "microSD", "#db5147", card


def geekworm():
    x, y, z = power_x, power_y, board_seat
    yield "Power module", "#1a5285", pcb(x, y, z, 55, 40, power_holes, 2.8)
    yield "Mounting pads", TIN, pads(power_holes, z + 1.6, 2.8)
    z += 1.6
    shells = []
    cavities = []
    for sign, dy, w, h in [(-1, 9, 9.3, 3.5), (1, -7.8, 9.3, 3.5), (1, 7.5, 13.8, 6.7)]:
        x0 = x + 24 * sign
        port = box(x0, y + dy, z, 8.8, w, h)
        port = port.cut(
            box(x0 + 3.75 * sign, y + dy, z + 0.36, 1.5, w - 0.72, h - 0.72)
        )
        shells.append(port)
        cavities.append(box(x0 + 3.3 * sign, y + dy, z + 0.4, 0.55, w - 0.8, h - 0.8))
    yield "USB C in and USB A and C out", STEEL, group(shells)
    yield "Insulators", DARK, group(cavities)
    dc = box(x - 23, y - 6.5, z, 14, 10.5, 11)
    yield (
        "DC jack",
        CHIP,
        dc.cut(cylinder(x - 31, y - 6.5, z + 5.5, 6.2, 10, V(1, 0, 0))),
    )
    yield "DC centre pin", TIN, cylinder(x - 29, y - 6.5, z + 5.5, 2, 8, V(1, 0, 0))
    yield "Slide switch", TIN, box(x + 15, y + 17.5, z, 8, 4, 4.4)
    yield "Actuator", DARK, box(x + 16.5, y + 17.5, z + 4.4, 2.8, 2.5, 2.6)
    yield (
        "Power devices",
        CHIP,
        group(
            box(x + dx, y + dy, z, 6, 6, 4.6) for dx in (-10, 0, 10) for dy in (-6, 6)
        ),
    )
    yield "Fan feed", WHITE, box(x - 15, y - 16.5, z, 6.2, 4.5, 5)
    z += 6.5
    fan = rounded(x - 1, y, z, 30, 30, 7, 2.3).cut(hole(x - 1, y, z, 28, 8))
    hubs = [hole(x - 1, y, z, 5 * 2, 7)]
    fasteners = []
    for i in range(4):
        dx = 12 if i % 2 else -12
        dy = 12 if i // 2 else -12
        hubs.append(hole(x - 1 + dx, y + dy, z - 6.5, 3.5, 6.5))
        fasteners.append(hole(x - 1 + dx, y + dy, z + 7, 3.4, 0.8))
    for i in range(7):
        blade = box(9.25, 0, z + 2, 8, 3.3, 0.8)
        blade.rotate(V(9.25, 0, z + 2.4), V(1, 0, 0), 25)
        blade.rotate(V(), V(0, 0, 1), i * 360 / 7 + 12)
        blade.translate(V(x - 1, y, 0))
        hubs.append(blade)
    yield "30 mm fan frame", DARK, fan
    yield "Fan rotor and legs", "#373b40", group(hubs)
    yield "Fan hardware", STEEL, group(fasteners)


def lcd():
    # Keep the header fully seated. The touch film, rim and PCB have different
    # outlines. The rear PCB does not pass through the visible opening.
    x, y, z = pi_x, pi_y, hat_seat
    socket = box(x - 24.5, y - 10, board_seat + 4.14, 5.5, 50.9, 13.86)
    yield (
        "HAT socket",
        DARK,
        socket.cut(box(x - 24.5, y - 10, board_seat + 4.14, 4.1, 50, 6.5)),
    )
    yield "LCD PCB", "#1b4769", rounded(x, y, z, hat_w, hat_l, 1.6, 1.3)
    yield (
        "Bezel",
        DARK,
        rounded(lcd_x, lcd_y, z + 1.6, rim_w, rim_l, glass_z - 0.7 - z - 1.6, 0.45),
    )
    yield (
        "Touch glass",
        "#0e191f",
        rounded(lcd_x, lcd_y, glass_z - 0.7, glass_w, glass_l, 0.7, 0.35),
    )


def battery():
    # Radius and port treatment are visual approximations inside the measured envelope.
    body = box(0, 0, floor_t, bank_w, bank_l, bank_h)
    body = body.makeFillet(3.6, body.Edges)
    ports = []
    dark = []
    for x, w, h in ((-21, 13.7, 6.4), (-5, 13.7, 6.4), (10, 9.6, 3.6), (23, 9.6, 3.6)):
        z = floor_t + bank_h / 2 - h / 2
        shell = box(x, -bank_l / 2 + 1.5, z, w, 3, h)
        body = body.cut(shell)
        ports.append(
            shell.cut(box(x, -bank_l / 2 + 1, z + 0.36, w - 0.72, 2.2, h - 0.72))
        )
        dark.append(box(x, -bank_l / 2 + 1.6, z + 0.38, w - 0.76, 0.95, h - 0.76))
    yield "NOBIS 90 W", "#343b41", body
    yield "USB rims", TIN, group(ports)
    yield "Port interiors", DARK, group(dark)


def screw_head(x, y, z, d, h):
    return hole(x, y, z, d, h).cut(hexprism(x, y, z + h * 0.5, d * 0.40, h))


def fittings():
    # Inserts are shown *after* installation as rings at their bore size.
    # Actual knurls displace plastic. No thread solids are required.
    yield (
        "Base",
        "Top inserts",
        GOLD,
        group(
            hole(x, y, top_z - insert_length, insert_drill, insert_length).cut(
                hole(x, y, top_z - insert_length, 3.05, insert_length)
            )
            for x, y in corners
        ),
    )
    yield (
        "Base",
        "Dock inserts",
        GOLD,
        group(
            hole(x, y, radio_z, insert_drill, insert_length).cut(
                hole(x, y, radio_z, 3.05, insert_length)
            )
            for x, y in corners
        ),
    )
    for title, points, z, d in (
        ("HackRF", radio_holes, radio_seat, 5.6),
        ("Pi", pi_holes, board_seat, 4.55),
    ):
        yield (
            title,
            "Board screws",
            CHIP,
            group(screw_head(x, y, z + 1.65, d, 1.6) for x, y in points),
        )
    yield (
        "Power",
        "Nuts",
        TIN,
        group(hexprism(x, y, board_seat + 1.65, 4.8, 1.8) for x, y in power_holes),
    )
    for name, z, sign in (("Guard", height, 1), ("Cradle", 0, -1)):
        heads = []
        shafts = []
        washers = []
        for x, y in corners:
            head = screw_head(x, y, washer_t, 5.6, 1.65)
            shaft = hole(x, y, washer_t - screw_length, 3, screw_length)
            washer = hole(x, y, 0, 6.5, washer_t).cut(hole(x, y, 0, 3.2, washer_t))
            for obj in [head, shaft, washer]:
                if sign == -1:
                    obj.rotate(V(), V(1, 0, 0), 180)
                obj.translate(V(0, 0, z))
            heads.append(head)
            shafts.append(shaft)
            washers.append(washer)
        yield name, "M3 x 40 heads", CHIP, group(heads)
        yield name, "M3 x 40 shanks", TIN, group(shafts)
        yield name, "Washers", STEEL, group(washers)


def sma_elbow():
    """Approximate standard SMA plug-to-jack adapter on the V3, pointing left."""
    from frame import rtl_z
    from layout import rtl_face, elbow_x, elbow_y

    # Model the wrench flats and hollow coupling so the V3 thread seats inside.
    body = box(rtl_x, elbow_y, rtl_z - 3.5, 7, 7, 7)
    neck = cylinder(rtl_x, elbow_y + 3.5, rtl_z, 6, 2.1, V(0, 1, 0))
    nut = hexprism(0, 0, 0, 8, 7.5)
    nut.rotate(V(), V(1, 0, 0), -90)
    nut.translate(V(rtl_x, rtl_face - 2.5, rtl_z))
    nut = nut.cut(cylinder(rtl_x, rtl_face - 0.1, rtl_z, 6.6, 6, V(0, 1, 0)))
    stem = cylinder(elbow_x, elbow_y, rtl_z, 5.86, 8.1, V(1, 0, 0))
    yield "SMA 90 degree adapter", GOLD, group([body, neck, nut, stem])
    yield (
        "Side jack threads",
        "#c9933f",
        group(
            cylinder(elbow_x + 0.4 + i * 0.71, elbow_y, rtl_z, 6.34, 0.3, V(1, 0, 0))
            for i in range(8)
        ),
    )


def antenna(upper, folded=False):
    """Illustrative 433 MHz swivel whip. Positions are measured from the jack face."""
    from frame import rtl_z, ant_z
    from layout import ant_x, ant_y, elbow_x, elbow_y, hinge, whip

    origin = V(ant_x, ant_y, ant_z) if upper else V(elbow_x, elbow_y, rtl_z)
    axis = V(0, 1, 0) if upper else V(-1, 0, 0)
    turn = V(1, 0, 0) if upper else V(0, 1, 0)
    arm = turn if folded else axis
    joint = origin + axis * hinge

    def collar(d, start, length):
        return Part.makeCylinder(d / 2, length, origin + axis * start, axis)

    def rod(d, start, length):
        return Part.makeCylinder(d / 2, length, joint + arm * start, arm)

    def ring(d, start, length, bore):
        return collar(d, start, length).cut(collar(bore, start - 0.1, length + 0.2))

    yield "SMA coupling", GOLD, ring(9.4, -5, 6.2, 6.65)
    yield (
        "Knurled nut",
        "#b68738",
        group(ring(9.9, -4.4 + i * 0.85, 0.45, 9.4) for i in range(6)),
    )
    yield (
        "Swivel base",
        "#171b23",
        group(
            [collar(10.2, 1.2, 9), collar(8, 10.2, 5.7), Part.makeSphere(5.1, joint)]
        ),
    )
    yield (
        "Hinge pin",
        STEEL,
        Part.makeCylinder(3.2, 10.6, joint - V(0, 0, 5.3), V(0, 0, 1)),
    )
    yield (
        "Antenna ID bands",
        "#bc8dff" if upper else "#43d2bc",
        group([ring(10.6, 6.2, 1.3, 10.2), ring(10.6, 8.1, 0.55, 10.2)]),
    )
    yield (
        "433 MHz whip",
        "#20252d",
        group(
            [
                rod(8.6, 3, 7),
                Part.makeCone(4.3, 3.0, whip - 13, joint + arm * 10, arm),
                Part.makeSphere(3, joint + arm * (whip - 3)),
            ]
        ),
    )
    yield (
        "Grip rings",
        "#343b45",
        group(rod(9.2, 4.7 + i * 1.35, 0.65) for i in range(4)),
    )
