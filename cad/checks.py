"""Fit checks for both power configurations, including service paths."""

from itertools import combinations

import chassis as c
import frame as f
import layout as v2
import models
from frame import box, hole


def clear(a, b, label):
    if a.BoundBox.intersect(b.BoundBox):
        volume = abs(a.common(b).Volume)
        if volume > 1e-5:
            raise ValueError(f"{label}: {volume:.6f} mm3 overlap")


def access():
    """Conservative plug shrouds for the short leads. No cable bend assumed."""
    z = f.tray_z
    paths = f.cable_clearances()
    return {
        "HackRF ports": paths["Radio_ports_A"],
        "Reset and DFU": paths["HackRF_buttons"],
        "NOBIS ports": paths["Bank_ports"],
        "RTL USB": c.move(paths["RTL_USB"], c.rtl_dx),
        "RTL SMA": c.move(paths["RTL_SMA"], c.rtl_dx),
        "Pi USB and ethernet": box(0, 81, z + 4, 53.0, 26, 18),
        "Pi USB C": box(45, -8.3, z + 2.8, 32, 12.5, 9.0),
        "Pi video": box(45, 13, z + 2.8, 32, 26, 9.0),
        "PD in": box(45, c.power_y - 9, z + 2.8, 32, 11.6, 9),
        "DC barrel": box(46, c.power_y + 6.5, z + 4.5, 32, 12, 12),
        "USB A out": box(-45, c.power_y - 7.5, z + 2.8, 32, 17, 12),
        "USB C out": box(-45, c.power_y + 7.8, z + 2.8, 32, 11.6, 9),
        "Switch tool": box(*c.switch, z + 12.4, 12, 5, 27),
    }


def check_full_pi(pi5, ribbon, deck):
    # The portable Pi model omits thousands of tiny passives. Bound every
    # source solid against the floor, actual pillars and cable corridor.
    pillars = [hole(x, y, f.tray_z, 5.8, f.board_riser) for x, y in c.pi_holes]
    reach = box(0, 24.5, f.tray_z + 2, 60, 90, 20)
    intrusion = deck.common(reach)
    # Restrict the tests to genuine intrusions into the Pi envelope.
    intrusion = intrusion.cut(pillars)
    for i, shape in enumerate(pi5):
        b = shape.BoundBox
        assert all(
            getattr(b, axis + "Min") >= getattr(reach.BoundBox, axis + "Min") - 1e-5
            and getattr(b, axis + "Max") <= getattr(reach.BoundBox, axis + "Max") + 1e-5
            for axis in "XYZ"
        ), (i, b)
        for obj in [*pillars, *intrusion.Solids]:
            if b.intersect(obj.BoundBox) and b.ZMin < obj.BoundBox.ZMax - 1e-5:
                clear(shape, obj, f"Pi part {i} vs pillar")
        if b.ZMax > ribbon.BoundBox.ZMin:
            clear(shape, ribbon, f"Pi part {i} vs flex")
    print("Pi source solids", len(pi5), flush=True)


def validate(items, prints, seated, lcd, pi5):
    deck, guard = seated["02_DSI_deck"], prints["03_DSI_guard"]
    for name, sh in prints.items():
        assert sh.isValid() and len(sh.Solids) == 1, name
    for (a, first), (b, second) in combinations(prints.items(), 2):
        clear(first, second, a + " vs " + b)
    for x, y in f.corners:
        for name, shape in prints.items():
            for start in (-f.washer_t, c.land_z + f.washer_t - f.screw_length):
                clear(
                    shape, hole(x, y, start, 3, f.screw_length), name + " stack screw"
                )
        seat = hole(x, y, f.guard_z, 5.6, f.guard_t).cut(
            hole(x, y, f.guard_z, 3.5, f.guard_t)
        )
        assert seat.cut(guard).Volume < 1e-5
    for run in (c.land_z - f.top_z, f.radio_z):
        depth = f.screw_length - f.washer_t - run
        assert f.insert_length < depth < f.socket_depth - 0.4
    for x, y in c.bosses:
        clear(deck, hole(x, y, f.top_z - 1, 2.5, 27), "LCD screw")
        clear(deck, hole(x, y, f.top_z - 20, 4.7, 20 + c.head_depth), "LCD screw head")
        mount = min(
            lcd[381:389],
            key=lambda s: s.CenterOfMass.distanceToPoint(f.V(x, y, c.lcd_foot)),
        )
        bb = mount.optimalBoundingBox(False)
        assert abs(bb.Center.x - x) + abs(bb.Center.y - y) < 0.001
        assert abs(bb.ZMin - c.lcd_foot) < 0.001
    bite = f.top_z + c.head_depth + c.lcd_screw - c.lcd_foot
    assert 2.5 < bite < 3.5
    assert abs(lcd[1].BoundBox.ZMax - c.guard_top + 0.1) < 0.001
    for i in [0, 1, 2]:
        clearance = guard.distToShape(lcd[i])[0]
        print(f"Guard to LCD solid {i}: {clearance:.3f} mm", flush=True)
        assert clearance > 0.49
    for n, path in access().items():
        for name, solid in seated.items():
            clear(solid, path, n + " vs " + name)
        for i in (0, 1, 2, *range(381, 391)):
            clear(lcd[i], path, n + " vs LCD")
    for p in f.card_paths():
        path = c.move(p, c.pi_dx)
        clear(path, deck, "Card vs deck")
        for name, _, sh in items["Power"]:
            clear(path, sh, "Card vs " + name)
    # Retain exactly two engaged leaves and enough travel for vertical removal.
    case = c.move(f.rtl_profile(v2.rtl_y, 71), c.rtl_dx)
    assert len(prints["02_DSI_deck"].common(case).Solids) == 2
    clear(deck, case, "Receiver seated")
    clear(
        c.deck(1.3),
        box(c.rtl_x, v2.rtl_y, f.tray_z, 13.5, 71, 55),
        "Receiver insertion",
    )
    # These are conservative swept boxes for the two outward quarter turns.
    span = v2.whip + 11
    upper = box(
        v2.ant_x + v2.whip / 2,
        v2.ant_y + v2.hinge + v2.whip / 2,
        f.ant_z - 5.5,
        span,
        span,
        11,
    )
    side = box(
        v2.elbow_x + c.rtl_dx - v2.hinge - v2.whip / 2,
        v2.elbow_y + v2.whip / 2,
        f.rtl_z - 5.5,
        span,
        span,
        11,
    )
    clear(upper, side, "Antenna sweeps")
    for name, sh in seated.items():
        clear(upper, sh, name + " vs upper whip")
        clear(side, sh, name + " vs left whip")
    check_full_pi(pi5, items["Ribbon"][0][2], deck)
    print(f"Travel and tool paths checked, LCD engagement {bite:.2f} mm", flush=True)
    models.verify(items, seated)
