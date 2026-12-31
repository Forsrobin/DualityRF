import sys
import cairo as cr
from math import pi
from layout import (
    guard_drop,
    post_height,
    hat_w,
    hat_l,
    glass_w,
    glass_l,
    rim_w,
    rim_l,
    lcd_x,
    lcd_y,
    view_x,
    view_y,
    view_w,
    view_l,
    window_w,
    window_l,
    radio_y,
    radio_holes,
    ant_x,
    ant_y,
    rtl_x,
    rtl_y,
    rtl_size,
    rtl_springs,
    rtl_end_gap,
    rtl_radius,
    rtl_preload,
    rtl_leaf_profile,
    sd_x,
    sd_mouth,
    sd_tail,
    sd_w,
    sd_l,
    sd_travel,
    sd_window,
    elbow_x,
    elbow_y,
    hinge,
    whip,
    pen_x,
    pen_tip,
    pen_length,
    pen_d,
    pen_tail,
    pen_bore,
    pen_depth,
    pen_grip,
    light_grip,
    finger_drop,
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

s = 72 / 25.4
out = cr.PDFSurface(sys.argv[1], 210 * s, 297 * s)
out.set_metadata(cr.PDF_METADATA_TITLE, "DualityRF V2.2 mounting template")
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
text(65, 18, "V2.2", 7.5, accent, 1)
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
for x in [54, 150]:
    outline(x, yc, 85.4 if x == 54 else 84, 150.5 if x == 54 else 150)
    for dx in [-38.7, 38.7]:
        for dy in [-71.25, 71.25]:
            hole(x + dx, yc - dy, insert_drill / 2 if x == 54 else 1.7)
outline(54, yc, 71.1, 138.1, green, True)
outline(54, yc - radio_y, 75, 120, accent)
for x, y in radio_holes:
    hole(54 + x, yc - y, 1.6, accent)
text(54, 74, "ANT                DFU   /   RESET", 2.65, muted, 1, True)
text(54, 182, "CLOCKS                MICRO USB", 2.65, muted, 1, True)
text(54, 116, "HackRF One   /   r9", 4.1, accent, 1, True)
text(54, 122, "67 × 112 hole pitch", 3.4, ink, 0, True)
text(54, 127, "75 × 120 board", 3.4, ink, 0, True)
text(54, 145, "NOBIS   /   90 W", 4.1, green, 1, True)
text(54, 151, "71.1 × 138.1 clear pocket", 3.4, ink, 0, True)
text(54, 156, "29.4 clear height", 3.4, ink, 0, True)
c.save()
c.translate(-6, 0)
outline(156 + 45.4, yc + 22, 8.6, 106, accent)
outline(164, yc - 23, 56, 85, accent)
outline(156 + lcd_x, yc - lcd_y, window_w, window_l, green, True)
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
text(164, 133, f"{window_w:g} × {window_l:g} opening", 3.4, ink, 0, True)
c.new_path()
for x, y in sd_window:
    c.line_to(156 + x, yc - y)
c.close_path()
c.set_source_rgb(*green)
c.set_line_width(0.28)
c.stroke()
text(156 + sd_x, 146, "microSD", 3.1, green, 1, True)
text(156 + sd_x, 163, "ACCESS", 2.8, green, 1, True)
text(164, 177, "Geekworm   /   55 × 40", 3.75, accent, 1, True)
text(164, 183, "49 × 33.1 nominal pitch", 3.1, ink, 0, True)
text(164, 188, "2.2 travel per slot", 3.1, ink, 0, True)
outline(156 + rtl_x, yc - rtl_y, 14.5, rtl_size[1] + 2 * rtl_end_gap, green, True)
for y in rtl_springs:
    line(156 + rtl_x - 9, yc - y - 2.5, 156 + rtl_x - 9, yc - y + 2.5, accent, 2)
c.save()
c.translate(156 - 29.2, yc - 29)
c.rotate(-pi / 2)
text(0, -1, "RTL-SDR V3   /   UPRIGHT", 3.1, green, 1, True)
text(0, 4, "Two side clips   /   see page 5", 2.8, ink, 0, True)
c.restore()
text(126.8, 62.8, "USB", 2.8, muted, 1, True)
text(126.8, 143.5, "SMA", 2.8, muted, 1, True)
c.restore()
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
text(65, 18, "V2.2", 7.5, accent, 1)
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
walls(2.2, 6.6, 3.4, post_height, charcoal)
walls(2.2 + post_height, 14, 3.4, 2.2, charcoal)
post_top = 2.2 + post_height + 2.2
post_bottom = post_top + 18
stack = post_bottom + 31.6
web = post_bottom - post_top - 2 * socket_depth
walls(post_top, 8, insert_drill, socket_depth, lavender)
band(44, post_top + socket_depth, 8, web, lavender)
walls(post_bottom - socket_depth, 8, insert_drill, socket_depth - 2.8, lavender)
walls(post_bottom - 2.8, 14, insert_drill, 2.8, lavender)
for d in (post_top, post_bottom - insert_length):
    walls(d, insert_drill, 3.05, insert_length, gold)
walls(post_bottom, 6.6, 3.4, 29.4, violet)
walls(stack - 2.2, 14, 3.4, 2.2, violet)
for d in (-washer_t, stack):
    walls(d, 6.5, 3.2, washer_t, muted)
for d in (-washer_t - 1.65, stack + washer_t):
    band(44, d, 5.6, 1.65, steel)
for d in (-washer_t, stack + washer_t - screw_length):
    band(44, d, 3, screw_length, steel)
split_y, end_y = 61 + 2 * post_bottom, 61 + 2 * stack
for y in (61, 61 + 2 * post_top, split_y, end_y):
    line(16, y, 33, y, muted)
line(19, 61, 19, split_y, muted)
line(19, split_y, 19, end_y, green)
for y, label, col in [
    (61 + post_bottom, f"{post_bottom:.1f}   /   HANDHELD", ink),
    (split_y + 31.6, "31.6   /   OPTIONAL", green),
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
        f"post by {screw_length - washer_t - post_top:.1f} mm. Leave these screws in place whenever",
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
    (end_y, 209, green),
]:
    line(53, y1, 62, y1, col, 0.35)
    line(62, y1, 72, y2, col, 0.35)
line(12, 240, 198, 240, muted, 0.27)
text(12, 250, "HARDWARE CHECK", 3.6, accent, 1)
text(
    12,
    258,
    f"The combined frame is {stack:.1f} mm tall. Allow extra space for bolt heads, feet and connectors.",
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
c.show_page()
text(12, 18, "DUALITY RF", 7.5, ink, 1)
text(65, 18, "V2.2", 7.5, accent, 1)
text(127, 18, "ANTENNAS    /    PLAN    /    1:1.6", 3.5, muted, 1)
line(12, 22, 198, 22, ink, 0.55)

# Orthographic diagram of the two radio levels. +Y is the Pi USB end.
ox, oy, k = 118, 157, 0.625


def plan(x, y):
    return ox + x * k, oy - y * k


def panel(x, y, w, h, fill, edge=ink, weight=0.32):
    u, v = plan(x, y)
    c.rectangle(u - w * k / 2, v - h * k / 2, w * k, h * k)
    c.set_source_rgb(*fill)
    c.fill_preserve()
    c.set_source_rgb(*edge)
    c.set_line_width(weight)
    c.stroke()


def trace(points, color, width):
    c.set_line_cap(cr.LINE_CAP_ROUND)
    c.set_line_join(cr.LINE_JOIN_ROUND)
    c.move_to(*plan(*points[0]))
    for p in points[1:]:
        c.line_to(*plan(*p))
    c.set_line_width(width)
    c.set_source_rgb(*color)
    c.stroke()
    c.set_line_cap(cr.LINE_CAP_BUTT)


def label(x, y, txt, size, col=ink):
    text(*plan(x, y), txt, size, col, 1, True)


def note(x, y, title, caption, col):
    text(x, y, title, 3.8, col, 1)
    for i, line_text in enumerate(caption):
        text(x, y + 6 + i * 4.65, line_text, 3.18)


white = (1, 1, 1)
pale = (0.95, 0.94, 0.98)
ice = (0.86, 0.97, 0.94)
brass = (0.73, 0.45, 0.08)
panel(0, 0, 85.4, 150.5, pale, accent, 0.65)
panel(0, radio_y, 75, 120, white, accent, 0.3)
for x, y in radio_holes:
    hole(*plan(x, y), 0.95, accent)
for x in (-38.7, 38.7):
    for y in (-71.25, 71.25):
        hole(*plan(x, y), 1, ink)
panel(8, 23, 56, 85, (0.88, 0.9, 0.93))
panel(8, 44, 47, 3, white, muted)
label(8, 25, "PI 5", 4.4)
label(8, 16, "+ LCD", 3.3, muted)
label(8, 53, "USB END", 2.5, muted)
panel(8, -46, 55, 40, (0.88, 0.9, 0.93))
label(8, -42, "GEEKWORM", 3.3)
label(8, -50, "POWER", 2.9, muted)
panel(rtl_x, rtl_y, 13.5, 71, ice, green)
panel(rtl_x, rtl_y + 41.5, 4.5, 13, ice, green)
c.save()
c.translate(*plan(rtl_x, rtl_y))
c.rotate(-pi / 2)
text(0, 1.1, "RTL-SDR   V3", 3.4, green, 1, True)
c.restore()
panel(pen_x, -22, 8.6, 106, ink)
trace([(pen_x, pen_tip - 2), (pen_x, pen_end)], (0.81, 0.65, 1), 2.65)
trace([(rtl_x, rtl_y - 35.5), (rtl_x, elbow_y), (elbow_x, elbow_y)], brass, 4.3)
trace([(ant_x, 65), (ant_x, ant_y)], brass, 4)
for x in [-25.5, -7.5]:
    panel(x, -60, 5.8, 11.5, gold, brass)
panel(13.5, -53, 7.5, 5, steel)
for x, y, u, v, col in ((ant_x, ant_y, 0, 1, accent), (elbow_x, elbow_y, -1, 0, green)):
    a, b = x + u * hinge, y + v * hinge
    trace([(x, y), (a, b)], ink, 6.1)
    trace([(x + u * 6, y + v * 6), (x + u * 8, y + v * 8)], col, 6.3)
    trace([(a, b), (a + whip * u, b + whip * v)], ink, 4.4)
    c.set_dash([1.5, 2])
    trace([(a, b), (a + whip * v, b - whip * u)], col, 0.75)
    c.set_dash([])
    c.arc(*plan(a, b), 2.2, 0, 2 * pi)
    c.set_source_rgb(*col)
    c.fill()

note(
    12,
    39,
    "01    HACKRF ONE   /   R9",
    [
        "Turn the PCB half a turn in its plane.",
        "Keep the component side up.",
        "P4 ANT faces the Pi USB end.",
        "The two clocks face the lower edge.",
    ],
    accent,
)
note(
    12,
    83,
    "02    RTL-SDR BLOG V3",
    [
        "Keep USB at the top. Fit a compact",
        "SMA plug-to-jack elbow to the lower",
        "socket. Turn the outlet to the left.",
    ],
    green,
)
note(
    12,
    119,
    "03    STYLUS",
    [
        "Slide the tip in from below.",
        "Keep the raised tab toward the glass.",
        f"Pull at the {finger_drop:g} mm dip in the rail.",
    ],
    accent,
)
line(42, 163, 56, 163, green, 0.35)
line(56, 163, 60, 169, green, 0.35)
text(20, 165, "SIDE EXIT", 3.6, green, 1)
line(139, 56, 107, 56, accent, 0.35)
text(142, 57, "TOP EXIT", 3.6, accent, 1)
text(142, 63, "Hinged or straight", 3.15, muted)
line(156, 96, 161, 92, accent, 0.35)
text(164, 93, "90° option", 3.1, accent, 1)
line(151, 191, 169, 191, accent, 0.35)
text(172, 192, "STYLUS", 3.3, accent, 1)
text(172, 197, "Tip first", 3.1, muted)
text(12, 189, "~104 mm", 6.4, ink, 1)
text(12, 195, "Jack face separation in 3D", 3.2, muted)
text(12, 200, "Whips shown at 123 mm", 3.2, muted)
text(
    12,
    213,
    "Solid arms show the outward positions. Dashed lines show 90° alternatives. Spacing does not ensure RF isolation.",
    3.35,
)
line(12, 221, 198, 221, ink, 0.5)
text(12, 232, "STYLUS   /   ACTUAL SIZE", 4.1, accent, 1)
text(124, 232, "05    BORE SAMPLES", 4.1, green, 1)
# Actual size measured envelope with approximate fin length and taper.
x0, y0 = 15, 247
r = pen_d / 2
c.move_to(x0, y0 + r)
for x, y in [
    (pen_length - 10, r),
    (pen_length, 0.6),
    (pen_length, -0.6),
    (pen_length - 10, -r),
    (15, -r),
    (13, r - pen_tail),
    (2, r - pen_tail),
    (0, -r),
]:
    c.line_to(x0 + x, y0 + y)
c.close_path()
c.set_source_rgb(*lavender)
c.fill_preserve()
c.set_source_rgb(*accent)
c.set_line_width(0.28)
c.stroke()
line(x0, 254, x0 + pen_length, 254)
for x in (x0, x0 + pen_length):
    line(x, 252, x, 256)
text(58, 260, f"{pen_length:.1f} mm", 3.5, ink, 1, True)
text(
    12,
    270,
    f"Ø{pen_d} shaft    /    {pen_tail} high at tab    /    {pen_depth} deep",
    3.4,
)
for i, d in enumerate(pen_trials):
    x = 130 + i * 19.5
    col = green if d == pen_bore else ink
    c.new_path()
    c.arc(x, 247, d / 2, 0, 2 * pi)
    c.set_source_rgb(*col)
    c.set_line_width(0.42)
    c.stroke()
    for j in range(i + 1):
        a = x + (j - i / 2) * 1.8
        line(a, 238, a, 240, col, 0.8)
    text(x, 258, f"{d:g}", 3.5, col, 1, True)
text(124, 265, f"Deck B    /    {pen_bore:g} mm across flats", 3.25)
text(124, 270, f"G   1 mark     {light_grip:.2f} mm gap     sample 06", 3.25)
text(124, 275, f"G   2 marks   {pen_grip:.2f} mm gap     deck B", 3.25, green, 1)
text(
    12,
    285,
    "Dimensions in mm. The upper plan is reduced. Print at 100% for the pen profile and the page 1 board outlines.",
    3.1,
    muted,
)
c.show_page()
text(12, 18, "DUALITY RF", 7.5, ink, 1)
text(65, 18, "V2.2", 7.5, accent, 1)
text(127, 18, "DISPLAY FIT    /    A4    /    MM", 3.5, muted, 1)
line(12, 22, 198, 22, ink, 0.55)
text(12, 34, "Flush touch panel", 6, ink, 1)
text(
    12,
    42,
    "Seat the Pi and the LCD together. The purple guard rests on the four corner posts. Leave the glass unloaded.",
    3.4,
)
text(12, 54, "01   /   SCREEN AT 100%", 3.8, accent, 1)
outline(50, 103, window_w, window_l, accent)
outline(50, 103, rim_w, rim_l, ink)
outline(50, 103, glass_w, glass_l, muted, True)
outline(50 + view_x - lcd_x, 103 - (view_y - lcd_y), view_w, view_l, green)
text(50, 97, "ACTIVE AREA", 3.7, green, 1, True)
text(50, 104, f"{view_w:.2f} × {view_l:.2f}", 3.5, green, 0, True)
text(50, 111, "320 × 480", 3.2, muted, 0, True)
text(93, 54, "02   /   OPENING AND HEIGHT", 3.8, accent, 1)
for y, desc, value, col in [
    (67, "Guard opening", f"{window_w:g} × {window_l:g}", accent),
    (77, "Panel surround", f"{rim_w:g} × {rim_l:g}", ink),
    (87, "Touch film", f"{glass_w:g} × {glass_l:g}", muted),
    (97, "Display board", f"{hat_w:g} × {hat_l:g}", ink),
]:
    text(93, y, desc, 3.55, col, 1)
    text(152, y, value, 3.55, col)
line(93, 103, 198, 103, muted, 0.25)
note(
    93,
    113,
    "CHECK THE FIT",
    [
        "Seat the HAT fully. Rest the guard on all four posts.",
        "Check the height with a straightedge at the glass edge.",
        "The 0.5 mm correction is an estimate. Leave clearance",
        "around the panel and check that the guard lies flat",
        "before tightening the screws.",
    ],
    green,
)

line(12, 155, 198, 155, muted, 0.25)
text(12, 166, "03   /   CHOOSE ONE ASSEMBLY", 3.9, accent, 1)
text(
    12,
    174,
    "Both use the new purple guard F and M2.5 × 6 screws for the Pi. Sections below are schematic.",
    3.35,
)


def rect(x, y, w, h, fill):
    c.rectangle(x, y, w, h)
    c.set_source_rgb(*fill)
    c.fill()


def seat(x, new):
    # Schematic section from deck floor to the guard. Exaggerate the small gaps.
    level = 230 if new else 233
    rect(x, 183, 43, 6, violet)
    rect(x + 45, 183, 38, 10, green)
    rect(x + 45, 193, 38, 3, steel)
    rect(x, 189, 7, level - 189, charcoal)
    rect(x, level, 83, 5, charcoal)
    rect(x + 12, level - 38, 25, 38, steel)
    rect(x + 45, 212, 38, 4, green)
    rect(x + 53, 196, 6, 16, steel)
    rect(x + 56, level - 14, 16, 14, charcoal)
    if not new:
        rect(x + 56, 216, 16, 3, gold)
    text(x + 21.5, 187.4, "GUARD", 3.3, ink, 1, True)
    text(x + 64, 189.3, "DISPLAY", 3.3, white, 1, True)
    text(x + 64, 215.05, "Pi", 2.9, white, 1, True)
    text(x + 24.5, level - 21, "V3", 3.6, white, 1, True)
    text(x + 24.5, level - 15, "27 mm", 3.1, white, 0, True)
    if new:
        text(x, 246, f"NEW B    /    {post_height:g} mm posts", 3.75, accent, 1)
        text(x, 252, "Mount the Pi directly to its four risers.", 3.2)
        text(x, 258, f"Allow {post_height - 27:g} mm above the receiver.", 3.2)
    else:
        text(x, 246, "OLD DECK    /    28 mm posts", 3.75, accent, 1)
        text(x, 252, f"Use one E spacer ({guard_drop:g} mm, gold) per Pi riser.", 3.2)
        text(x, 258, "This leaves 1 mm above the receiver.", 3.2)


seat(15, True)
seat(112, False)
line(12, 266, 198, 266, muted, 0.25)
text(
    12,
    275,
    "Keep spacers off the new deck. The guard must rest on the posts without pressing on the glass.",
    3.5,
    ink,
    1,
)
text(
    12,
    282,
    "Check the ribbon and leads before closing. If the panel binds or touch input sticks, remove the guard and check the fit.",
    3.15,
)
c.show_page()
text(12, 18, "DUALITY RF", 7.5, ink, 1)
text(65, 18, "V2.2", 7.5, accent, 1)
text(122, 18, "COMPUTE DECK    /    DETAIL    /    MM", 3.5, muted, 1)
line(12, 22, 198, 22, ink, 0.55)
text(
    12,
    34,
    "01   /   RTL-SDR V3     •     CROSS SECTION AT A CLIP    /    3×",
    4,
    accent,
    1,
)

# Cut through a flexing rib. The solid profile uses the seated displacement.
ox, oy, k = 36, 132, 3
w, length, h = rtl_size
panel(4.7, post_height + 1.1, 21.4, 2.2, violet, accent)
panel(4.7, -1.1, 21.4, 2.2, charcoal)
panel(-3.25, 2, 5.5, 4, charcoal)
panel(w + 1.2, post_height / 2, 1.4, post_height, charcoal)
panel(w + 0.25, (post_height + 3) / 2, 0.5, post_height - 5, charcoal)
r = rtl_radius
for x, z, a in [(w - r, h - r, -pi / 2), (w - r, r, 0), (r, r, pi / 2), (r, h - r, pi)]:
    c.arc(*plan(x, z), k * r, a, a + pi / 2)
c.close_path()
c.set_source_rgb(*ice)
c.fill_preserve()
c.set_source_rgb(*green)
c.stroke()
for x, z in rtl_leaf_profile(rtl_preload):
    c.line_to(*plan(x, z))
c.close_path()
c.set_source_rgb(*charcoal)
c.fill()
trace([(4.3, h - 2.7), (6.6, h - 5), (6.6, h - 3.5)], green, 0.7)
trace([(6.6, h - 5), (5.1, h - 5)], green, 0.7)
label(w / 2, 14, "V3", 5, green)
label(w / 2, 11.6, f"{w:g} × {h:g}", 3.4, green)
note(
    94,
    51,
    "TRY SAMPLE 10 FIRST",
    [
        "Print the cropped holder in the same orientation",
        "and material as deck B. Lower the receiver straight",
        "in, with the two flexible ribs on the outside.",
        "Each ramp presses the case down and toward the Pi.",
    ],
    green,
)
note(
    94,
    86,
    "CHECK THE REAL CASE",
    [
        f"The model assumes {rtl_preload:g} mm of sideways flex when",
        f"the V3 is seated and {rtl_end_gap:g} mm free at each end.",
        f"The {rtl_radius:g} mm corner radius is an estimate. Check both",
        "clips return, the case sits flat and the cables fit.",
        "Ease the clips outward to release. Lift by the case.",
        "Stop if a clip binds, cracks or turns white.",
    ],
    accent,
)
line(12, 149, 198, 149, muted, 0.25)
text(12, 160, "02   /   microSD     •     UNDERSIDE OF DECK B    /    2×", 4, accent, 1)
for ox, travel, title in [(56, 0, "SEATED"), (154, sd_travel, "CLEAR OF SOCKET")]:
    oy, k = 167, 2
    text(ox, 172, title, 3.35, green, 1, True)
    c.save()
    c.new_path()
    for x, y in sd_window:
        c.line_to(*plan(sd_x - x, y))
    c.close_path()
    aperture = c.copy_path()
    c.clip()
    panel(0, -9.75, 38, 19.5, ice, green)
    panel(0, -36, 38, 20, pale, violet)
    panel(0, sd_tail + sd_l / 2 - travel, sd_w, sd_l, (0.90, 0.39, 0.32))
    panel(0, sd_mouth + 5.7, 11.95, 11.4, steel)
    label(0, sd_mouth + 5.1, "SLOT", 2.8, white)
    c.restore()
    c.new_path()
    c.append_path(aperture)
    c.set_source_rgb(*ink)
    c.set_line_width(0.5)
    c.stroke()
line(98, 212, 112, 212, green, 0.75)
for y in (209, 215):
    line(109, y, 112, 212, green, 0.75)
text(
    12,
    258,
    "Power down, unplug and remove the four upper screws. Lift the deck off the base with the Pi attached.",
    3.45,
)
text(
    12,
    265,
    "Turn it over. Slide the card flat toward the power board, then lift it out through the opening. Keep cables clear.",
    3.45,
)
text(
    12,
    278,
    "These views are enlarged. Use the actual-size outlines on page 1 to check your hardware.",
    3.2,
    muted,
)
out.finish()
