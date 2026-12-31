"""DualityRF V3 • flat 4.3-inch DSI screen, shared V2.2 lower stack.

Run via build.py with the legacy CAD modules on sys.path. Units are mm.
Coordinates and height datums come from the V2.2 assembly.
"""

from itertools import product

import frame as f
import layout as v2
from frame import V, box, chamfered, hole, join, polygon, slot, subtract

# Keep the Pi USB end at +Y, centre the board, and turn the power module
# so the LCD no longer covers the switch. Translate the entire RTL system.
pi_dx = -v2.pi_x
power_y = -47.0
rtl_dx = -20.0
rtl_x = v2.rtl_x + rtl_dx
pi_holes = [(x + pi_dx, y) for x, y in f.pi_holes]
power_holes = [(f.power_x - x, power_y + f.power_y - y) for x, y in f.power_holes]
switch = (-15, power_y - 17.5)

# The Waveshare file origin is the centre of the pixels, not the board.
# Rz(+90) puts its socket at the -Y end. Reference the 106 x 68 PCB centre.
panel_y = 19.9
pixels = (-2.37, panel_y)
window = (69.8, 107.6)
# Boss and lens positions taken from planar faces of the vendor STEP.
screen_z = f.tray_z + 35.1
lcd_foot = screen_z - 4.8 - 7.34000102  # retain STEP precision at coincident faces
bosses = list(product((-30.90, 30.90), (panel_y - 49.65, panel_y + 49.65)))
head_depth = 2.9
lcd_screw = 25.0
guard_top = screen_z + 0.1
# Leave the clamping lands at their original height so the M3 x 40 stack
# and the blind sockets on both ends of each base post stay unchanged.
land_z = f.height
wing_edge = rtl_dx - f.X
wing = [
    (-40, -15),
    (-46, -9),
    (wing_edge + 2, -9),
    (wing_edge, -7),
    (wing_edge, 65),
    (wing_edge + 2, 67),
    (-43, 67),
    (-40, 70),
]


def move(shape, x=0, y=0, z=0, angle=0):
    piece = shape.copy()
    if angle:
        piece.rotate(V(), V(0, 0, 1), angle)
    piece.translate(V(x, y, z))
    return piece


def power(shape):
    return move(shape, f.power_x, power_y + f.power_y, angle=180)


def receiver(flex):
    """Reuse the actual V2.2 cage, end stops, spring contacts and vents."""
    bounds = box(-31, v2.rtl_y, f.tray_z, 23, 76.2, 28)
    cage = f.compute_deck(rtl_flex=flex).common(bounds)
    # Trim the outer two corners of the plinth to follow the wing.
    return move(cage, rtl_dx).common(polygon(wing, f.tray_z, 28))


def deck(flex=0):
    z, t = f.top_z, f.top_t
    floor = f.plate(z, t)
    # Lift the DC barrel opening locally without cutting into the pen bore.
    rail = subtract(
        f.pen_holder(),
        [
            box(f.pen_x, -40.5, z - 1, 11, 15, t + 18.5),
            box(f.pen_x, -56, z - 1, 11, 12.6, t + 13),
        ],
    )
    add = [polygon(wing, z, t), rail, receiver(flex), *f.posts(f.tray_z, f.post_height)]
    cuts = [move(polygon(v2.sd_window, z - 1, t + 2), pi_dx)]
    for x, y in pi_holes:
        add.append(hole(x, y, f.tray_z, 5.8, f.board_riser))
        cuts.append(hole(x, y, z + 1, f.top_pilot, 6))
    for x, y in power_holes:
        add.append(slot(x, y, f.tray_z, 6, 2.2, f.board_riser))
        cuts.extend([slot(x, y, z - 1, 2.9, 2.2, 9), slot(x, y, z - 1, 5.4, 2.2, 2.8)])
    for x, y in bosses:
        # Flat on the lower pair clears the edge of the power PCB.
        riser = hole(x, y, f.tray_z, 6.4, lcd_foot - f.tray_z)
        foot = hole(x, y, f.tray_z, 7.6, 2.8)
        pillar = join(riser, [foot])
        if y < 0:
            pillar = pillar.cut(box(0, y, f.tray_z + 3, 56.0, 10, 25))
        add.append(pillar)
        cuts += [hole(x, y, z - 1, 3.0, 28), hole(x, y, z - 1, 5.45, head_depth + 1)]
    for i in range(5):
        cuts.extend(f.louvers(-0.2 + i * 11.8, 0, 6, 19, 4, z - 1, t + 2))
    for i in range(2):
        cuts.extend(f.louvers(power_y - 17 + i * 10.4, 0, 5.2, 19, 3.6, z - 1, t + 2))
    for i in range(4):
        cuts.append(chamfered(rtl_x, v2.rtl_y - 24 + 16 * i, z - 1, 8, 10, t + 2, 1.5))
    return f.drill(subtract(join(floor, add), cuts))


def guard():
    z = f.guard_z
    h = guard_top - z
    # Open-sided rebates let the washer bear on the original 2.2 mm land.
    # The rest of the rim is full depth and follows the lens to its face.
    part = join(f.plate(z, h), [polygon(wing, z, f.guard_t)])
    cuts = [chamfered(0, panel_y, z - 1, *window, h + 2, 0.45)]
    for sx, sy in product((-1, 1), repeat=2):
        cuts.append(
            polygon(
                [
                    (sx * x, sy * y)
                    for x, y in [(33, 76), (33, 69), (36.0, 66), (44, 66), (44, 76)]
                ],
                land_z,
                h,
            )
        )
    for i in range(10):
        y = v2.rtl_y - 33.5 + 6.7 * i
        cuts.append(
            polygon(
                [
                    (rtl_x + u, y + v)
                    for u, v in [(-7, 0), (6, 3.9), (6, 7.2), (-7, 3.3)]
                ],
                z - 1,
                h + 2,
            )
        )
    # Fan grille and separate switch port. Leave material around the screw lands.
    for i in range(5):
        cuts.extend(f.louvers(-60 + i * 4.7, 0, 2.65, 34, 3.3, z - 1, h + 2))
    cuts.append(chamfered(*switch, z - 1, 16, 8.5, h + 2, 1.4))
    # Shallow, recessed V2 stencil. Shift the wordmark clear of the switch.
    x = -5.3
    for ch in "DUALITYRF":
        if ch == "R":
            x += 1.3
        for path in f.GLYPHS[ch]:
            cuts.append(
                polygon(
                    [(x + u * 0.55, -70 + v * 0.55) for u, v in path],
                    guard_top - 0.85,
                    1,
                )
            )
        x += 0.55 * (3.3 if ch == "I" else 7.7)
    for i in range(3):
        x = -31 + i * 2.7
        cuts.append(
            polygon(
                [(x, -70), (x + 1.55, -70), (x + 3, -65), (x + 1.45, -65)],
                guard_top - 0.85,
                1,
            )
        )
    return subtract(
        part, cuts + [hole(x, y, z - 1, f.bolt_d, h + 2) for x, y in f.corners]
    )


def frame(flex=0):
    return {
        "01_HackRF_base": f.radio_sled(),
        "02_DSI_deck": deck(flex),
        "03_DSI_guard": guard(),
        "04_Optional_cradle": f.bank_cradle(),
    }
