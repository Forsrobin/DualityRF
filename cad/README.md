# DualityRF V3 · 4.3″ DSI fit study

The [Waveshare 4.3inch DSI LCD at Electrokit](https://www.electrokit.com/4.3lcd-800x480px-dsi-med-touch) fits the modeled stack in portrait. Keep the **HackRF base, inserts and removable NOBIS cradle**. Only the black deck and purple guard change. This design has passed digital checks and still needs a physical test.

For the 3.5″ SPI HAT, see the [V2.2 archive](legacy/README.md). Both versions use the HackRF base, optional cradle and shared generator code in `legacy/`.

[Open the offline viewer](Viewer.html) · [Exploded guide](Views/Guide.jpg) · [Print the A4 outline at 100%](Fit-check.pdf) · [Screen close-up](Views/Display.jpg)

![The assembled Pocket and Stacked frames with straight and folded antennas](Views/Preview.jpg)

| Configuration | Width × length × height | Assembly |
| --- | --- | --- |
| Pocket, external USB-C power | 111.7 × 150.5 × 55.4 mm | [Pocket.FCStd](CAD/Pocket.FCStd) |
| Stacked, optional battery installed | 111.7 × 150.5 × 87.0 mm | [Stacked.FCStd](CAD/Stacked.FCStd) |

Dimensions cover printed parts. Allow extra space for plugs, cables, whips, feet and screw heads. The left bay adds 19.3 mm to the previous maximum width. Depth increases by 5.5 mm. To check the grip before ordering, place the [paper template](Fit-check.pdf) over the existing base with the four black rings centred on the inserts.

## What changes

![With the guard removed, the 120 mm DSI route runs from the Pi to the panel above the fan. The right view shows the seated panel.](Views/DSI.jpg)

- The Pi 5 moves 8 mm toward the centre. USB and Ethernet stay at the top. The microSD window follows the reader. Lift the deck off the base to withdraw the card.
- The display is supported by its four outer bosses. The guard bears on the deck posts. The glass sits nominally 0.1 mm below the rim, with its perimeter free of clamping pressure.
- The RTL-SDR Blog V3 slides into the left bay from above with the guard off. Its clips, upward USB orientation and left SMA elbow move 20 mm together. The HackRF antenna still exits at the top.
- The Geekworm board turns 180° so the switch is visible through the opening below the fan grille. The two inputs face right. The outputs face left, so the Pi power lead needs to cross to the other side externally.
- The original right pen rail is preserved. The plastic Nintendo DS pen shown for size will not operate this capacitive panel. Use a finger or a compatible capacitive pen. Check the diameter, tip and clip before relying on the old slot.

[FreeCAD exploded assembly](CAD/Exploded.FCStd) · [Upper frame STEP](CAD/Upper_frame.step) · [Blender assembly](CAD/Layers.blend) · [Exploded rendering](Views/Exploded.jpg)

![HackRF base, compute deck, display and optional cradle laid out separately](Views/Layers.jpg)

Open Viewer.html locally with WebGL enabled. Choose Pocket or Stacked, then drag the separation slider. For a side view, choose **DSI path · estimate** and lift the screen. The orange strip shows the seated routing concept. It stays with the Pi during separation. In Blender, scrub frames 1–100. The original launcher on the glass illustrates scale. The [Pi image guide](../docs/PI_IMAGE.md#display-and-touch) covers the 480 × 800 DSI profile, ribbon connection and touch orientation. Check the [native UI previews](../docs/UI.md) for the current layout.

## Before ordering

1. Confirm Electrokit item **4103 5687** is a Pi 5 compatible revision. [Waveshare's guide](https://www.waveshare.com/wiki/4.3inch_DSI_LCD) specifies Rev 2.2 for direct Pi 5 operation and describes startup problems with earlier boards. The [manufacturer drawing](https://www.waveshare.com/img/devkit/LCD/4.3DP/Exterior-Size.jpg) shows a 68 × 106 mm PCB and 61.8 × 99.3 mm outer mounting pattern in portrait.
2. Use the **120 mm 22-to-15-pin DSI lead** listed by Electrokit. The estimated path uses 109.85 mm outside the sockets. Allow about 5 mm per end for seating. The routing study shows the available space. Actual tail lengths, contact orientation, bend radius, lateral offset and slack need a dry fit. Keep the flex away from the fan and avoid sharp creases.
3. Check the [Geekworm board and fan](https://cdn.shopify.com/s/files/1/0068/8481/9002/files/Pi5-5V5A-PD-Module-IMG-9992-size.jpg?v=1773884573) without its factory base. The DSI socket reaches down to 21.28 mm above the deck floor near the edge of the fan. The modeled fan hardware reaches 19.7 mm. Check the wire loop and any cooler on the Pi separately.
4. Use slim plugs. The test envelopes allow 11.6 mm wide USB-C mouldings at the power module, 12.5 mm at the Pi and 11.8 mm across the upright receiver extension. Check the actual strain relief and cable bends. The external leads are omitted from the views.

## Print and dry-fit

| Part | Geometry-only plate | Alternate mesh | Print height |
| --- | --- | --- | --- |
| Black Pi deck with receiver and pen rails | [B](B_DSI_deck.3mf) | [02](STL/02_DSI_deck.stl) | 29.7 mm |
| Purple guard with recessed screw seats | [F](F_DSI_guard.3mf) | [03](STL/03_DSI_guard.stl) | 7.7 mm |

Use one format per part. Print flat as supplied. The reference slice uses a 0.4 mm nozzle, 0.10 mm layers, four walls, 20% infill and supports off. Inspect the cable bridges and screw recesses in your slicer. Reuse [base 01](legacy/STL/01_HackRF_base.stl) and, if desired, [cradle 04](legacy/STL/04_Optional_cradle.stl).

1. Dry-fit with power disconnected. Install the Pi with four M2.5 × 6 screws in the pilots. Install the turned Geekworm module with four low-head M2.5 × 8 screws through the slotted recesses and thin nuts above. See the [original fastener instructions](legacy/README.md#hardware-and-assembly).
2. Insert the receiver, fit the elbow and check both USB leads. Connect the DSI cable while the display is supported. Lower the display onto its four dedicated pillars with the connector toward the fan.
3. From the underside of the loose deck, use **four M2.5 × 25 mm low-head screws** into the outer LCD bosses. The model uses Ø4.7 × 1.65 mm heads and 2.74 mm nominal engagement. Verify thread size and depth on the shipped board. Stop if a screw bottoms out or any post or cable lifts the panel.
4. Seat the guard without loading the glass. Reuse the four upper M3 × 40 screws and 0.5 mm washers in the recessed seats. The original Ø4.6 mm bores and M3 × 6 × 5 inserts remain unchanged. The optional cradle retains its independent screws from below.

## Checks and source models

FreeCAD checked the printed solids, loaded assembly, mounting holes, accessible plug envelopes, switch, card withdrawal, receiver insertion and antenna sweeps. The closest computed guard clearance to the touch assembly is 0.537 mm, including the edge of the flex. The PCB clearance is 0.8 mm. Both exported STL meshes are single closed solids. The STL and 3MF files sliced in OrcaSlicer 2.5.5 in strict mode with no warnings. The three coloured FreeCAD assemblies and the upper frame STEP were reopened and checked.

The [Waveshare STEP archive](https://www.waveshare.net/w/upload/2/28/4.3inch_DSI_LCD_Drawing.zip) supplies the screen, PCB, bosses and connector surfaces. The [Pi 5 STEP](https://datasheets.raspberrypi.com/rpi5/RaspberryPi5-step.zip) supplies the Pi geometry under its [MIT licence](Pi5-LICENSE.txt). The Pi clearance pass checks all 2,689 source solids against the deck and ribbon region. The portable assemblies omit small passives and add simplified micro HDMI shells. Radio, power module, pen and battery references carry over from [V2.2](legacy/README.md#validation-and-sources), including the [HackRF attribution and licence](legacy/refs/hackrf-LICENSE.txt).

The model cannot establish RF performance, spring force, thermal performance or print shrinkage. Test the final cable route in the case at 433.800 MHz ±40 kHz with the display both idle and refreshing before relying on auto-capture.

## Rebuild

Run from the repository root with the [existing FreeCAD, Pycairo and Blender setup](legacy/README.md#regeneration). Use fresh directories. The two reference file hashes in [hardware.py](hardware.py) protect the mapping of STEP solids to devices. If a download changes, inspect its geometry before updating that mapping.

```sh
refs=$(mktemp -d)
out=$(mktemp -d)
curl -fLsS https://www.waveshare.net/w/upload/2/28/4.3inch_DSI_LCD_Drawing.zip -o "$refs/display.zip"
curl -fLsS https://datasheets.raspberrypi.com/rpi5/RaspberryPi5-step.zip -o "$refs/pi.zip"
unzip -p "$refs/display.zip" '4_3inch-dsi-lcd-V1.stp' > "$refs/display.stp"
unzip -p "$refs/pi.zip" 'rpi-5b_no_graphics.step' > "$refs/pi.step"
export PYTHONPATH=/usr/lib/freecad/lib
/usr/bin/python -B cad/build.py "$out" "$refs"
/usr/bin/python -B cad/paper.py "$out/Fit-check.pdf"
/usr/bin/python -B cad/legacy/viewer.py "$out/meshes" "$out/Viewer.html"
DUALITY_BATCH=1 DUALITY_REFS="$refs" DUALITY_OUTPUT="$out" QT_QPA_PLATFORM=offscreen freecad "$PWD/cad/build_views.FCMacro"
for view in Preview Display DSI Layers Guide Exploded; do
    PACK=1 blender -b --factory-startup -noaudio --python-exit-code 1 \
        --python cad/legacy/render.py -- "$out/meshes" "$out/Views" "$view"
done
mv "$out/Views/Layers.blend" "$out/CAD/"
```

The intermediate meshes and Pi BRep cache stay in the temporary directory. Copy only the plates, STL, CAD, Views, PDF and viewer after checking the results.
