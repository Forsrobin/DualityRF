# DualityRF — Threading Model

## Threads

| Thread              | Owner                | Work                                            | Lifetime |
|---------------------|----------------------|-------------------------------------------------|----------|
| Qt main (UI)        | QApplication         | widgets, painting, user input                   | app      |
| Discovery worker    | DeviceManager        | SoapySDR enumerate + open (can take seconds)    | per scan |
| RX worker           | CapturePipeline      | `IReceiver::read`, receiver corrections, file writing | per capture |
| Spectrum worker     | SpectrumProcessor    | window + FFT + averaging, emits dB rows         | per capture/playback view |
| TX worker (playback)| PlaybackPipeline     | file read → `ITransmitter::write` loop          | per playback |
| TX worker (waveform)| TransmitPipeline     | generator → `ITransmitter::write` loop          | per concurrent-TX stage |
| Offline worker | RecordingAnalyzer | Waveform previews, FFT cache, recording comparison and waterfall | single-thread Qt pool |

Discovery and stream workers use `std::jthread` and cooperative cancellation.
Pipeline objects and widgets live on the Qt main thread. Queued signals
deliver results to widgets there.

`RecordingAnalyzer` serializes comparisons and cache writes through a
`QThreadPool` limited to one worker. Jobs copy paths, metadata and the
file-backed cache descriptor. A request counter invalidates older comparisons
when a selection changes or Debug closes. A queued invocation checks the
counter again before delivery. A separate counter invalidates waveform previews
when the recording list is rebuilt or the user returns to the session list.
The destructor waits for outstanding work.

## Data paths and synchronization

The UI copies receiver settings into each capture or repeater plan before
starting the worker. The worker owns its `RxConditioner` and processes each
read once, before the stream splits. Starting a new run resets DC and I/Q
estimates, oscillator phase and filter history.

1. **RX to display** uses the single-producer, single-consumer ring in
   `core/RingBuffer.h`. The RX worker writes up to the available capacity
   and drops excess incoming display samples. The recording path is separate.
2. **RX to disk** runs on the RX worker through `IqFileWriter`. Monitor
   reported overflows when testing slow storage.
3. **Workers to UI** use value payloads such as `QVector<float>` and metadata
   structs. Only the GUI thread updates widgets.
4. **Stop** requests cooperative cancellation and joins the relevant worker.
   A pending device call or file finalization can extend the time to stop.

## Rules

- SoapySDR device handles are used by one worker at a time per direction
  (RX stream on the RX worker, TX stream on a TX worker). Tuning while a
  stream runs goes through the adapter, which serializes with a mutex.
- FFTW plan creation is not thread-safe → guarded by a global mutex in
  `FftEngine`; `fftwf_execute` on distinct plans is safe concurrently.
- Everything the UI reads is either a copy delivered by a signal or an
  immutable file on disk.
