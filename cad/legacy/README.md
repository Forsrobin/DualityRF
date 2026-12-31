# DualityRF V2.2 · modular handheld

For the larger Waveshare 4.3″ DSI touchscreen, see the current [V3 fit study](../README.md) and [full-size grip template](../Fit-check.pdf). V3 reuses the HackRF base and optional cradle. The files on this page are for the 3.5″ SPI HAT.

The **HackRF plate is the base**. Four upper screws hold the electronics and screen together. A second set of four screws enters the base from below to attach the optional battery cradle. The Geekworm power board stays on the compute deck in both configurations.

**Upgrading from V2.1** keeps the printed HackRF base, cradle and Ø4.6 mm insert bores. Print the purple [F · Guard only](F_Guard_only.3mf) and black [B · Compute deck](B_Deck_V3.3mf) for the revised display, stylus and antenna layout. Turn the HackRF on its existing posts and add a compact SMA elbow to the RTL-SDR. Plate B includes the [two-mark spring](#stylus-and-test-prints) selected in the physical fit test. To try the display fit on an existing deck first, see [Display fit](#display-fit).

![Pocket power at left, stacked battery at right](Views/Preview.jpg)

| Configuration | Printed parts | Frame size in mm | FreeCAD | Frame STEP |
| --- | --- | --- | --- | --- |
| Pocket · external USB-C lead | 01, 02, 03 | 92.4 × 150.5 × 49.9 | [Pocket](CAD/Pocket.FCStd) | [3 pieces](CAD/Pocket_frame.step) |
| Stacked · cradle mounted | 01, 02, 03, 04 | 92.4 × 150.5 × 81.5 | [Stacked](CAD/Stacked.FCStd) | [4 pieces](CAD/Stacked_frame.step) |

Removing the battery cradle saves 31.6 mm in height. Dimensions exclude screw heads, rubber feet, glass, antennas, connectors and cables. Cables are omitted from the assembly views.

To match the previews, print **plate B in black** for the tall Raspberry Pi deck. Use **purple for plate A** (HackRF base and display guard) and **plate C** (optional battery cradle). The STL and 3MF files contain geometry only.

## Compute deck access and retention

If you already have the V2.2 guard, **only the black [deck B](B_Deck_V3.3mf) changes**. Both [02](STL/02_Deck_V3.stl) and [09](STL/09_Deck_V3_firm.stl) are the same updated deck. The display height, two-mark stylus grip, antenna orientation and all board mounts are unchanged.

### RTL-SDR V3 clips

![The two thinner outer ribs have flared feet and spring over the top of the V3](Views/Receiver.jpg)

Try [10 · V3 holder test](STL/10_V3_clip_test.stl) first. It's the actual bay cut out of B, with both springs, the opposite pads and the end stops. Print it floor down in the same filament and settings as B. The clips are integral to the deck.

1. Keep USB at the top and the flexible ribs on the outer left. Start the V3 against the fixed pads on the Pi side. Lower it evenly by the case. Each ramp should move outward and return against the rounded edge.
2. Check for rocking, lifting and sliding. The two angled contacts press the case down and toward the Pi. The stops leave **0.2 mm at each end** of a 71 mm case. Check the USB extension and SMA elbow. The guard should still sit on the posts.
3. To release, ease the two ribs outward just enough to lift the case. Avoid pulling on either connector. If a clip binds, cracks or turns white, stop and check the case size and print.

The fit assumes a 2.1 mm corner radius and 0.4 mm of sideways spring movement when seated. Both are design estimates. The [fit drawing](Fit-check.pdf) shows the section on page five. The 14.5 mm channel on gauge 00 only checks the bare wall spacing.

### Changing the microSD

![Underside of the deck with the red card partway out of the reader, toward the blue power board](Views/Card.jpg)

1. Shut down and disconnect power. Remove the four upper M3 screws, lift off the guard and lift the black deck clear of the HackRF base. Support the screen and disconnect any leads that would pull tight. Leave the Pi and Geekworm bolted to the deck.
2. Turn the deck over. The **24 × 35 mm** opening between the boards exposes the end of the card. Slide it flat toward the Geekworm board until it clears the socket, then lift it through the window. Keep cables in the side openings, clear of the card path.
3. Reverse the motion to insert the card. Check the actual board underside for protruding solder or leads before sliding the card under it. Never lever against the reader. The [offline viewer](Viewer.html) shows the motion under **microSD travel**.

The [Pi 5 STEP reference](https://datasheets.raspberrypi.com/rpi5/RaspberryPi5-step.zip) places the 11.95 × 11.4 mm reader 2.25 mm in from the board edge. The simplified card model uses an estimated 3.8 mm exposed end and 17.5 mm of travel. The window replaces two cable slots and the nearest vent pair on each board.

## Display fit

![Waveshare panel level with the purple guard in the model](Views/Display.jpg)

The [new guard](STL/03_Guard.stl) has a **55.8 × 84.4 mm** opening, down from 58 × 87 mm. It follows the 54.5 × 83 mm surround in the [Waveshare LCD (B) V2 drawing on the left](https://www.waveshare.com/w/upload/2/22/3.5inch-RPi-LCD-B-Manual-20.png). That leaves 0.65 mm on each side and 0.7 mm at each end. A 0.8 mm bevel underneath guides the panel into the opening. The centre is shifted 0.65 mm toward the stylus rail based on the assembly photo.

The model targets a flush face with a **0.5 mm height correction**. The actual recess and offset still need a dry fit. Choose one row below. Measure post height from the top of the deck floor. Both options use the same M2.5 × 6 Pi screws.

| Deck | Parts for the display | Space above a 27 mm upright V3 |
| --- | --- | --- |
| New [B](B_Deck_V3.3mf) with 27.5 mm posts | Use [F](F_Guard_only.3mf) or the identical guard in A. Mount the Pi directly on its four 3.8 mm risers. | 0.5 mm |
| Existing deck with 28 mm posts | Use [F](F_Guard_only.3mf) and [E · Four spacers](E_Pi_spacers.3mf). Put one [0.5 mm spacer](STL/07_Pi_spacer.stl) between each riser and the Pi. | 1 mm |

**Keep E off the new deck.** Using both corrections doubles the adjustment. Check page four of the [fit drawing](Fit-check.pdf) for a full-size outline and both assembly sections. Fully seat the HAT and check that all four posts support the guard before tightening. Check the glass edges with a straightedge. If the plate rocks, touches the receiver or loads the screen, lift it off and check alignment, labels, cables and the actual stack height. Test touch along all four edges.

## Antennas and board orientation

![The radio base with the top antenna and the compute deck with the bent side antenna](Views/Antennas.jpg)

**Hold the display upright, Pi USB ports at the top.** The short opening of the purple base goes at the top. Keep the case in place and turn only the HackRF PCB 180° in its plane, components still up. The four mounting posts stay in the same positions. The single **P4 ANT** jack faces up. The Micro-B port and both clock jacks face down. Connect the Micro-B lead before mounting the deck. Check that the plug can reach the recessed socket.

Keep the upright **RTL-SDR Blog V3** with USB-A at the top. Before seating it, fit a **standard SMA male-to-female 90° elbow** at the lower end with the outlet pointing left. A compact [Amphenol 132172-style elbow](https://www.farnell.com/datasheets/691959.pdf#page=24) is the sizing reference. The model uses a 13.1 mm bend offset from the coupling lip, 11.6 mm from the centreline to the side jack face and an estimated 5 mm of thread overlap. Check the actual adapter, especially its distance to the Geekworm input at the lower left. Keep the antenna joint outside the frame. An antenna with its own hinge still needs the short turn at the receiver in this layout.

- **Straight** puts the HackRF whip above the unit and the RTL whip to the left. Neither points out of the lower edge. This gives the two shafts the most separation of the illustrated positions.
- **Bent** points the HackRF whip right and the RTL whip up. Swing the upper antenna upright to reach Reset and DFU. Avoid turning the connector itself to move a hinge.
- The [routing sketch](Views/Layout.png) shows both poses. The SMA faces are about **104 mm apart in 3D**. The illustrated 433 MHz whips extend 123 mm from each jack, with a pivot 19 mm from the face. The antenna dimensions are estimates. Mechanical spacing alone cannot guarantee RF isolation or safe simultaneous transmission and reception.

## Stylus and test prints

![Fully seated stylus with the sloped recess beside the pull tab](Views/Grip.jpg)

Slide the pen **tip first into the bottom-right corner** with the fin toward the glass. To remove it, follow the slope down to the raised tab and [pull straight toward the bottom edge](Views/Stylus.jpg). The walls dip 3 mm over a 6 mm run on each side of the recess. The modeled tab stands about 4.4 mm above the low wall and 3.4 mm above the spring. The fin profile is approximate.

### Two-mark spring

The printed **two-mark clip** gave the preferred retention for this stylus. The spring is part of the black deck. Print **one** [Plate B](B_Deck_V3.3mf) or [02 · Deck STL](STL/02_Deck_V3.stl). Use the current files for the microSD opening and V3 springs.

The gap is 4.20 mm at rest and the spring is 1.65 mm thick at the contact point. The original 4.65 mm gap allowed easy insertion but held the pen too loosely. The full sliding passage stays at 5.6 mm. Only the test pieces have marks on the side.

![One-mark comparison clip at left and the selected two-mark clip at right](Views/Clips.jpg)

For a different printer or material, [G · Clip comparison](G_Clip_comparison.3mf) contains both springs. [08 · Two marks](STL/08_Stylus_clip_firm.stl) matches the deck. [06 · One mark](STL/06_Stylus_clip.stl) is a lighter comparison with a 4.40 mm gap and 1.45 mm contact thickness. Use the same orientation and slicer settings as the deck. Test retention with the opening facing down over a soft surface and check that the tab releases comfortably.

### Shaft clearance

| Measured pen | V2.2 deck |
| --- | --- |
| 4.87 mm shaft | 5.6 mm across the flats of the octagonal bore, 0.73 mm total clearance |
| 7.86 mm overall height at the tab | 23 mm open-top tail recess with relief underneath for a lug |
| Approximately 86.2 mm long | 88.6 mm usable depth, end recessed about 2.4 mm when fully seated |

![Four marked bores and the spring sample](Views/Tests.jpg)

For a new pen or different printer, [D · Stylus tests](D_Stylus_tests.3mf) pairs the [rigid bore strip](STL/05_Stylus_fit.stl) with the two-mark spring sample. The strip checks sliding clearance. Its marks indicate 5.2, 5.4, 5.6 and 5.8 mm across flats in ascending order. The first felt tight and the second felt loose on the measured pen. A loose sliding fit is fine if the spring retains the pen. Check the full-length sleeve for strings and bridge sag.

In [layout.py](layout.py), `pen_bore` controls the passage and `pen_grip` controls the fitted spring. `light_grip` only affects the one-mark sample. Regenerate the samples and deck together.

The side arches leave room for the power leads, Pi USB-C and micro-HDMI. The openings at the base of the arches are 32 mm wide for the Geekworm outputs, 13.3 mm for Pi USB-C and 26.4 mm for the HDMI pair. Check plug overmoulds and cable bends before closing the frame. The right edge of the rail sits 7.7 mm beyond the original deck edge, or 7 mm beyond the purple base.

## Inspect the assembly

Open [Viewer.html](Viewer.html) locally in a modern WebGL browser. All geometry and the screen texture are embedded. Switch between Pocket and Stacked, drag to rotate, Shift-drag to pan and scroll to zoom. Use **Straight**, **Bent** and **Off** to compare antenna positions. **Antenna routing** isolates the radios. **Stylus travel** moves the pen from stowed to withdrawn. In **All layers**, move the slider to separate the levels. Select an individual layer and move the slider again to lift its electronics off the printed part.

- [Annotated exploded view](Views/Guide.jpg) and [full-resolution exploded render](Views/Exploded.jpg)
- [Exploded FreeCAD document](CAD/Exploded.FCStd) with one group per electronic module and printed part. Hide both optional groups for the pocket version.
- [Blender assembly](CAD/Layers.blend) with packed screen texture. Scrub from frame 1, assembled, to frame 100, exploded.
- [Radio close-up](Views/Radios.jpg) and individual STEP references for the [HackRF One](CAD/HackRF_One.step) and [RTL-SDR Blog V3](CAD/RTL_SDR_Blog_V3.step).

![Left to right, the HackRF in its base, V3 beside the Pi and Geekworm, display in the guard, and pack inside its cradle](Views/Layers.jpg)

## Before printing

1. Print the [A4 fit check](Fit-check.pdf) at 100%. Check the 100 mm scale on page one. Compare the four mounting holes of your bare F1B02, its tallest sockets, and the HAT outline. Page two shows the two independent fasteners inside each post. Page three shows the antenna plan and an actual-size pen profile. Page four shows the panel and mounting options. Page five shows the V3 clips and microSD access enlarged.
2. Print the [test gauge](STL/00_Fit_gauge.stl) first. Left to right, test the double-ended M3 insert post, M3 radio pilot, M2.5 Pi pilot, M3 clearance and 14.5 mm receiver channel. Try the inserts from both directions on the gauge. Check your actual washers and screws before fitting the electronics.
3. For **Pocket**, slice [A · base and guard](A_Base_and_guard.3mf) and [B · compute deck](B_Deck_V3.3mf). For **Stacked**, add [C · cradle](C_Optional_cradle.3mf). D and G contain pen samples only.
4. The geometry-only 3MF plates are centred on a 250 × 250 mm bed. Select your printer and material, then centre the objects on your own bed. [Individual STLs](STL/) are already upright at Z=0. Only print the 3MF or STL parts. The populated CAD documents contain electronic references too.

Suggested starting profile is PETG with a 0.4 mm nozzle, four walls, four bottom and top layers, 20% infill and supports off. Use a 0.20 mm first layer and 0.10 mm layers for B and E to reproduce their heights. Check for 29.7 mm overall on B and 0.5 mm on E in the slicer. The guard is 2.2 mm thick and works with 0.20 mm layers. Inspect the bridges over the cable arches, the 4.6 mm bridges closing the lower insert bores and the underside screw recesses on the deck. Check that the slicer crosses the short straps over the stylus channel sideways.

## Hardware and assembly

Use the end with the Pi USB and Ethernet sockets as the top of the unit. Dry-fit everything unpowered. The radio base has a longer open cutout at the bottom, toward the Micro-B and clock jacks.

1. **Prepare the empty base.** Each 8 mm wide corner post has two opposing Ø4.6 × 8.4 mm bores separated by a 1.2 mm web. Use [Bolatus M3 × 6 × 5 brass heat-set inserts](https://m.media-amazon.com/images/I/81CEChr8YsL.jpg) from the middle row of the kit. They are 6 mm long and 5 mm across the knurls. Seat four flush in the top sockets. Fit four more underneath if you plan to use the cradle. Install the inserts before mounting boards or putting the battery near the frame. The smaller board risers still use plastic threads.
2. **Fit the HackRF.** Use four M3 × 6 screws for the 1.6 mm PCB on the 3.6 mm risers with 2.5 mm pilots. Form or tap the pilot threads off the electronics. Point the single ANT jack toward the top. The PCB centre is offset 5 mm toward the Pi USB end.
3. **Populate the compute deck.** Fit the Geekworm PCB with fan, leaving off its stock base. Pass four M2.5 × 8 low button-head screws through the slotted recesses from below, with thin nuts above. Use heads up to Ø4.7 × 1.6 mm, check nut engagement and make sure the heads stay flush. The inputs face left. Fit the Pi with four M2.5 × 6 screws in the 2.1 mm pilots. Fit the microSD before closing.
4. **Seat the V3 and screen.** Insert the receiver upright with USB at the top. Test a slim USB-A extension and the left-facing SMA elbow before fitting the guard. Seat and support the HAT on its GPIO connector. The purple surround leaves a through-window for the display. Confirm nothing bears on the glass, header or flex.
5. **Close the handheld.** Run four M3 × 40 screws with 0.5 mm washers from above through the guard and deck into the radio base. Nominal penetration is 7.6 mm on the new deck and 7.1 mm on a 28 mm deck. Verify that each screw seats before bottoming out.
6. **Optional battery.** With the cradle supported, seat the bank with sockets facing the lower opening. Fit four *additional* M3 × 40 screws and 0.5 mm washers from below. Nominal penetration is 7.9 mm. Use feet tall enough to clear the underside screw heads. Avoid squeezing the pack or trapping cables. To detach, power down, unplug the bank, support its weight and undo just the four lower screws.
7. **Power routing.** Use the Geekworm input for either the short bank lead or the longer pocket lead. Retain the output connection to the Pi. Check the [Geekworm manual](https://wiki.geekworm.com/Pi5-5V5APD) against your board and bank profiles. Verify connector access, cable strain, fan clearance and operating temperature on the bench before unattended use.

## Dimensions and assumptions

| Hardware | Source and what to verify |
| --- | --- |
| HackRF One F1B02 | The [Great Scott Gadgets r9 board](https://github.com/greatscottgadgets/hackrf/blob/ec254ff7cf63326f263c4bc68dd933c15c7f1926/hardware/hackrf-one/hackrf-one.kicad_pcb) and [r10 board](https://github.com/greatscottgadgets/hackrf/blob/24b53345afb79ebe34129bb68396614ab75f5637/hardware/hackrf-one/hackrf-one.kicad_pcb) agree on J4–J7. KiCad X = 64 or 176 and Y = 104 or 171 mm, drill Ø3.2004 mm. The upright 75 × 120 PCB uses a **67 × 112** mounting grid. The reference uses r9 component placement. Check your bare board and remove any outer case. The bay allows 11.6 above the board underside and 3.6 below. The reference reaches 10.11 above and 2.895 below. The top ANT jack projects about 1.2 mm past the base edge. Check headers, USB variant and any extra shields. See the [SMA drawing](https://www.molex.com/content/dam/molex/molex-dot-com/products/automated/en-us/salesdrawingpdf/732/73251/732512123_sd.pdf) and [Sullins socket](https://www.digikey.com/en/products/detail/sullins-connector-solutions/PPPC112LFBN-RC/810250). |
| RTL-SDR Blog V3 | The [manufacturer](https://www.rtl-sdr.com/rtl-sdr-blog-v4-dongle-initial-release/comment-page-1/#comment-245005) gives 71 × 27 × 13.5 for the case and 92 overall. The upright pocket is **71.4 × 27.5 × 14.5** before the pads and springs. Endplate screws and plug offsets follow the [rear](https://www.rtl-sdr.com/wp-content/uploads/2023/03/amzn_rear_rtlsdr_v3_black.jpg) and [profile](https://www.rtl-sdr.com/wp-content/uploads/2023/03/amzn_profile_rtlsdr_v3_black.jpg) photos by approximation. The design tests a centred 11.8 × 18 USB overmould and a compact SMA elbow centred 16.6 mm from the lower case end. Verify your actual leads. |
| Pi 5 8 GB and HAT | [Pi drawing](https://pip-assets.raspberrypi.com/categories/892-raspberry-pi-5/documents/RP-008347-DS-1-raspberry-pi-5-mechanical-drawing.pdf) gives 56 × 85 and a 49 × 58 hole pitch. The [Waveshare HAT drawing](https://www.waveshare.com/img/devkit/LCD/3.5RBP/Exterior-Size.jpg) gives a 56.21 × 85.06 PCB. The model assumes 18 mm from Pi underside to HAT underside and 25.9 mm to the glass face. Check both on the seated unit. See [Display fit](#display-fit). |
| Geekworm Pi5-5V5APD | [Board and fan drawing](https://cdn.shopify.com/s/files/1/0068/8481/9002/files/Pi5-5V5A-PD-Module-IMG-9992-size.jpg?v=1773884573) and [ports](https://cdn.shopify.com/s/files/1/0068/8481/9002/files/Pi5-5V5A-PD-Module-IMG-9992-interface.jpg?v=1757564277). The 55 × 40 board has 24.2 above its mounting seat. Slots allow a 49 × 30.9–35.3 pattern. Check switch and input jack variant. |
| NOBIS 90 W 20,000 mAh | The optional pocket is 71.1 × 138.1 × 29.4. The [N2981 listing](https://www.newegg.com/green-nobis-n2981-20000-milliamp-hours/p/39G-01H0-00T15) gives 70 × 137 × 28.6. Check your variant, cable storage and port positions. |

## Validation and sources

FreeCAD checks each printable mesh and tests the electronics, insert and screw paths, cables and pen travel. The antenna checks cover both illustrated poses and the outward 90° sweeps. The stylus spring is shown relaxed. Populated assemblies show the V3 springs seated. The frame STEP files and print meshes use relaxed springs. The checks cover card withdrawal, receiver insertion and seated clearance. They do not predict spring force or fatigue. All three FreeCAD documents and four STEP files were reloaded. OrcaSlicer 2.5.5 sliced all seven plates, the eleven individual STLs and four deck and clip pairs at 0.10 mm in strict mode with supports off and no slicing warnings. The two-mark sample passed the physical fit test. Verify V3 retention, microSD travel, the full-length pen slide, assembled display, cables, cooling and antenna isolation on the physical unit.

The HackRF mechanical reference includes placements derived from Great Scott Gadgets hardware under [CERN-OHL-P v2](refs/hackrf-LICENSE.txt). [hackrf.py](hackrf.py) and [the placement table](refs/hackrf.csv) record the source revision, modifications and attribution. The V3 case and other reference shapes were constructed here from the dimensions and photos above.

## Regeneration

Use an empty output directory. With a Python matching FreeCAD and the library path on this Arch machine, run these from the project root.

```sh
out=$(mktemp -d)
export PYTHONPATH=/usr/lib/freecad/lib
python -B cad/legacy/frame.py "$out"
python -B cad/legacy/models.py "$out/meshes"
python cad/legacy/viewer.py "$out/meshes" "$out/Viewer.html"
python -B cad/legacy/template.py "$out/Fit-check.pdf"
mkdir -p "$out/Views"
pdftoppm -f 3 -singlefile -r 150 -png "$out/Fit-check.pdf" "$out/Views/Layout"
DUALITY_OUTPUT="$out" freecad "$PWD/cad/legacy/build_views.FCMacro"
```

The paper template uses Pycairo and the sketch export uses Poppler. The macro uses the FreeCAD GUI for colored document export. The temporary meshes include electronics and are solely for the viewer and rendering. To render with Blender 5.3, run the following command for each of `Preview`, `Card`, `Receiver`, `Display`, `Layers`, `Stylus`, `Grip`, `Clips`, `Tests`, `Antennas`, `Radios`, `Guide` and `Exploded`. The last mode also saves the animated Blender project in the render folder when `PACK=1`. Move `Layers.blend` into `CAD/` when packaging.

```sh
PACK=1 blender -b --factory-startup -noaudio --python-exit-code 1 \
    --python cad/legacy/render.py -- "$out/meshes" "$out/Views" Exploded
```

The [corner fastener dimensions](fasteners.py) drive the printable sockets, installed inserts and fit drawing. The gold rings model the installed insert at the bore diameter. The knurls displace plastic during installation. Edit shared datums in [layout.py](layout.py), printable geometry in [frame.py](frame.py), electronics in [electronics.py](electronics.py) and [hackrf.py](hackrf.py), and assembly offsets in [models.py](models.py). Update the dimensioned drawing and render layout when changing a component footprint or layer height.
