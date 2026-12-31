# DualityRF — Architecture

DualityRF is a local desktop SDR laboratory application built with Qt 6, C++20,
SoapySDR and FFTW. It records, visualizes, analyzes and replays IQ sample
streams from any SoapySDR-compatible device. It never talks to the network;
all data lives in local session directories.

## Design principles

1. **Hardware independence.** The application core knows only the interfaces
   in `src/sdr/`. Vendor specifics live exclusively behind the SoapySDR
   adapter; new hardware arrives via new adapters, never via changes to the
   core.
2. **DSP is decoupled from UI.** Sample processing runs on worker threads and
   hands the UI finished, downsampled artifacts (spectrum rows in dB). The UI
   never touches raw sample streams.
3. **Modular static libraries.** Each layer is a CMake target with explicit,
   one-directional dependencies. Lower layers never include Qt Widgets.
4. **ARM portability.** CPU-based drawing works on the Pi. A circular
   QImage holds at most 480 × 512 pixels (320 × 512 on SPI) of waterfall history. Narrow
   peaks survive the reduction to display resolution.

## Module dependency diagram

```
                ┌─────────────────────────────┐
                │        duality_rf (app)     │
                │        src/main.cpp         │
                └──────────────┬──────────────┘
                               │
                ┌──────────────▼──────────────┐
                │          duality_ui         │   Qt Widgets
                │ launcher, programs, panels, │
                │        widgets, views       │
                └───┬──────────┬──────────┬───┘
                    │          │          │
        ┌───────────▼──┐  ┌────▼─────┐  ┌─▼──────────────┐
        │ duality_     │  │ duality_ │  │ duality_       │
        │ pipeline     │  │ storage  │  │ dsp            │
        │ Capture/     │  │ Sessions,│  │ FFT, windows,  │
        │ Playback/    │  │ IQ files,│  │ waveform gen,  │
        │ Transmit     │  │ metadata │  │ measurements   │
        └───┬──────┬───┘  └────┬─────┘  └─┬──────────────┘
            │      │           │          │
   ┌────────▼─┐  ┌─▼───────────▼──────────▼─┐
   │ duality_ │  │        duality_core      │   Qt Core only
   │ sdr      │  │ Types, RingBuffer, Log   │
   │ (Soapy)  │  └──────────────────────────┘
   └──────────┘
```

Allowed include directions (→ = "may depend on"):

```
ui → pipeline, storage, dsp, sdr, core
pipeline → sdr, dsp, storage, core
storage → core
dsp → core
sdr → core
core → (Qt6::Core, std only)
```

External dependencies per module:

| Module            | Qt6            | SoapySDR | FFTW3f |
|-------------------|----------------|----------|--------|
| duality_core      | Core           | –        | –      |
| duality_sdr       | Core           | yes      | –      |
| duality_dsp       | Core           | –        | yes    |
| duality_storage   | Core           | –        | –      |
| duality_pipeline  | Core           | (via sdr)| (via dsp) |
| duality_ui / app  | Core, Gui, Widgets | –    | –      |

## SDR abstraction design

```mermaid
classDiagram
    class DeviceInfo {
        +QString driver
        +QString label
        +QString serial
        +bool canReceive
        +bool canTransmit
        +bool fullDuplex
        +SoapyArgs args
    }

    class ISDRDevice {
        <<interface>>
        +info() DeviceInfo
        +receiver() IReceiver*
        +transmitter() ITransmitter*
        +sampleRateRange() Range
        +frequencyRange() Range
    }

    class IReceiver {
        <<interface>>
        +configure(StreamParams)
        +start()
        +read(span~complex~float~~) size_t
        +stop()
    }

    class ITransmitter {
        <<interface>>
        +configure(StreamParams)
        +start()
        +write(span~const complex~float~~) size_t
        +stop()
    }

    class DeviceManager {
        +rescan()  // async, emits devicesChanged
        +devices() vector~DeviceInfo~
        +open(DeviceInfo) shared_ptr~ISDRDevice~
    }

    class SoapyDevice {
        -SoapySDR::Device* dev
    }

    ISDRDevice <|.. SoapyDevice
    IReceiver  <|.. SoapyDevice
    ITransmitter <|.. SoapyDevice
    DeviceManager ..> SoapyDevice : creates
    DeviceManager ..> DeviceInfo
```

- **Classification** happens during `DeviceManager::rescan()` (on a worker
  thread; results arrive via `devicesChanged()`): a device with
  ≥1 RX channel is receive-capable, ≥1 TX channel transmit-capable, both →
  full duplex. No driver names are ever tested outside the adapter.
- `StreamParams` (core) carries frequency, sample rate, bandwidth and gain —
  the only configuration vocabulary the app uses.
- One `SoapyDevice` instance owns the `SoapySDR::Device` handle and exposes
  its RX side as `IReceiver` and TX side as `ITransmitter`; the pipelines
  only ever see the interface they need.

## DSP pipeline

```
IReceiver::read()                     UI thread
  (RX worker thread)                     ▲
      ▼  raw complex<float> chunks       │ queued Qt signals
 RxConditioner                           │
      ▼                                  │ (QVector<float> dB rows)
 SpscRingBuffer  ──────►  SpectrumProcessor (worker thread)
      │                     window (Hann) → FFT (FFTW) → |X|² → dB
      ▼                     → exponential averaging → fftshift
 IqFileWriter (when recording)
```

- Each receive worker takes a fresh `RxConditioner` and the saved controls at
  startup. It tracks DC with a 15 Hz single-pole estimator, optionally balances
  I/Q using centred covariance over 20 ms windows, then optionally mixes by
  ±1/16 of the sample rate. The hardware tunes above the requested frequency
  or below it near the upper limit. A 33-tap FIR attenuates wrapped spectrum at
  the edges. Allow approximately the central 62.5% of the span for flat response
  when using offset tuning. State is continuous across reads and segment boundaries.
- The ring buffer is a lock-free single-producer/single-consumer float-complex
  buffer; the RX thread never blocks on the DSP side (overruns drop display
  data, never recording data — the file write happens on the RX side path
  through a buffered writer).
- `SpectrumProcessor` produces `fftSize`-bin rows at a bounded rate
  (default ≤ 30 rows/s) so the UI cost is constant regardless of sample rate.

## Identifier

`MainWindow::onIdentifierSpectrum` feeds unaveraged `detectionRowReady` rows
into `IdentifierScan`. A trigger starts a per-bin maximum across above-threshold
frames. After 200 ms of quiet or 3 s from onset, `PeakDetector` groups the
envelope and reports the strongest group’s power-weighted centre. For N bins
the spacing is the sample rate divided by N. The detector axis spans the first
and last bin centres, with the last bin one spacing below the upper band edge.

`IdentifierScope` uses 240 peak-preserving angular buckets. Only the displayed
bars decay. A smoothed median of their maxima estimates the visible noise floor.
The dial expands small differences above that floor, holds the scale during
a burst and recomputes it for the locked envelope. Bars, peak marker and trigger
arc use the same mapping. The detector and linear meter keep the original dB
values. The static grid is cached, and the sweep timer stops on hide, standby
or completion of the lock animation.
The receiver remains open while locked so Reset can start a fresh measurement.

## Recording pipeline

```
CapturePipeline::start(receiver, StreamParams, Plan)
  RX thread loop:
      read chunk → RxConditioner ──► ring buffer (live spectrum)
                                 └─► optional trim → IqFileWriter (cs16)
  on manual stop (Plan.durationSec = 0 ⇒ run until stopped):
      writer.finalize() → RecordingMetadata → Session::addRecording()
      → average spectrum appended to fft.cache
```

A capture can run in *monitor* mode (no file) for tuning before committing a
recording stage. Recordings run until the user taps STOP — the UI no longer
exposes a duration (the `Plan.durationSec` field remains, defaulting to 0 =
until stop). Optional concurrent transmission runs an independent
`TransmitPipeline` (waveform generator → ITransmitter) on its own thread.

### Auto-capture & replay

`AutoCaptureTrigger` tracks each burst through `Listening → Recording →
Finalizing`. `MainWindow` drives it for Capture and FOB. `RemoteController`
uses a separate instance to learn one key at a time.

- `SpectrumProcessor` emits a pre-averaging `detectionRowReady` row; a
  `PeakDetector` presence test (with on/off hysteresis) decides when a signal
  starts and stops.
- `beginSegment()` seeds the recording with up to 100 ms of pre-roll.
  `BandTrimmer` applies the centred windowed-sinc filter in 4096-point
  overlap-save FFT blocks as samples arrive. The output retains the original
  sample rate and alignment. The RX worker stages cs16 chunks in a `QSaveFile`.
- `endSegment()` finishes the last block and removes the quiet tail beyond
  100 ms of post-roll. Segments under 150 ms are discarded. Successful
  commits publish the IQ file before `segmentFinished` reaches the UI.
  Capture and FOB append session metadata, queue offline analysis and re-arm.
- **Remote** saves the first successful segment with `RemoteStore` and stops
  receiving. It re-arms on a discarded short burst. Each operation has its own
  pipeline so late events from a cancelled capture cannot update a different
  key. Playback uses the stored frequency and rate, with repeat disabled.
- **Replay mode** chains this with playback: after two captured segments it
  drops the concurrent-TX noise, returns to a plain monitor, and replays the
  first captured signal through the transmitter.

## Playback pipeline

```
PlaybackPipeline::start(transmitter, file, PlaybackParams)
  TX thread loop:
      IqFileReader::read chunk → convert to cf32 → ITransmitter::write
      at EOF: repeat ? seek(0) : stop
```

Playback speed is realized by scaling the device output sample rate
(`rate × speed`) where the hardware supports it; the recording itself is
never resampled, preserving fidelity.

## Threading model

See [THREADING.md](THREADING.md).

## Storage format

See [STORAGE.md](STORAGE.md).

## UI

[UI.md](UI.md) covers the 480 × 800 and 320 × 480 layouts. `MainWindow` owns the device
manager, session store, pipelines and offline analyzer. Its
`setupNavigation` registers the launcher, splash, Settings and program screens
in a `QStackedWidget`. `addScreen` sets up the shared header and Back destination.
`addProgram` also adds a launcher tile. The footer opens `SettingsPage` for
Sessions, Debug and About. `wireCapture`, `wireSessions` and `wireStandalonePrograms`
connect the controls to application services. Screen pointers preserve
navigation and leave handlers when the launcher order changes.

| Under `src/ui/` | Responsibility |
| --- | --- |
| `Theme`, `SplashPage`, `HomePage`, `SettingsPage`, `ProgramScreen` | Theme, startup, launcher, Settings and shared header |
| `components/` | Artwork, motion, device selectors, keypad, notices and buttons |
| `widgets/` | Live and offline spectrum and waterfall rendering |
| `panels/` | Shared program layouts, capture and playback forms, session list and visualization tabs |
| `programs/` | Screen composition, view state and user actions |

`Motion::switchPage` keeps leave handlers synchronous and animates a
snapshot of the outgoing page. `DebugProgram` sends recording selections
to `pipeline/RecordingAnalyzer`. The analyzer queues offline work and
returns only the latest comparison to the UI.

## CMake structure

```
CMakeLists.txt              project, C++20, find_package(Qt6/SoapySDR/FFTW)
src/CMakeLists.txt          adds module subdirectories + app target
src/core/CMakeLists.txt     duality_core     (INTERFACE — header only)
src/sdr/CMakeLists.txt      duality_sdr      (STATIC)
src/dsp/CMakeLists.txt      duality_dsp      (STATIC)
src/storage/CMakeLists.txt  duality_storage  (STATIC)
src/pipeline/CMakeLists.txt duality_pipeline (STATIC)
src/ui/CMakeLists.txt       duality_ui       (STATIC, grouped by components/widgets/panels/programs)
tests/UiTest.cpp            duality_tests    (optional Qt Test target with BUILD_TESTING=ON)
```

Each target uses `target_link_libraries` with visibility keywords and
`target_include_directories(<t> PUBLIC src/)` so includes are written as
`#include "sdr/IReceiver.h"` — the include path encodes the module (UI
includes carry the subfolder, e.g. `#include "ui/panels/CapturePanel.h"`).
`duality_core` also configures `Version.h.in` → `Version.h` from the CMake
project version, the single source of truth for the app version.
`CMakePresets.json` keeps the existing `debug`/`release` Ninja presets.
