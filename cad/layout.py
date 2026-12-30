"""Shared enclosure datums in mm. +Y is the Pi USB end, +Z faces the glass."""

# Great Scott Gadgets HackRF One r9, J4–J7 (KiCad mm). See hackrf.py.
# Board centre (120, 137.5) sits 5 mm above the frame centre. P4 points up.
radio_y = 5.0
mounts = ((64, 104), (64, 171), (176, 171), (176, 104))
radio_holes = [(137.5 - y, radio_y + 120 - x) for x, y in mounts]
ant_x, ant_y = 137.5 - 161, radio_y + 120 - 61.03 + 12.45
rtl_x, rtl_y = -29.2, 29.0
# Approximate 132172-style standard SMA plug-to-jack elbow. Allow ~5 mm
# thread engagement from the mating face back to the lip of the plug.
rtl_face = rtl_y - 44.0
elbow_y = rtl_face + 5.0 - 13.1
elbow_x = rtl_x - 11.6
hinge = 19.0
whip = 104.0

# Measured pen. Y increases from the open bottom end towards the blind tip.
pen_x, pen_mouth = 45.4, -75.0
pen_length, pen_d, pen_tail = 86.2, 4.87, 7.86
# Plate G fit test selected the two-mark spring. The bore is independent.
pen_depth, pen_bore = 88.6, 5.6
pen_grip = 4.20
light_grip = 4.40  # one-mark comparison sample only
pen_recess = 23.0
finger_drop, finger_run = 3.0, 6.0
pen_tip = pen_mouth + pen_depth
pen_end = pen_tip - pen_length
pen_trials = (5.2, 5.4, 5.6, 5.8)

# Waveshare 3.5inch RPi LCD (B) V2. See cad/README.md for the two drawings.
# The HAT PCB is wider than the display. The guard follows the backlight rim.
pi_x, pi_y = 8.0, 23.0
hat_w, hat_l = 56.21, 85.06
rim_w, rim_l = 54.50, 83.00
glass_w, glass_l = 54.06, 82.44
view_w, view_l = 48.96, 73.44
# Estimated from the fitted sample. Positive X is toward the stylus rail.
lcd_x, lcd_y = pi_x + 0.65, pi_y
view_x, view_y = lcd_x, lcd_y + rim_l / 2 - 2.77 - view_l / 2
window_w, window_l = rim_w + 1.30, rim_l + 1.40
# Shorten only the four deck corner posts and the V3 cage. The seated
# display height is a fit target based on the estimated 0.5 mm recess.
guard_drop = 0.5
post_height = 28.0 - guard_drop
pi_stack = 25.9  # nominal seated Pi underside to glass, verify on the unit
