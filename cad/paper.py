"""One-to-one A4 ordering template. Black dots are the existing corner screws."""

import build
import cairo
import sys
from math import pi

c, f, v2 = build.c, build.f, build.v2
unit = 72.0 / 25.4
pdf = cairo.PDFSurface(sys.argv[1], 210 * unit, 297 * unit)
g = cairo.Context(pdf)
g.scale(unit, unit)
g.set_line_width(0.28)
g.set_line_join(cairo.LINE_JOIN_ROUND)
ink, purple, teal = "232136", "6639ae", "086e70"
gray, light = "635f72", "f0ecf9"


def color(rgb):
    g.set_source_rgb(*(v / 255 for v in bytes.fromhex(rgb)))


def text(x, y, msg, size=3, fg=ink, bold=False, align=0):
    color(fg)
    g.select_font_face("DejaVu Sans", 0, int(bold))
    g.set_font_size(size)
    g.move_to(x - align * g.text_extents(msg).x_advance, y)
    g.show_text(msg)


def path(points, stroke=ink, fill=None):
    g.move_to(*points[0])
    for xy in points[1:]:
        g.line_to(*xy)
    if fill:
        g.close_path()
        color(fill)
        g.fill_preserve()
    color(stroke)
    g.stroke()


def circle(x, y, r, border=ink, fill="ffffff"):
    color(fill)
    g.arc(x, y, r, 0, 2 * pi)
    g.fill_preserve()
    color(border)
    g.stroke()


cx, cy = 111.15, 123


def rect(x, y, w, h, fill, border=ink, bevel=0):
    a, b = w / 2, h / 2
    pts = [
        (a - bevel, b),
        (a, b - bevel),
        (a, -b + bevel),
        (a - bevel, -b),
        (-a + bevel, -b),
        (-a, -b + bevel),
        (-a, b - bevel),
        (-a + bevel, b),
    ]
    path([(cx + x + u, cy - y - v) for u, v in pts], border, fill)


def label(x, y, left, title, note):
    end = 43 if left else 168
    path([(cx + x, cy - y), (end, cy - y)], gray)
    circle(cx + x, cy - y, 0.65, teal, teal)
    tx = 10 if left else end
    text(tx, cy - y - 2, title, 3, ink, True)
    text(tx, cy - y + 4.4, note, 2.7, gray)


def span(x1, x2, y, msg):
    path([(x1, y - 2), (x1, y + 2), (x1, y), (x2, y), (x2, y - 2), (x2, y + 2)], purple)
    text((x1 + x2) / 2, y - 1.6, msg, 3, purple, True, 0.5)


text(11, 13, "DUALITY RF     /     V3", 3.7, purple, True)
text(199, 13, "4.3″  DSI     /     A4     /     1:1", 3.2, teal, True, 1)
text(10, 25, "Check the new grip", 8, ink, True)
text(
    11,
    32,
    "Print at 100% on A4. Measure the bar below, then line up the four black rings with your HackRF base.",
    3.1,
)
span(cx - f.X, cx + f.X, 42, "84 mm   ·   shared body")
rect(0, 0, 84, 150, light, ink, 2.8)
path([(cx + x, cy - y) for x, y in c.wing], ink, light)
rect(v2.pen_x, -22, 8.6, 106, "eae9ec", ink, 1.3)
rect(c.rtl_x, v2.rtl_y, 13.5, 71, "cdebe7", teal, 1.3)
rect(c.rtl_x, v2.rtl_y + 41.5, 4.5, 13, "eae9ec", gray)
rect(c.rtl_x, v2.rtl_y - 39.5, 7, 9, "ffdf99", gray)
rect(c.rtl_x, v2.elbow_y + 2, 7, 11, "ffdf99", gray)
rect(c.rtl_x - 7.55, v2.elbow_y, 8.1, 6, "ffdf99", gray)
rect(0, c.panel_y, *c.window, "ffffff", purple)
rect(0, c.panel_y, 68, 106, "dcd4ed", purple, 1)
rect(*c.pixels, 53.86, 95.04, "ffffff", purple)
for x, y in c.bosses:
    circle(cx + x, cy - y, 1.25, teal)
for x, y in f.corners:
    circle(cx + x, cy - y, 3.1, ink, ink)
    circle(cx + x, cy - y, 1.7)
for line, size, offset, fg in [
    ("WAVESHARE", 3.2, -11, purple),
    ("4.3″ DSI", 6, -2, ink),
    ("480 × 800", 3.8, 5, ink),
    ("PIXEL AREA", 2.5, 15, gray),
]:
    text(cx + c.pixels[0], cy - c.panel_y + offset, line, size, fg, True, 0.5)
rect(*c.switch, 16, 8.5, "ffffff", teal, 1.4)
circle(cx + 1, cy - c.power_y, 14, gray, "ffffff")
text(cx + 1, cy - c.power_y + 1, "FAN", 3, gray, True, 0.5)
label(-38.7, 71.25, True, "Existing M3", "77.4 × 142.5")
label(c.rtl_x, 34, True, "RTL-SDR V3", "20 mm left")
label(c.rtl_x - 9, v2.elbow_y, True, "SMA elbow", "Antenna left")
label(*c.switch, True, "Power switch", "Module turned")
label(30.9, c.panel_y + 49.65, False, "LCD bosses", "61.8 × 99.3")
label(34, 43, False, "Panel board", "68 × 106")
label(v2.pen_x, -13, False, "Pen rail", "Original bore")
label(34, -47, False, "DC / USB-C", "Inputs at right")
span(cx + c.wing_edge, cx + v2.pen_x + 4.3, 207, "111.7 mm   ·   maximum grip width")
path([(11, 214), (199, 214)], gray)
for x, heading, lines in [
    (
        11,
        "Fit over your base",
        [
            "Align the USB end at the top. The left bay",
            "extends beyond the base. Allow more room",
            "for antenna bends, plugs and cable loops.",
        ],
    ),
    (
        109,
        "Check before ordering",
        [
            "Use a Pi 5 compatible panel and 120 mm DSI",
            "lead. Check the real plug boots and fan height.",
            "The original plastic stylus cannot operate it.",
        ],
    ),
]:
    text(x, 224, heading, 4.3, ink, True)
    for i, line in enumerate(lines):
        text(x, 231 + i * 5, line, 3.2, gray)
text(11, 256, "POCKET   55.4 mm", 3.6, purple, True)
text(109, 256, "STACKED   87.0 mm", 3.6, purple, True)
text(
    11,
    263,
    "Heights cover printed parts only. Allow for screw heads underneath the battery cradle.",
    3,
    gray,
)
span(11, 111, 281, "100 mm   ·   calibration")
text(199, 282, "FIT STUDY     /     DIMENSIONS IN MM", 2.8, teal, True, 1)
g.show_page()
pdf.finish()
