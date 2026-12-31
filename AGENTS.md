# Working on DualityRF

DualityRF is an offline SDR console for a Raspberry Pi 5. The default Waveshare 4.3″ DSI panel runs at **480 × 800 portrait** on CAM/DISP 0. Keep Qt EGLFS rotation and the inverse libinput matrix paired in `image/files/dualityrf-kiosk`. The 3.5″ SPI HAT still runs at **320 × 480** with `rotate=180` and its calibrated matrix. The kiosk chooses the profile. Use `DUALITYRF_DISPLAY=spi` on desktop to preview SPI. Keep both windows fixed size and preserve `--kiosk`.

The boot fragment `image/layer/dualityrf.d/for/rpi-boot-firmware/config.txt.d/30-rpi-display` selects `image/files/dualityrf-dsi.txt` or `dualityrf-spi.txt`. Keep `image/verify.sh` in sync. The Waveshare LCD (B) V2 SPI profile uses `speed=16666667` to keep observed peaks outside the 433.800 MHz ±40 kHz capture window. Its tested fallback is `speed=12500000`. See [the comparison procedure](docs/PI_IMAGE.md#display-clock-and-interference-test).

## Build and verify

Use C++20, Qt 6 Widgets, SoapySDR, single-precision FFTW (`fftw3f`), CMake 3.21+ and Ninja. See [README.md](README.md) for packages. Run from the repository root.

```sh
cmake --preset debug -DBUILD_TESTING=ON
cmake --build --preset debug --parallel 4
ctest --test-dir build/debug --output-on-failure
cmake --preset release
cmake --build --preset release --parallel 4
```

- `tests/UiTest.cpp` uses Qt Test, temporary data and settings, offscreen Qt and `MainWindow(false)` to skip initial device discovery. CTest exercises DSI and SPI separately, including navigation, touch gestures, numeric entry, session lists and plots. Keep automated tests hardware-free. Exercise radio hardware only when explicitly requested.
- `./build/release/src/duality_rf` launches the application with device discovery. `--kiosk` requests fullscreen and always-on-top. `build.sh` is a separate local workflow using `build/src/duality_rf`. Check its options before using it on a configured Pi.
- CMake builds static libraries under `src/`. List new files in the module's `CMakeLists.txt` and packaged assets in `src/resources.qrc`. `src/core/Version.h.in` gets the project version from the top-level CMake file. Node tooling is for commit checks and release automation.
- Run `./scripts/build-pi-image.sh` to build an ARM64 image in `dist/pi/` with the CMake version and UTC completion time. Pushes to `main` run checks only. Release is manual from `main` and builds the commit selected at dispatch. The `pi-image` job in `.github/workflows/release.yml` runs in parallel with both Linux packages. Publishing requires all three builds and their checksums. Only the post-release version sync follows the latest `main`. See [the image guide](docs/PI_IMAGE.md) and [release guide](docs/RELEASE.md).
- The Linux card picker is `scripts/flash_sd.py`. Use `--list` or `--dry-run` for read-only checks. Run `python3 -B -m unittest discover -s tests -p 'test_*.py'` for simulated SD media, DSI rotation and SPI framebuffer selection.

## Where changes belong

| Task | Start here |
| --- | --- |
| Launch, page routing, signal wiring | `src/main.cpp`, `src/ui/MainWindow.cpp` (`setupNavigation`, `wireCapture`, `wireSessions`, `wireRemote`, `wireStandalonePrograms`) |
| Boot, launcher, navigation bar | `src/ui/SplashPage.cpp`, `HomePage.cpp`, `SettingsPage.cpp`, `ProgramScreen.cpp`, `components/Artwork.cpp` |
| Pi 5 SD image and startup | `image/Dockerfile`, `image/config/pi5.yaml`, `image/layer/`, `image/install.sh` and `image/files/`. Keep the boot fragments under `dualityrf.d` tracked. Update `image/verify.sh` with changes to the disk layout. |
| Morse | `src/ui/programs/BeaconProgram.cpp` and the Beacon handlers in `MainWindow.cpp` |
| Colors, typography, transitions, touch controls | `src/ui/Theme.*`, `components/Motion.*`, `TouchDialogs`, `DeviceBadge`, `HazardButton`, `NumpadOverlay`, `ToastManager` |
| Screens and forms | `src/ui/programs/` composes `src/ui/panels/`. Reuse `ProgramLayout`, `SessionList`, `VizPanel` and `ICaptureControls`. |
| Plots and analysis | `src/ui/widgets/`, `src/dsp/`, `src/pipeline/RecordingAnalyzer.*` for offline FFT, waveform previews and cache work |
| FOB screen | `FobProgram` owns Live, Tuning, TX and Sessions. `CapturePanel` holds the settings. Keep Stop outside the scrolling pages and the TX lock tied to device selection. `widgets/ReceiveDisplay` draws passive RX activity and saved-file feedback. `components/TransmissionNotice` shows the read-only replay setting and warning. Test with `UiTest::fobReceive` on both profiles. |
| FOB and Capture auto-save | `MainWindow::driveAutoCapture`, `AutoCaptureTrigger`, `CapturePipeline`, `BandTrimmer::processStream` and `IqFileWriter`. Both panels default to 250 ms of quiet. Filter and stage during RX to keep closing time independent of burst length. See `tests/RxTest.cpp`. |
| Remote | `RemoteProgram`, `MainWindow::wireRemote`, `RemoteController` and `RemoteStore`. Learn one burst with `CaptureControlPanel::Purpose::Remote` and `AutoCaptureTrigger`. Play once via `PlaybackPipeline`. Preserve the old key on cancellation or failure. |
| Identifier | `MainWindow::onIdentifierSpectrum` forwards unaveraged FFT rows to `src/dsp/IdentifierScan.*` for burst tracking and lock. `IdentifierProgram` handles controls. `src/ui/widgets/IdentifierScope.*` draws the circular spectrum. Keep its adaptive noise floor and peak colours display-only. Test with synthetic rows in `RxTest` and `UiTest`. |
| Sessions | `SessionList` draws the shared time, date and count rows and formats the detail title. `src/ui/programs/SessionsProgram.cpp` uses `RecordingDelegate` for frequency, duration and inline waveform previews. Preserve the row height and waveform column while loading. |
| Devices and signal paths | `src/sdr/DeviceManager.*`, SoapySDR adapter, `src/pipeline/`, `src/core/RingBuffer.h` |
| Device selection | `DevicesProgram` handles discovery states with `ScanIndicator`. `DeviceSection` restores RX and TX names and optional serial numbers. Simulate `DeviceManager` signals as in `UiTest::deviceDiscovery` to exercise the UI without probing hardware. |
| Receive corrections | `DevicesProgram` saves inline DC, I/Q and offset tuning switches under `devices/`. Each receive worker runs `src/dsp/RxConditioner.*` before the spectrum, detection and recording paths. Keep hardware tuning separate from logical frequency and TX. Run `tests/RxTest.cpp` through CTest. |
| Recordings and persistence | `src/storage/SessionStore.*`, `Session.*`, `IqFileReader`, `IqFileWriter`, `FftCache` |
| V3 enclosure · 4.3″ DSI | [cad/README.md](cad/README.md) covers the default fit study. Use `cad/chassis.py` for the two upper prints, `cad/hardware.py` for vendor STEP references, `cad/checks.py` for fit and `cad/build.py` for exports. Regenerate into a fresh directory. |
| V2.2 enclosure · 3.5″ SPI and shared CAD | [cad/legacy/README.md](cad/legacy/README.md) covers the archived design. Keep the shared modules in `cad/legacy/`, including `frame.py` for prints, `models.py` for assemblies, `electronics.py` and `hackrf.py` for references, `viewer.py` and `render.py` for previews. |

## Implementation notes

- In `MainWindow::setupNavigation`, use `addProgram` for the nine launcher tiles and `addScreen` for Settings and its pages (Sessions, Debug, About). Use screen pointers for navigation. Devices and Sessions remember their caller. Keep the header and Settings footer fixed. Keep four rows of four tiles in the launcher viewport with equal horizontal and vertical gaps. The fifth row scrolls into view. Check `UiTest::navigation` and `launcherOverflow` on both displays when changing the grid.
- Keep widget work on the Qt main thread. `Motion::switchPage` changes the page immediately, then animates a cached frame. Keep stop-on-leave logic synchronous. Preserve hardware stop paths and the visible state of active controls.
- Use `Theme::accent` for purple highlights and keep teal RX and coral TX distinct. The `FILAMENT` mapping in `cad/legacy/models.py` sets the enclosure preview colors. The compute deck is black and the other printed parts are purple.
- Use `Theme::px` for controls and `Theme::artPx` for full-width boot artwork. DSI uses 13 px body text, a 46 px header and 38 px standard controls. `ProgramLayout::receiver` gives spare form height to the plot. Check that the full FOB and auto capture forms fit on DSI.
- Use `Theme` roles, bundled Noto fonts and `Art::Glyph` icons. Check long device names, forms at maximum width, keypad visibility, empty states and back navigation at native resolution. Avoid a second scroll area around a list with its own touch scrolling.
- Keep device access in the adapter and stream processing on workers. A single `RecordingAnalyzer` serializes offline comparisons and cache writes. Pass value snapshots to jobs, discard stale results and avoid retaining UI or session pointers in worker lambdas.
- On Linux sessions default to `$XDG_DATA_HOME/duality-rf/Sessions` or `~/.local/share/duality-rf/Sessions`. IQ is interleaved cs16 by default. Preserve existing files and metadata compatibility. `QSettings` keys use `devices/`, `capture/`, `captureProg/` and `remote/`. The eight remote keys live in `Remote/` alongside `Sessions/`. Generate temporary IQ data for tests.
- V2.2 uses the HackRF base for both Pocket and Stacked configurations. Keep the NOBIS cradle independently removable and the Geekworm board on the deck. Check the upright RTL-SDR Blog V3 bay against its 71 mm case and 92 mm overall length. Keep all reference hardware out of the printable STL and 3MF files.
- The V3 fit study reuses the V2.2 radio base, cradle, M3 × 40 screw seats and side springs. It centres the Pi, turns the Geekworm 180°, shifts the receiver 20 mm left and supports the 4.3″ panel on four outer bosses. Keep V3 exports directly under `cad/`. V3 uses the 480 × 800 DSI profile. Keep the 320 × 480 SPI profile available for V2.2.
- The printed test strip confirmed Ø4.6 mm corner bores for Bolatus M3 × 6 × 5 inserts. Use `cad/legacy/fasteners.py` for the shared dimensions. The HackRF and Pi board standoffs use separate plastic screw pilots.
- Keep the HackRF One r9 component side up, ANT toward the Pi USB end. The RTL-SDR Blog V3 USB stays up, with a compact SMA elbow exiting left. See `cad/legacy/layout.py` for connector and board coordinates. The r9 and r10 J4–J7 pitch is 67 × 112 mm. Preserve the printed base and cradle.
- V2.2 plate B uses 27.5 mm posts and a matching V3 cage, with 0.5 mm nominal receiver headroom. The 55.8 × 84.4 mm guard is in A and F. E spacers are for the older 28 mm deck only. The seated LCD height and lateral offset are fit estimates. Update `cad/legacy/layout.py`, run `frame.validate` through the generator and refresh the fit drawing if measured dimensions change.
- V2.2 plate B has a microSD window under the Pi and two flexing outer ribs on the V3 cage. Keep the card path clear with both boards installed. See `card_paths`, `check_rtl` and `rtl_gauge` in `cad/legacy/frame.py`. Use `rtl_leaf_profile`, `rtl_preload` and `rtl_end_gap` in `cad/legacy/layout.py` for adjustments. Regenerate test 10 from the relaxed deck. Populated views show the seated springs. Plate B, STL 02/09 and frame STEP files use relaxed springs.
- The Ø4.87 × 86.2 mm stylus has a 7.86 mm tall end. Physical testing selected **plate G, two-mark spring 08** with a 4.20 mm gap and 1.65 mm contact thickness. Use it in B, D and every assembly. Keep the 5.6 mm passage and 3 mm finger recess. Marks on rigid strip 05 only indicate bore size. Deck 02 and legacy 09 are identical. See `pen_grip` in `cad/legacy/layout.py` and `pen_holder`, `check_pen`, `pen_gauge`, `clip_gauge` in `cad/legacy/frame.py`. Regenerate B, D and G together.

Keep this map current when a build command, module, workflow or display constraint changes. See [UI](docs/UI.md), [architecture](docs/ARCHITECTURE.md), [threading](docs/THREADING.md) and [storage](docs/STORAGE.md) for details.
