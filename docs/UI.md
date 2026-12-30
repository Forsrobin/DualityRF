# DualityRF on the Pi touchscreen

![Startup, home and a comparison using the sample recording](preview/interface.png)

[Watch the boot sequence](preview/boot.mp4) or [view all 12 program screens](preview/programs.png). These captures use the native 320 × 480 layout and bundled fonts. The comparison uses the same sample recording in both slots.

## Display and navigation

The 3.5-inch 480 × 320 HAT runs in portrait. `Theme::kDisplayWidth` and `Theme::kDisplayHeight` fix the Qt window at **320 × 480**. Apply rotation on the Pi as usual. `--kiosk` requests fullscreen and always-on-top. Display setup and autostart are independent of Qt animation.

`MainWindow` owns the root `QStackedWidget`. `SplashPage` reveals the radio tower, expanding waves, stencilled wordmark and progress segments over 1.9 seconds. This is a timed animation. Device discovery runs independently and can finish later. The splash is released after the switch to `HomePage`.

The launcher has two device selectors, a three-column grid of twelve program keys and a footer with local time, version and Exit. Each program sits inside a `ProgramScreen` with a 40 px header, back key, title, optional help and device selectors. The status bar appears on program pages. Opening DEVICES through a selector or SESSIONS through a session row preserves the calling page for Back.

| Screen | Main components |
| --- | --- |
| Devices | Shared RX and TX selection, rescan, receiver corrections, saved preferences |
| FOB, Capture, Looking | `ProgramLayout::receiver`, control tabs, `VizPanel`, FFT and waterfall. FOB and Capture share `SessionList`. |
| Sessions | `SessionList`, [recording waveform previews](preview/recordings.png), recording details and `PlaybackPanel` |
| Jam, Morse, Sentry, Repeater | `ProgramLayout::dualPlot`, scrollable controls and a visible action button above the plots |
| Identifier | Search and detection states with animated indicators |
| Debug | Asynchronous A/B measurements and spectra, offline waterfall for recording A |
| About | Application version and project information |

## Auto-capture timing

FOB and Capture in Auto mode share the same recorder. **Hang time** is the
quiet interval that ends a burst. Both panels default to 250 ms and remember
individual edits. Set a longer time if gaps within a transmission cause
multiple files. Each fresh in-band detection above the release threshold
restarts this interval. Measure save latency from the end of the signal.
The recorder filters and stages the file while the signal is present.

## Receiver corrections

Open **Devices → RX corrections** or tap an RX badge to get to Devices. Tap
**Save** and start a fresh receive run. The settings persist across restarts
and apply to all receivers. Stop and restart LOOKING after changing settings.

![Receiver controls with automatic DC removal enabled](preview/rx-corrections.png)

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

Use `Theme::setRole` for standard widgets and the same tokens in custom painters. Keep labels and state indicators legible independently of color. The keypad uses `DEL` and `OK` so it works without extra system symbol fonts.

## Touch and motion

- Form pages use `ProgramLayout::scroll` for vertical touch scrolling. Pass `wrapInScrollArea = false` for panels with a scrolling viewport of their own.
- `Motion::switchPage` grabs the outgoing frame and switches immediately. A 160 ms slide and fade covers the change, absorbing taps while the new page is obscured. Leave handlers run during the switch so stop actions never wait on animation.
- `NumpadOverlay` is shared by the window's numeric fields. It slides up from the bottom. Keep the active field visible and verify both acceptance and dismissal when changing layouts.
- `TouchDialogs` keeps file selection and deletion prompts 300 px wide. The IQ picker loads folders asynchronously. **All files** includes hidden folders such as `~/.local`. Deletion prompts default to Cancel.
- Keep idle work small. The launcher's clock stops offscreen. Draw static artwork once and animate only the changing parts. Avoid sleeps and nested event loops for transitions.

## Plots and responsiveness

`SpectrumWidget` takes the strongest bin in each horizontal pixel when compressing a trace. A separate frequency strip keeps labels clear of the waveform. `WaterfallWidget` uses the same peak-preserving reduction and a 256-entry color lookup table. A circular RGB32 image of at most 320 × 512 pixels uses 640 KiB per populated history. Painting the newest row at the top takes at most two image draws.

`RecordingAnalyzer` does file reads, averaging, cache work and offline waterfall generation on a worker. Changing selection or leaving Debug invalidates earlier comparison results. `SessionList` refreshes when visible so hidden copies skip redundant metadata reads.

Inside a session, the teal waveform shows peak I/Q magnitude over time, scaled to each recording's own maximum. Long recordings use 72 short windows spread from start to finish, so very brief bursts between windows can be missed. The preview loads for visible rows only. Tapping it selects the recording just like tapping the filename. The [example](preview/recordings.png) uses the bundled capture and a synthetic pulse train.

## Adding a screen

1. Implement a `QWidget` in `src/ui/programs/` and list it in `src/ui/CMakeLists.txt`. Reuse panels and keep hardware operations outside widgets.
2. Add a glyph to `components/Artwork.*` and register the program in `MainWindow::setupNavigation` through `addProgram`. Use the returned `ProgramScreen *` for help or lifecycle handling.
3. Wire signals and any leave handlers in `MainWindow`. Keep the launcher usable at 320 × 480 if the grid gains another row.
4. Update `tests/UiTest.cpp` and run the [offscreen suite](../AGENTS.md). Check the launcher, long device labels, form widths, keypad, empty data, back navigation and stopped states. Verify touch and animation timing on the Pi when available.
