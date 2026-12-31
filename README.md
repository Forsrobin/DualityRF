# DualityRF

A local desktop SDR laboratory built with Qt 6, C++20, SoapySDR and FFTW.
Record, visualize, analyze and replay IQ sample streams from any
SoapySDR-compatible device (RTL-SDR, HackRF, ADALM-PLUTO, LimeSDR, BladeRF,
…). Sessions and remote keys are stored locally for offline use.

![Boot animation, launcher and offline analysis](docs/preview/interface.png)

[Boot video](docs/preview/boot.mp4) · [Touchscreen programs](docs/UI.md) · [Remote](docs/UI.md#remote) · [V3 enclosure](cad/README.md) · [V2.2 archive](cad/legacy/README.md)

## Raspberry Pi 5 SD image

Open [GitHub Releases](https://github.com/Forsrobin/DualityRF/releases) and download
`dualityrf-<version>-pi5-arm64.img.xz` from the release assets. Select **Use custom**
in Raspberry Pi Imager and choose the compressed file.
**Flashing erases the card. Back up your sessions and remote keys first.**
New images default to **480 × 800 portrait** on a Waveshare 4.3″ DSI LCD
connected to CAM/DISP 0. See the [touchscreen previews](docs/UI.md) and
[display instructions](docs/PI_IMAGE.md#display-and-touch) for the 3.5″ SPI option.
Earlier releases may only support SPI.
The image includes drivers for the HackRF One and RTL-SDR Blog V3.

The [Release workflow](https://github.com/Forsrobin/DualityRF/actions/workflows/release.yml)
publishes each image and its SHA-256 checksum alongside the Linux packages.
To build locally, run `./scripts/build-pi-image.sh` with Docker.
Local filenames include the app version and UTC build time.
On Linux, run `./scripts/flash_sd.py` and use the arrow keys to select the
SD card and a build from `dist/pi/` or `dist/`, newest first. The flasher decompresses
the image automatically and verifies the written card.
See the [image guide](docs/PI_IMAGE.md) for requirements, checksums, first boot and touch calibration.

## Features

- Runtime discovery of SoapySDR hardware, classified as receive-capable,
  transmit-capable or full duplex — no vendor-specific logic outside the
  adapter layer.
- [Receiver corrections](docs/UI.md#receiver-corrections) in **Devices**.
  Automatic DC removal defaults on. Enable I/Q balance for mirror images
  or offset tuning to protect a wanted signal at the centre.
- Recording stages with configurable frequency, sample rate, bandwidth,
  gains and trigger mode; monitor mode for tuning before committing a
  recording, which then runs until stopped. Auto-capture carves each in-band
  transmission into its own trimmed file.
- [Remote](docs/UI.md#remote) gives you eight named keys for your own fixed-code
  devices. Auto-capture a signal into an empty key and tap it to send once.
  Keys survive restarts and are stored separately from sessions.
- Live FFT spectrum (zoom, pan, peak hold) and scrolling waterfall,
  processed off the UI thread.
- [Identifier](docs/UI.md#identifier) plots live FFT power around a circular
  dial, tracks the strongest peak and locks onto the centre of a burst.
  [Watch a simulated scan](docs/preview/identifier.mp4).
- Optional concurrent transmission during capture: white/Gaussian noise,
  CW, offset sine or a user-supplied IQ waveform.
- Structured sessions (`Sessions/Session_YYYY-MM-DD_HH-MM-SS/`) with
  `recording_NNN.iq` (cs16), `metadata.json`, `session.json` and an
  `fft.cache` of average spectra.
- Playback of any recording through a selected transmitter with frequency,
  gain, rate, repeat and speed controls.
- Standalone Jam program: a dedicated transmitter (preset frequencies,
  waveform type, TX gain) with an always-on affected-bandwidth overlay and
  simultaneous FFT + waterfall.
- Standalone Sentry program: a reactive (triggered) jammer that watches the
  receiver for a transmission in a chosen window and, the instant the in-band
  peak crosses a threshold, fires a timed jamming burst on the transmitter,
  then holds off for a cooldown before re-arming — the classic RX → decision →
  TX loop, with detection paused during each burst so it never re-triggers on
  its own signal.
- Standalone Repeater program: an in-memory store-and-forward relay. It listens
  on a channel, buffers the received IQ of each detected burst (power detector with
  hang time), band-limits it to a configurable capture range, then retransmits
  it once — optionally shifted by a carrier offset — so a weak signal is picked
  up and rebroadcast to reach further. Detected signals (within the capture
  range) are marked with a peak line and a toast. The receiver keeps running
  during the retransmit, so the FFT/waterfall show the replayed signal live —
  which needs a full-duplex device or a separate receiver and transmitter.
- Debug program: A/B comparison of recordings with overlaid FFTs, offline
  waterfall, side-by-side metadata, occupied bandwidth (99 %), mean/peak
  power and peak offset measurements.
- Fixed portrait touchscreen interface at 480 × 800 (DSI) or 320 × 480 (SPI).
  The animated boot and 12-key launcher use a weathered radio-tower skyline,
  purple controls, teal receiver indicators and coral transmit warnings.
  Fonts and artwork are available offline.

## Desktop development

### Prerequisites

You need a C++20 compiler (GCC 12+/Clang 15+), CMake ≥ 3.21, Ninja and the
following libraries:

| Dependency | Purpose |
|---|---|
| **Qt 6** (Widgets) | user interface |
| **SoapySDR** | vendor-neutral SDR hardware access |
| **FFTW3** (single precision) | FFT engine for spectrum/waterfall |
| **SoapyHackRF** | SoapySDR driver module for HackRF |
| **SoapyRTLSDR** | SoapySDR driver module for RTL-SDR |

SoapySDR alone only provides the API — you also need the driver module for
each device family you want to use. HackRF and RTL-SDR are the tested
targets; any other SoapySDR module (PlutoSDR, LimeSDR, BladeRF, …) should
work the same way.

#### Arch Linux

```sh
sudo pacman -S --needed base-devel cmake ninja qt6-base fftw soapysdr \
    soapyhackrf soapyrtlsdr
```

#### Debian / Ubuntu

```sh
sudo apt install build-essential cmake ninja-build qt6-base-dev \
    libfftw3-dev libsoapysdr-dev soapysdr-tools \
    soapysdr-module-hackrf soapysdr-module-rtlsdr
```

### Verify your hardware

Before building, check that SoapySDR sees your devices:

```sh
SoapySDRUtil --find
```

Each connected device should show up with its driver (`driver=hackrf`,
`driver=rtlsdr`, …). If a device is missing, its SoapySDR module is not
installed or udev denies access — on most distributions adding yourself to
the `plugdev`/`dialout` group or installing the `hackrf`/`rtl-sdr` udev
rules fixes the latter.

### Build

The project uses CMake presets (Ninja generator):

```sh
git clone https://github.com/Forsrobin/DualityRF.git
cd DualityRF
cmake --preset release
cmake --build --preset release
```

Use the `debug` preset for development builds (symbols, no optimization):

```sh
cmake --preset debug
cmake --build --preset debug
```

### Run

```sh
./build/release/src/duality_rf
```

For a Pi already configured in portrait, run
`./build/release/src/duality_rf --kiosk` for fullscreen. On Linux, sessions
default to `~/.local/share/duality-rf/Sessions/` under the XDG data directory.

### Offscreen checks

The optional regression suite uses Qt Test, temporary settings and sample data.
It exercises navigation, storage and offline analysis without opening a radio.

```sh
cmake --preset debug -DBUILD_TESTING=ON
cmake --build --preset debug
ctest --test-dir build/debug --output-on-failure
```

## Enclosure

The [V3 build guide](cad/README.md) covers the Waveshare 4.3″ DSI touchscreen.
Inspect the [layers](cad/Views/Guide.jpg), open the [offline 3D viewer](cad/Viewer.html)
locally or print the [full-size fit template](cad/Fit-check.pdf). V3 reuses the
HackRF base and optional battery cradle. The new parts are the
[black Pi deck](cad/B_DSI_deck.3mf) and [purple display guard](cad/F_DSI_guard.3mf).
The design still needs a physical fit test. See the [DSI setup guide](docs/PI_IMAGE.md#display-and-touch) for the ribbon connection and touch orientation.

For the **3.5″ SPI HAT**, select the SPI profile. The [V2.2 build guide](cad/legacy/README.md)
and [offline viewer](cad/legacy/Viewer.html) are in `cad/legacy/`. The guide covers
[display fit](cad/legacy/README.md#display-fit), [antenna layout](cad/legacy/Views/Layout.png),
[stylus grip](cad/legacy/README.md#two-mark-spring) and
[microSD access and receiver clips](cad/legacy/README.md#compute-deck-access-and-retention).
Check the [fit gauge](cad/legacy/STL/00_Fit_gauge.stl) and
[RTL-SDR holder sample](cad/legacy/STL/10_V3_clip_test.stl) before printing V2.2.

## Contributing

Bug reports, hardware compatibility notes, features and documentation are
all welcome:

- Open bugs and feature requests on the
  [issue tracker](https://github.com/Forsrobin/DualityRF/issues).
- To contribute code, fork the repository, create a feature branch and open
  a pull request. Please keep changes buildable with the `release` preset.
- Commit messages must follow [Conventional Commits](docs/RELEASE.md#conventional-commits)
  (`feat` / `fix` / `chore`, with `!` for breaking changes). Run `npm install`
  once to enable the local commit-message hook.
- The design documents in [docs/](docs/) are the best starting point for
  understanding the codebase.

## Documentation

See the [project map](AGENTS.md) for a quick start and [docs/](docs/) for design details.

[architecture](docs/ARCHITECTURE.md) · [threading](docs/THREADING.md) ·
[storage format](docs/STORAGE.md) · [UI design](docs/UI.md) ·
[implementation plan](docs/IMPLEMENTATION_PLAN.md) ·
[release & versioning](docs/RELEASE.md).

## Layout

```
src/core      shared types, SPSC ring buffer (header-only)
src/sdr       ISDRDevice/IReceiver/ITransmitter, DeviceManager, SoapySDR adapter
src/dsp       FFT engine, windows, spectrum processing, waveform generators
src/storage   sessions, IQ file I/O (cs16/cf32 + .C16 import), fft cache
src/pipeline  capture, playback, transmission, repeater and offline analysis
src/ui        Qt Widgets front end
tests/        Qt Test regression suite
image/        Pi 5 image configuration, boot files, services and verification
cad/          V3 FreeCAD assemblies, viewer and print files
cad/legacy/   V2.2 enclosure, shared parts and CAD helpers
```
