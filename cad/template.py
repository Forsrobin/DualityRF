import sys
import cairo as cr
from math import pi
from fasteners import insert_drill, insert_length, insert_od, socket_depth, screw_length, washer_t

s = 72 / 25.4
out = cr.PDFSurface(sys.argv[1], 210 * s, 297 * s)
out.set_metadata(cr.PDF_METADATA_TITLE, "DualityRF V2.1 mounting template")
c = cr.Context(out)
c.scale(s, s)
ink = (0.1, 0.14, 0.15)
muted = (0.35, 0.4, 0.42)
accent = (0.39, 0.16, 0.65)
green = (0.01, 0.44, 0.4)


def text(x, y, label, size=3, cl=ink, bold=0, center=False):
    c.set_source_rgb(*cl)
    c.select_font_face("Liberation Sans", cr.FONT_SLANT_NORMAL, bold)
    c.set_font_size(size)
    if center:
        x -= c.text_extents(label).width / 2
    c.move_to(x, y)
    c.show_text(label)


def line(x, y, xx, yy, col=ink, w=0.25):
    c.set_source_rgb(*col)
    c.set_line_width(w)
    c.move_to(x, y)
    c.line_to(xx, yy)
    c.stroke()


def outline(x, y, w, h, col=ink, dash=False):
    c.set_source_rgb(*col)
    c.set_line_width(0.28)
    c.rectangle(x - w / 2, y - h / 2, w, h)
    if dash:
        c.set_dash([1.2, 0.9])
    c.stroke()
    c.set_dash([])


def hole(x, y, r=1.5, col=ink, slot=0):
    c.set_source_rgb(*col)
    c.set_line_width(0.24)
    c.arc(x, y + slot / 2, r, 0, pi)
    c.arc(x, y - slot / 2, r, pi, 2 * pi)
    c.close_path()
    c.stroke()
    line(x - r - 0.55, y, x + r + 0.55, y, col, 0.16)
    line(x, y - r - 0.55 - slot / 2, x, y + r + 0.55 + slot / 2, col, 0.16)


text(12, 18, "DUALITY RF", 7.5, ink, 1)
text(65, 18, "V2.1", 7.5, accent, 1)
text(124, 18, "MOUNTING TEMPLATE     /     A4     /     MM", 3.5, muted, 1)
line(12, 22, 198, 22, ink, 0.55)
text(
    12,
    30,
    "Print at actual size (100%) and check the scale below. Place the unpowered boards face up on their outlines.",
    3.45,
)
text(
    12,
    36,
    "Align screw centres to the crosshairs. Both views use the same orientation, with the Pi USB ports at the top.",
    3.45,
)
text(12, 49, "01    BASE  /  OPTIONAL BANK", 4.4, accent, 1)
text(114, 49, "02    COMPUTE  /  DISPLAY", 4.4, accent, 1)
yc = 132
for x in [54, 156]:
    outline(x, yc, 85.4 if x == 54 else 84, 150.5 if x == 54 else 150)
    for dx in [-38.7, 38.7]:
        for dy in [-71.25, 71.25]:
            hole(x + dx, yc - dy, insert_drill / 2 if x == 54 else 1.7)
outline(54, yc, 71.1, 138.1, green, True)
outline(54, yc - 5, 75, 120, accent)
for x in [-33.5, 33.5]:
    for y in [-56, 56]:
        hole(54 + x, yc - 5 - y, 1.6, accent)
text(54, 74, "MICRO USB                 CLOCK SMA", 2.55, muted, 1, True)
text(77.5, 182, "ANT", 2.55, muted, 1, True)
text(54, 116, "HackRF One   /   v10", 4.1, accent, 1, True)
text(54, 122, "67 × 112 hole pitch", 3.4, ink, 0, True)
text(54, 127, "75 × 120 board", 3.4, ink, 0, True)
text(54, 145, "NOBIS   /   90 W", 4.1, green, 1, True)
text(54, 151, "71.1 × 138.1 clear pocket", 3.4, ink, 0, True)
text(54, 156, "29.4 clear height", 3.4, ink, 0, True)
outline(164, yc - 23, 56, 85, accent)
outline(164, yc - 23, 58, 87, green, True)
outline(164, yc + 46, 55, 40, accent)
for dx in [-24.5, 24.5]:
    for y in [-16, 42]:
        hole(164 + dx, yc - y, 1.35, accent)
    for dy in [-16.55, 16.55]:
        hole(164 + dx, yc + 46 - dy, 1.45, accent, 2.2)
text(164, 76, "USB  /  ETHERNET", 3.0, muted, 1, True)
text(164, 102, "Pi 5", 4.1, accent, 1, True)
text(164, 108, "49 × 58 hole pitch", 3.4, ink, 0, True)
text(164, 113, "56 × 85 board", 3.4, ink, 0, True)
text(164, 127, "3.5″ LCD HAT", 3.65, green, 1, True)
text(164, 133, "58 × 87 through-opening", 3.4, ink, 0, True)
text(164, 177, "Geekworm   /   55 × 40", 3.75, accent, 1, True)
text(164, 183, "49 × 33.1 nominal pitch", 3.1, ink, 0, True)
text(164, 188, "2.2 travel per slot", 3.1, ink, 0, True)
outline(156 - 29.2, yc - 29, 14.5, 72, green, True)
c.save()
c.translate(156 - 29.2, yc - 29)
c.rotate(-pi / 2)
text(0, -1, "RTL-SDR V3   /   UPRIGHT", 3.1, green, 1, True)
text(0, 4, "14.5 × 72 clear pocket", 2.8, ink, 0, True)
c.restore()
text(126.8, 62.8, "USB", 2.8, muted, 1, True)
text(126.8, 143.5, "SMA", 2.8, muted, 1, True)
text(12, 219, "Before printing the enclosure", 4, ink, 1)
text(
    12,
    226,
    "Measure the tallest HackRF component from the board underside. The radio bay allows 11.6 mm above its seat.",
    3.35,
)
text(
    12,
    232,
    "Check that the LCD fits inside the dashed window. Confirm the USB extension and SMA elbow clear the corner posts.",
    3.35,
)
text(
    12,
    238,
    "Both sets of four M3 screws use a 77.4 × 142.5 pattern. See page 2 for the independent attachment points.",
    3.35,
)
line(12, 247, 198, 247, muted, 0.27)
text(12, 257, "SCALE CHECK", 3.4, accent, 1)
text(12, 264, "Measure 100 mm", 3.2)
text(12, 269, "between end marks.", 3.2)
line(88, 264, 188, 264)
for i in range(11):
    x = 88 + i * 10
    line(x, 259 if i % 5 == 0 else 261, x, 265, ink, 0.3)
    text(x, 270, str(i * 10), 2.8, ink, 0, True)
c.show_page()
text(12, 18, "DUALITY RF", 7.5, ink, 1)
text(65, 18, "V2.1", 7.5, accent, 1)
text(119, 18, "ONE CORNER     /     SECTION     /     MM", 3.5, muted, 1)
line(12, 22, 198, 22, ink, 0.55)
text(12, 33, "Two screws share one post", 5.2, ink, 1)
text(
    12,
    41,
    "The upper screw holds the handheld together. The lower screw attaches only the battery cradle.",
    3.5,
)


# Enlarged section. Depth is measured from the outside of the guard.
def band(cx, depth, width, length, fill):
    c.set_source_rgb(*fill)
    c.rectangle(cx - width, 61 + 2 * depth, 2 * width, 2 * length)
    c.fill_preserve()
    c.set_line_width(0.16)
    c.set_source_rgb(*ink)
    c.stroke()


lavender = (0.84, 0.74, 0.99)
charcoal = (0.13, 0.14, 0.17)
violet = (0.63, 0.46, 0.84)
gold = (0.94, 0.76, 0.27)
steel = (0.18, 0.24, 0.29)


def walls(depth, width, clearance, length, col):
    for side in (-1, 1):
        band(
            44 + side * (width + clearance) / 2,
            depth,
            (width - clearance) / 2,
            length,
            col,
        )


walls(0, 14, 3.4, 2.2, lavender)
walls(2.2, 6.6, 3.4, 28, charcoal)
walls(30.2, 14, 3.4, 2.2, charcoal)
post_top, post_bottom = 32.4, 50.4
web = post_bottom - post_top - 2 * socket_depth
walls(post_top, 8, insert_drill, socket_depth, lavender)
band(44, post_top + socket_depth, 8, web, lavender)
walls(post_bottom - socket_depth, 8, insert_drill, socket_depth - 2.8, lavender)
walls(47.6, 14, insert_drill, 2.8, lavender)
for d in (post_top, post_bottom - insert_length):
    walls(d, insert_drill, 3.05, insert_length, gold)
walls(50.4, 6.6, 3.4, 29.4, violet)
walls(79.8, 14, 3.4, 2.2, violet)
for d in (-washer_t, 82):
    walls(d, 6.5, 3.2, washer_t, muted)
for d in (-washer_t - 1.65, 82 + washer_t):
    band(44, d, 5.6, 1.65, steel)
for d in (-washer_t, 82 + washer_t - screw_length):
    band(44, d, 3, screw_length, steel)
for y in (61, 125.8, 161.8, 225):
    line(16, y, 33, y, muted)
line(19, 61, 19, 161.8, muted)
line(19, 161.8, 19, 225, green)
for y, label, col in [
    (111.4, "50.4   /   HANDHELD", ink),
    (193.4, "31.6   /   OPTIONAL", green),
]:
    c.save()
    c.translate(16, y)
    c.rotate(-pi / 2)
    text(0, 0, label, 3.2, col, 1, True)
    c.restore()


def block(y, label, lines, col=ink):
    text(76, y, label, 4, col, 1)
    for i, sentence in enumerate(lines):
        text(76, y + 7 + 5.25 * i, sentence, 3.25, ink)


block(
    60,
    "A    Upper fasteners",
    [
        "Four M3 × 40 screws with 0.5 mm washers pass through",
        "the guard and deck. Each enters the top of the base",
        "post by 7.1 mm. Leave these screws in place whenever",
        "the battery is removed.",
    ],
    accent,
)
block(
    96,
    "B    Base post",
    [
        f"Each 18 mm post has two Ø{insert_drill:g} mm bores, each",
        f"{socket_depth:g} mm deep, separated by a {web:.1f} mm web.",
        f"Bolatus M3 × {insert_length:g} × {insert_od:g} inserts are {insert_length:g} mm long and",
        f"{insert_od:g} mm across the knurls. Seat four flush on top.",
        "Add four underneath for the optional cradle.",
    ],
    accent,
)
block(
    141,
    "C    Battery mounting",
    [
        "Use four more M3 × 40 screws with 0.5 mm washers.",
        "Insert from below the cradle. Each enters the lower",
        "socket by 7.9 mm. Verify actual lengths and stop if a",
        "screw bottoms out before the faces meet.",
    ],
    green,
)
block(
    183,
    "D    Pocket mode",
    [
        "Power down and support the cradle. Unplug its cable,",
        "undo only the four underside screws, then lift away the",
        "handheld. Run the longer lead from the pocket bank",
        "to the Geekworm USB-C input. Leave the power module",
        "on the compute deck.",
    ],
    green,
)
for y1, y2, col in [
    (60, 60, accent),
    (130, 122, accent),
    (157, 154, green),
    (225, 209, green),
]:
    line(53, y1, 62, y1, col, 0.35)
    line(62, y1, 72, y2, col, 0.35)
line(12, 240, 198, 240, muted, 0.27)
text(12, 250, "HARDWARE CHECK", 3.6, accent, 1)
text(
    12,
    258,
    "The combined frame is 82 mm tall. Allow extra space for bolt heads, feet, the screen and connectors.",
    3.45,
)
text(
    12,
    265,
    "Use the bolt length under the head. This enlarged schematic omits threads and hole tolerances.",
    3.45,
)
text(
    12,
    272,
    "The compute deck is black. The guard, base and cradle are purple. Gold rings mark the threaded inserts.",
    3.45,
)
out.finish()
