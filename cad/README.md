# DualityRF V2.1 · modular handheld

The **HackRF plate is the base**. Four upper screws hold the electronics and screen together. A second set of four screws enters the base from below to attach the optional battery cradle. The Geekworm power board stays on the compute deck in both configurations.

**Stylus update.** Reload just [plate B](B_Deck_V3.3mf) or [02 · Compute deck](STL/02_Deck_V3.stl) for the right-hand stylus slot. Keep the existing HackRF base, display guard and battery cradle. The base still uses the tested Ø4.6 mm bores for the Bolatus M3 × 6 × 5 inserts.

![Pocket power at left, stacked battery at right](Views/Preview.jpg)

| Configuration | Printed parts | Frame size in mm | FreeCAD | Frame STEP |
| --- | --- | --- | --- | --- |
| Pocket · external USB-C lead | 01, 02, 03 | 85.4 × 150.5 × 50.4 | [Pocket](CAD/Pocket.FCStd) | [3 pieces](CAD/Pocket_frame.step) |
| Stacked · cradle mounted | 01, 02, 03, 04 | 85.4 × 150.5 × 82 | [Stacked](CAD/Stacked.FCStd) | [4 pieces](CAD/Stacked_frame.step) |

The pocket configuration removes 31.6 mm of printed height. Measurements exclude screws, rubber feet, screen glass, connectors and cables. The base is 1.4 mm wider and 0.5 mm longer than V2 to add plastic around the new threaded sockets. The USB-C input cable illustrates routing. Other leads are omitted.

To match the previews, print **plate B in black** for the tall Raspberry Pi deck. Use **purple for plate A** (HackRF base and display guard) and **plate C** (optional battery cradle). The STL and 3MF files contain geometry only.

## Original Nintendo DS stylus

![Right side of the compute deck with the stylus partly withdrawn](Views/Stylus.jpg)

Hold the screen upright with the Pi USB ports at the top. Slide the stylus **tip first from the right**, with the raised pull tab toward the screen and the small bump toward the HackRF. The tab stops at the mouth, with the end about 0.8 mm inside the edge. Grip the tab from below with a fingernail and pull straight out. Select **DS stylus** in [Viewer.html](Viewer.html) and move the slider between Stowed and Withdrawn to see the motion.

The design targets the [original NTR-004](https://www.lucklessheaven.com/nintendo-ds-hardware) at 75 mm long with an assumed 4 mm barrel. The 12.4 mm tab length and bump position 5.4 mm from the end are estimates from the [reference photo](https://irp.cdn-website.com/1677e7ce/dms3rep/multi/opt/NTR-004-1920w.png). The sleeve has a 4.5 × 4.4 mm passage. Two flexible cheeks narrow to 3.6 mm at rest, and the bump seats behind a small ramp.

1. Check that the pen works on your touchscreen. Print [05 · Stylus fit sample](STL/05_Stylus_fit.stl) in the deck filament and orientation. It tests the entrance, springs and stop in about 3 g of plastic. The tip passes through the short sample.
2. Check that the pen seats without forcing it, stays in when the opening faces down, and releases with a fingernail. If needed, adjust `pen_grip` in [frame.py](frame.py) and regenerate the sample. Increasing the gap loosens the grip.
3. After printing the deck, check the full sleeve for bridge sag or strings. Dry-fit both boards before assembly. The sleeve leaves 0.25 mm per board edge and at least 0.5 mm to the modeled SMA connector and elbow. Route wiring under the arch. Check your actual connector, switch and cables.

## Inspect the assembly

Open [Viewer.html](Viewer.html) locally in a modern WebGL browser. All geometry and the screen texture are embedded. Switch between Pocket and Stacked, drag to rotate, Shift-drag to pan and scroll to zoom. Move the slider to separate the levels. Select an individual layer and move the slider again to lift its electronics off the printed part.

- [Annotated exploded view](Views/Guide.jpg) and [full-resolution exploded render](Views/Exploded.jpg)
- [Exploded FreeCAD document](CAD/Exploded.FCStd) with one group per electronic module and printed part. Hide both optional groups for the pocket version.
- [Blender assembly](CAD/Layers.blend) with packed screen texture. Scrub from frame 1, assembled, to frame 100, exploded.
- [Radio close-up](Views/Radios.jpg) and individual STEP references for the [HackRF One](CAD/HackRF_One.step) and [RTL-SDR Blog V3](CAD/RTL_SDR_Blog_V3.step).

![Left to right, the HackRF in its base, V3 beside the Pi and Geekworm, display in the guard, and pack inside its cradle](Views/Layers.jpg)

## Before printing

1. Print page one of the [A4 fit check](Fit-check.pdf) at 100%. Check the 100 mm scale. Compare the four mounting holes of your bare F1B02, its tallest sockets, and the HAT outline. Page two shows the two independent fasteners inside each post.
2. Print the [test gauge](STL/00_Fit_gauge.stl) first. Left to right, test the double-ended M3 insert post, M3 radio pilot, M2.5 Pi pilot, M3 clearance and 14.5 mm receiver channel. Try the inserts from both directions on the gauge. Check your actual washers and screws before fitting the electronics.
3. For **Pocket**, slice [A · base and guard](A_Base_and_guard.3mf) and [B · compute deck](B_Deck_V3.3mf). For **Stacked**, add [C · cradle](C_Optional_cradle.3mf). The V2 cradle is identical and can be reused. V2.1 changes both the base and the receiver bay. Use the new screw lengths.
4. The geometry-only 3MF plates are centred on a 250 × 250 mm bed. Select your printer and material, then centre the objects on your own bed. [Individual STLs](STL/) are already upright at Z=0. Only print the 3MF or STL parts. The populated CAD documents contain electronic references too.

Suggested starting profile is PETG with a 0.4 mm nozzle, 0.20 mm layers, four walls, four bottom and top layers, 20% infill and supports off. Inspect the bridges over the SMA elbow and wiring arch, the 4.6 mm bridges closing the lower insert bores and the underside screw recesses on the deck. Check that the slicer crosses the short straps over the stylus channel sideways. The sample slices used about 65.7 cm³ of material for the handheld and another 34.2 cm³ for the cradle.

## Hardware and assembly

Use the end with the Pi USB and Ethernet sockets as the top of the unit. Dry-fit everything unpowered. The radio base has a longer open cutout at the bottom, toward the antenna and push buttons.

1. **Prepare the empty base.** Each 8 mm wide corner post has two opposing Ø4.6 × 8.4 mm bores separated by a 1.2 mm web. Use [Bolatus M3 × 6 × 5 brass heat-set inserts](https://m.media-amazon.com/images/I/81CEChr8YsL.jpg) from the middle row of the kit. They are 6 mm long and 5 mm across the knurls. Seat four flush in the top sockets. Fit four more underneath if you plan to use the cradle. Install the inserts before mounting boards or putting the battery near the frame. The smaller board risers still use plastic threads.
2. **Fit the HackRF.** Use four M3 × 6 screws for the 1.6 mm PCB on the 3.6 mm risers with 2.5 mm pilots. Form or tap the pilot threads off the electronics. Face the antenna jack toward the lower opening and the Micro-B and two clock ports toward the top.
3. **Populate the compute deck.** Fit the Geekworm PCB with fan, leaving off its stock base. Pass four M2.5 × 8 low button-head screws through the slotted recesses from below, with thin nuts above. Use heads up to Ø4.7 × 1.6 mm, check nut engagement and make sure the heads stay flush. The inputs face left. Fit the Pi with four M2.5 × 6 screws in the 2.1 mm pilots. Fit the microSD before closing.
4. **Seat the V3 and screen.** Insert the receiver upright with USB at the top. Test a slim USB-A extension and a short SMA elbow or flexible pigtail exiting left. Seat and support the HAT on its GPIO connector. The purple surround leaves a through-window for the display. Confirm nothing bears on the glass, header or flex.
5. **Close the handheld.** Run four M3 × 40 screws with 0.5 mm washers from above through the guard and deck into the radio base. The nominal penetration is 7.1 mm. Verify that each screw seats before bottoming out. The unit is now mechanically complete.
6. **Optional battery.** With the cradle supported, seat the bank with sockets facing the lower opening. Fit four *additional* M3 × 40 screws and 0.5 mm washers from below. Nominal penetration is 7.9 mm. Use feet tall enough to clear the underside screw heads. Avoid squeezing the pack or trapping cables. To detach, power down, unplug the bank, support its weight and undo just the four lower screws.
7. **Power routing.** Use the Geekworm input for either the short bank lead or the longer pocket lead. Retain the output connection to the Pi. Check the [Geekworm manual](https://wiki.geekworm.com/Pi5-5V5APD) against your board and bank profiles. Verify connector access, cable strain, fan clearance and operating temperature on the bench before unattended use.

## Dimensions and assumptions

| Hardware | Source and what to verify |
| --- | --- |
| HackRF One F1B02 | This reference uses the [Great Scott Gadgets v10 KiCad board](https://github.com/greatscottgadgets/hackrf/blob/24b53345afb79ebe34129bb68396614ab75f5637/hardware/hackrf-one/hackrf-one.kicad_pcb). Its 75 × 120 PCB uses a **67 × 112** mounting grid with 3.2 mm holes. V2 used 67.3 × 112.3. Check your clone and remove any outer case. The bay allows 11.6 above the board underside and 3.6 below. The reference reaches 10.11 above and 2.895 below. The two clock SMA tips extend 1.18 beyond the frame. Check headers, USB variant and any extra shields. See the [SMA drawing](https://www.molex.com/content/dam/molex/molex-dot-com/products/automated/en-us/salesdrawingpdf/732/73251/732512123_sd.pdf) and [Sullins socket](https://www.digikey.com/en/products/detail/sullins-connector-solutions/PPPC112LFBN-RC/810250). |
| RTL-SDR Blog V3 | The [manufacturer](https://www.rtl-sdr.com/rtl-sdr-blog-v4-dongle-initial-release/comment-page-1/#comment-245005) gives 71 × 27 × 13.5 for the case and 92 overall. The upright pocket is **72 × 28 × 14.5**. Endplate screws and plug offsets follow the [rear](https://www.rtl-sdr.com/wp-content/uploads/2023/03/amzn_rear_rtlsdr_v3_black.jpg) and [profile](https://www.rtl-sdr.com/wp-content/uploads/2023/03/amzn_profile_rtlsdr_v3_black.jpg) photos by approximation. The design tests a centred 11.8 × 18 USB overmould and an 11 mm diameter SMA connection turning within 19 mm of the case. Verify your actual leads. |
| Pi 5 8 GB and HAT | [Pi drawing](https://pip-assets.raspberrypi.com/categories/892-raspberry-pi-5/documents/RP-008347-DS-1-raspberry-pi-5-mechanical-drawing.pdf) gives 56 × 85 and a 49 × 58 hole pitch. The assumed 3.5-inch 480 × 320 HAT sits 18 above the Pi underside, centred in a 58 × 87 opening. The reference glass projects 1.6 above the guard. Verify your connector height, support and offset. |
| Geekworm Pi5-5V5APD | [Board and fan drawing](https://cdn.shopify.com/s/files/1/0068/8481/9002/files/Pi5-5V5A-PD-Module-IMG-9992-size.jpg?v=1773884573) and [ports](https://cdn.shopify.com/s/files/1/0068/8481/9002/files/Pi5-5V5A-PD-Module-IMG-9992-interface.jpg?v=1757564277). The 55 × 40 board has 24.2 above its mounting seat. Slots allow a 49 × 30.9–35.3 pattern. Check switch and input jack variant. |
| NOBIS 90 W 20,000 mAh | The optional pocket is 71.1 × 138.1 × 29.4. The [N2981 listing](https://www.newegg.com/green-nobis-n2981-20000-milliamp-hours/p/39G-01H0-00T15) gives 70 × 137 × 28.6. Check your variant, cable storage and port positions. |

## Validation and sources

Digital checks cover print-solid validity, board clearances, connector access, opposing screw paths and the two tested Geekworm mounting pitches. All six STL files reopened as closed, single meshes. OrcaSlicer 2.5.5 sliced all six meshes and all three plates in strict mode with supports off and no slicing warnings. The three FreeCAD documents and four STEP files were reloaded. The stylus check covers the seated reference, the shaft path with the cheeks spread and the external tab clearance. Spring force, capture of the bump, actual hardware fit, load and cooling still need physical testing.

The HackRF mechanical reference includes placements derived from Great Scott Gadgets hardware under [CERN-OHL-P v2](refs/hackrf-LICENSE.txt). [hackrf.py](hackrf.py) and [the placement table](refs/hackrf.csv) record the source revision, modifications and attribution. The V3 case and other reference shapes were constructed here from the dimensions and photos above.

## Regeneration

Use an empty output directory. With a Python matching FreeCAD and the library path on this Arch machine, run these from the project root.

```sh
out=$(mktemp -d)
export PYTHONPATH=/usr/lib/freecad/lib
python -B cad/frame.py "$out"
python -B cad/models.py "$out/meshes"
python cad/viewer.py "$out/meshes" "$out/Viewer.html"
python cad/template.py "$out/Fit-check.pdf"
DUALITY_OUTPUT="$out" freecad "$PWD/cad/build_views.FCMacro"
```

The paper template uses Pycairo. The macro uses the FreeCAD GUI for colored document export. The temporary meshes include electronics and are solely for the viewer and rendering. To render with Blender 5.3, run the following command for each of `Preview`, `Layers`, `Stylus`, `Radios`, `Guide` and `Exploded`. The last mode also saves the animated Blender project when `PACK=1`.

```sh
PACK=1 blender -b --factory-startup -noaudio --python-exit-code 1 \
    --python cad/render.py -- "$out/meshes" "$out/Views" Exploded
```

The [corner fastener dimensions](fasteners.py) drive the printable sockets, installed inserts and fit drawing. The gold rings model the installed insert at the bore diameter. The knurls displace plastic during installation. Edit frame dimensions in [frame.py](frame.py), electronics in [electronics.py](electronics.py) and [hackrf.py](hackrf.py), and assembly offsets in [models.py](models.py). Update the dimensioned drawing and render layout when changing a component footprint or layer height.
