# DualityRF on the Pi touchscreen

| Launcher | Capture | Numeric entry |
| --- | --- | --- |
| [![Home on DSI](preview/dsi-home.png)](preview/dsi-home.png) | [![Capture on DSI](preview/dsi-capture.png)](preview/dsi-capture.png) | [![Editing frequency on DSI](preview/dsi-keypad.png)](preview/dsi-keypad.png) |

These are native 480 × 800 offscreen captures. The [SPI previews](preview/interface.png),
[boot sequence](preview/boot.mp4) and [program gallery](preview/programs.png) show the compact layout.

## Display and navigation

The default profile is **480 × 800 portrait** for the 4.3″ Waveshare DSI panel.
The [Pi launcher](PI_IMAGE.md#display-and-touch) rotates the 800 × 480 surface
and pairs it with the matching touch transform. The SPI profile remains **320 × 480**.
Both use a fixed-size Qt window. `--kiosk` requests fullscreen and always-on-top.

Run `./build/release/src/duality_rf` for the desktop DSI layout or
`DUALITYRF_DISPLAY=spi ./build/release/src/duality_rf` for the compact version.
For a hardware-free preview, use an existing empty directory for `DUALITYRF_PREVIEW_DIR`
and run the offscreen test executable after a debug build.

```sh
DUALITYRF_PREVIEW_DIR="$(mktemp -d)"
export DUALITYRF_PREVIEW_DIR
QT_QPA_PLATFORM=offscreen ./build/debug/duality_tests
echo "$DUALITYRF_PREVIEW_DIR"
```

`MainWindow` owns the root `QStackedWidget`. `SplashPage` reveals the radio tower, expanding waves, stencilled wordmark and progress segments over 1.9 seconds. This is a timed animation. Device discovery runs independently and can finish later. The splash is released after the switch to `HomePage`.

The launcher uses a **4 × 4 grid** on both displays. The nine apps fill it from the top left. Additional rows scroll vertically once all 16 spaces are filled. The RX and TX selectors sit above the grid. Tap [**Settings**](preview/dsi-settings.png) between the clock and Exit to browse recordings in **Sessions**, compare them in **Debug** or check the version in **About**. Back returns to Settings, then to the launcher.

You can also open a session directly from **FOB** or **Capture**. Back then returns to that app. Opening **Devices** through an RX or TX selector also preserves the calling page.

Each `ProgramScreen` has a 46 px header (40 px on SPI) with Back, a title, optional help and device selectors. The status bar stays hidden on the launcher and the Settings menu.

| Screen | Main components |
| --- | --- |
| Devices | Shared RX and TX selection, rescan, receiver corrections, saved preferences |
| FOB, Capture, Looking | `ProgramLayout::receiver`, control tabs, `VizPanel`, FFT and waterfall. FOB and Capture share `SessionList`. |
| Remote | Eight named keys, a touch keyboard, auto-capture with live spectrum and one-shot playback |
| Sessions | `SessionList`, [recording waveform previews](preview/recordings.png), recording details and `PlaybackPanel` |
| Jam, Morse, Repeater | `ProgramLayout::dualPlot`, scrollable controls and a visible action button above the plots |
| Identifier | Band and trigger settings, circular spectrum, live peak and locked burst centre |
| Debug | Asynchronous A/B measurements and spectra, offline waterfall for recording A |
| About | Application version and project information |

## FOB

[Watch the 10-second preview](preview/fob.mp4) or [open the Live screen](preview/dsi-fob.png).
Both use simulated receiver data and file events.

**Live** shows the frequency, sample rate and gain. Tap **RX** in the header to
choose a receiver. **Monitor** displays the spectrum without saving files.
**Record** listens for signals to save automatically. **Stop** stays above the
plot on every tab while the receiver runs.

During receive-only operation, the arcs indicate that the receiver is running.
The meter follows the strongest bin across the displayed FFT data. A pulse,
checkmark and duration confirm that a recording finished saving.

**Tuning** groups the receiver and auto-capture settings. **Sessions** opens
the recording list. **TX** stays locked without a selected transmitter.
Clearing that selection also clears the transmit and replay toggles.

The read-only strip above the plot shows **REPLAY OFF** or **REPLAY ON**.
The [coral warning](preview/fob-warning.png) appears when the settings allow
transmission. It can appear while the radio is idle.

## Identifier

[Watch a scan from standby to lock](preview/identifier.mp4). The video uses
synthetic IQ samples and the same dial and burst detector as the application.

| Standby | Searching | Signal locked |
| --- | --- | --- |
| [![Tuned band and trigger](preview/identifier-idle.png)](preview/identifier-idle.png) | [![Live FFT and offset](preview/identifier-search.png)](preview/identifier-search.png) | [![Held burst spectrum](preview/identifier-lock.png)](preview/identifier-lock.png) |

Select an RX device, choose the band and set **Peak level**. On standby the
dial shows the tuning, band edges and dashed trigger arc. **Start** activates
the receiver. Frequency increases clockwise from the lower left. Twelve
o’clock is the tuned frequency. The sweep shows scan activity. It gives no
directional information about the source.

- **Searching** shows the strongest live FFT bin even below the trigger.
  The dial adapts to the noise floor. Background bars stay short and dim,
  and stronger signals rise into bright teal. A gold marker picks out a
  peak at least 6 dB above the displayed background. The dashed purple arc
  follows the dial scale. The numbers and bottom meter stay in absolute dB.
- **Tracking** starts when any bin exceeds the trigger. A gold arc appears
  on the outer rim and the peak reading turns gold. The readout holds the
  strongest peak while the live bars follow the incoming signal.
- **Signal locked** freezes the burst envelope after 200 ms of quiet or
  3 seconds from onset. The centre is the power-weighted frequency of the
  strongest group of peaks. **Reset** re-arms without restarting the receiver.
  **Stop** returns to the band and level controls.

## Remote

| Saved keys | Learning a key |
| --- | --- |
| [![Eight remote keys with three examples](preview/remote.png)](preview/remote.png) | [![Name and auto-capture controls](preview/remote-setup.png)](preview/remote-setup.png) |

These previews use simulated recordings. Keys start empty on first launch.

1. Select the receiver with **RX**, open **Remote** and tap an empty key. Tap
   **Name** to label it. Set the frequency and adjust the detection settings.
2. Tap **Auto Capture**, then press your original remote once. The live spectrum
   shows the selected band. After the first complete burst the key appears in
   the grid. **Cancel** or **Back** stops learning.
3. Select a transmitter with **TX**, check the gain and tap a saved key to send
   once at its stored frequency and sample rate. **Stop** or **Back** interrupts
   playback. Leaving Remote also stops the radio.
4. Choose **Edit Keys** before tapping a saved key to rename, replace or delete
   it. A replacement takes effect only after a successful recording.

Use this with your own fixed-code devices on frequencies you can transmit on.
A recorded signal cannot generate fresh rolling codes. Back up the
[Remote directory](STORAGE.md#remote-keys) before reflashing your card.

## Auto-capture timing

FOB and Capture in Auto mode share their recorder with Remote. **Hang time** is
the quiet interval that ends a burst. Each program defaults to 250 ms and
remembers its own settings. Set a longer time if gaps within a transmission cause
multiple files. Each fresh in-band detection above the release threshold
restarts this interval. Measure save latency from the end of the signal.
The recorder filters and stages the file while the signal is present.

## Devices

[Watch a simulated scan and selection](preview/devices.mp4). The console scans
at startup. After connecting a radio, open **Devices** and tap **Rescan**.
The sweep runs during discovery. If no radios are found, the dial pulses once
and settles. The previous scan results stay visible during a rescan.

Tap a radio to select it. A teal check marks the receiver and a coral check
marks the transmitter. **Clear** removes just that section’s selection.
The TX check indicates which radio an app can use. Transmit frequency and
gain are set in each app. A radio marked **RX + TX** supports both roles,
which may require taking turns on the same hardware.

Tap the **RX** or **TX** badge to jump to that section. When a radio reports
a serial number, the console saves it with the name to distinguish identical
models across scans.

## Receiver corrections

The switches at the bottom of **Devices** save immediately. Changes apply
to all receivers on the next receive start. Stop and restart LOOKING to
apply changes while monitoring.

![Simulated receiver and transmitter selection with inline RX corrections](preview/rx-corrections.png)

| Control | Default | When to use it |
| --- | --- | --- |
| Remove DC offset | On | Suppresses a stationary spike at the hardware tuning frequency. A continuous carrier exactly there can also fade. |
| Balance I/Q | Off | Estimates gain and phase mismatch to suppress mirror images. Leave this off for signals with intentionally unequal I and Q. |
| Offset tuning | Off | Moves the tuner away from the desired centre, then shifts the samples back digitally. It protects a carrier at the centre when DC removal is on. The outer edges of the spectrum roll off. |

At 433.900 MHz and 2 MS/s, offset tuning normally puts the tuner at
434.025 MHz. Both the display and saved IQ remain centred at 433.900 MHz.
Leave DC removal on when using offset tuning to suppress the displaced spike.
The offset is independent of any transmit settings. Select all three off for
uncorrected IQ. Existing capture-range filters still apply.

## Color and type

The purple twilight skyline, weathered mast illustration and cut lettering live in `components/Artwork.cpp`. Qt draws and caches the artwork locally. The interface uses clearer solid surfaces behind values and controls. `Theme::apply` loads the Noto Sans and Noto Sans Mono fonts from the application resources and applies the Fusion style, Qt palette and stylesheet.

| Role | Color | Use |
| --- | --- | --- |
| Base and panel | `#111117`, `#24242e` | Background and control plates |
| Paper and muted | `#f3f0fa`, `#b6b4c3` | Primary text and secondary labels |
| Violet accent | `#c396ff` | Selected tabs, focus, primary actions, trace B |
| Selected and pressed surfaces | `#37284e`, `#593d78` | Lists, tab backgrounds, keypad header and checkbox border |
| RX | `#75dec4` | Receiver, incoming signal and trace A |
| TX | `#ff795e` | Transmitter, destructive actions and warnings |
| Scope | `#0b0c14` | Plot field and list background |

Use `Theme::setRole` for standard widgets and the same tokens in custom painters. Keep labels and state indicators legible independently of color. The DSI profile uses 13 px body type and 38 px standard controls. `Theme::px` scales the controls and custom labels. `Theme::artPx` scales the boot artwork to the full panel width.

## Touch and motion

- Form pages use `ProgramLayout::scroll` for vertical touch scrolling. Pass `wrapInScrollArea = false` for panels with a scrolling viewport of their own.
- On DSI, Capture, Looking and FOB give unused form space to the plot. Compare [manual capture](preview/dsi-capture.png) with [auto capture](preview/dsi-auto.png). Switching modes makes room for the peak level, capture range and hang time while keeping the plot visible.
- `Motion::switchPage` grabs the outgoing frame and switches immediately. A 160 ms slide and fade covers the change, absorbing taps while the new page is obscured. Leave handlers run during the switch so stop actions never wait on animation.
- Tap the value in a numeric field to open `NumpadOverlay` above or below the field. The first digit replaces the old value. Use `DEL` to edit the existing digits or `C` to clear. The pad shows the permitted range for invalid values. **OK** or Enter applies the draft. **Cancel**, Escape or a tap outside discards it. The side arrows step directly. Negative-only ranges add the minus sign automatically.
- In **Morse**, tap **Edit** for the [touch keyboard](preview/morse-keyboard.png). The original text stays intact until you confirm. A physical keyboard still works in the message field.
- On DSI, pinch the spectrum to zoom around the frequency between your fingers. Drag to pan and double-tap to reset. Mouse wheel zoom and double-click reset remain available.
- `TouchDialogs` keeps file selection and deletion prompts 448 px wide on DSI and 300 px wide on SPI. The IQ picker loads folders asynchronously. **All files** includes hidden folders such as `~/.local`. Deletion prompts default to Cancel.
- Keep idle work small. The launcher's clock stops offscreen. Draw static artwork once and animate only the changing parts. Avoid sleeps and nested event loops for transitions.

## Plots and responsiveness

`SpectrumWidget` takes the strongest bin in each horizontal pixel when compressing a trace. A separate frequency strip keeps labels clear of the waveform. `WaterfallWidget` uses the same peak-preserving reduction and a 256-entry color lookup table. A circular RGB32 image of at most 480 × 512 pixels uses 960 KiB per populated DSI history (640 KiB on SPI). Painting the newest row at the top takes at most two image draws.

`RecordingAnalyzer` does file reads, averaging, cache work and offline waterfall generation on a worker. Changing selection or leaving Debug invalidates earlier comparison results. `SessionList` refreshes when visible so hidden copies skip redundant metadata reads.

The [session browser](preview/sessions-list.png) separates time and date from
recording count. A suffix such as `/ 001` distinguishes sessions created in
the same second. The newest session has a teal folder and a **Latest** label.
The same list appears in FOB and Capture.

Inside a session, each row shows frequency and duration above the filename and
sample rate. The waveform keeps its own column while the preview loads.
The teal waveform shows peak I/Q magnitude over time, scaled to each recording's own maximum. Long recordings use 72 short windows spread from start to finish, so very brief bursts between windows can be missed. The preview loads for visible rows only. Tapping it selects the recording just like tapping the filename. The [example](preview/recordings.png) uses three synthetic pulse trains.

## Adding a screen

1. Implement a `QWidget` in `src/ui/programs/` and list it in `src/ui/CMakeLists.txt`. Reuse panels and keep hardware operations outside widgets.
2. Add a glyph to `components/Artwork.*`. In `MainWindow::setupNavigation`, use `addProgram` for a launcher tile or `addScreen` for a page opened from `SettingsPage`. Use the returned `ProgramScreen *` for help or lifecycle handling.
3. Wire signals and any leave handlers in `MainWindow`. Check the launcher at both 480 × 800 and 320 × 480 if the grid gains another row.
4. Update `tests/UiTest.cpp` and run the [offscreen suite](../AGENTS.md). Check the launcher, long device labels, form widths, keypad, empty data, back navigation and stopped states. Verify touch and animation timing on the Pi when available.
