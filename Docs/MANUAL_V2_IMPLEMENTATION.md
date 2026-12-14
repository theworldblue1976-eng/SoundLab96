# V2 implementation and reproducibility

This increment is original synthesis informed by the private V2 design reference. See the 138-row audit; mapping means approximate functionality, not replication. The 49 percussion references do not require 49 engines. No manual or private audio is distributed here.

## Design
- Drum calibration modes: swept sine kick with independent filtered click; six bandlimited pulse/filtered-noise metal voice; inharmonic PM bell; body + wire/noise snare; separated clap bursts and tail. Explicit amplitude T60, pitch tau, integrated phase, attack, auxiliary T60, ratio/index, filter and choke parameters. T60 amplitude endpoint = 0.001; no equivalence claim to an ADSR knob or room RT60. Filters and CleanDrive are approximate, not hardware models. CleanDrive nominal delay four samples. The calibration path is opt-in and mutually exclusive with legacy character or sample mixing.
- Ten ENC96 additions: K01–04, D01–04, D07 and P03. Four further V2 candidates: D-45, MK-01, MK-02 and BP-01. The FM donk is separate from the original sample-based DONK. No new default changes. All candidates pending listening.
- Nine kits in Presets/V2/kits.json: explicit mappings, no forced rhythmic changes, missing voices documented. Incomplete profiles omit one requested voice (rumble, zap, laser or scrape); unspecified pads retain the ordinary legacy defaults. Direct drums map overrides kit map. Use the wrapper's --list-v2-kits option. No automatic sample selection.
- Sample transform: original PCM WAV input and SHA-256, explicitly asserted license and permitted destinations, exact slice start/end/onset, rational Re-Pitch, effective MIDI root and cents, fractional onset offset retained, optional bounded pre-onset/end fades, PCM24 output and sidecar hash. Not legal verification, time stretch, automatic transient separation, or automatic approval. No double groove application. Use only assets authorized for the exact destination.

## Reproduction
With Python 3, NumPy/SciPy and a C++17 compiler (local testing used g++ -O3 -DNDEBUG):

```sh
cmake -S . -B build
cmake --build build --target sl96-render sl96-v2-drum-test sl96-v2-phase-test
python Tests/v2_make_banks.py /tmp/sl96v2
mkdir -p /tmp/sl96v2/probes
build/sl96-v2-drum-test /tmp/sl96v2/calibrated.tsv /tmp/sl96v2/probes > /tmp/sl96v2/component.csv
build/sl96-v2-phase-test /tmp/sl96v2/calibrated.tsv /tmp/sl96v2/bass.tsv > /tmp/sl96v2/phase.csv
python Tests/v2_rate_diagnostic.py /tmp/sl96v2/probes /tmp/sl96v2/rates.csv
python Tests/run_v2_audition.py build/sl96-render /tmp/sl96v2/audition
python Tests/run_v2_kits.py build/sl96-render /tmp/sl96v2/kits
python -m unittest discover -s Tests -p test_sample_transform_v2.py
```
For regression pass --baseline PATH --private-bundle PATH to run_v2_audition.py with the original baseline executable and authorized combined sample bank. Do not publish the bank. Full local CMake/CTest and host test were not run in this increment; standalone targets and the complete renderer were compiled directly. Timings depend on machine and concurrent jobs.

## Measured scope
90 component cases: three rates, three velocities, T60 mathematical endpoint, phase integral error below 0.0001 cycle, 6 ms choke, zero observed ordinary new allocations in the instrumented path. 56 isolated offline cases and 14 synthetic reference A/B pairs, 9 kits, 2 contexts at 146 and 160 BPM with 8 active stems and supported CC events, 16 selected byte-identical old-render regressions. All new renders non-clipping; isolated mono RMS ratio 0.9796–1. Peak estimates are 4x interpolation, not certified true peak; A/B uses peak matching rather than loudness equivalence. 288 phase comparisons show both positive and negative correlations; no universal phase setting. 18 noise-free high-rate probes: worst energy above target Nyquist -102.79 dB, worst aligned cross-rate residual -21.57 dB; residual includes filtering/discretization, not pure aliasing. Not full nonlinear/PWM/FX certification. Seven sample-transform tests with original synthetic test data; no new external assets. See CSV metrics and hash manifest.

Remaining ENC96: ENC96-B02, ENC96-B09, ENC96-L13, ENC96-P05, ENC96-D05, ENC96-D06, ENC96-F01, ENC96-F02, ENC96-F04, ENC96-F05, ENC96-F06, ENC96-F07. Priority: return-only rumble with detector/phase, granular and authorized asset path, further modulation/multitap/transition, remaining drum models and sampler. Additional V2 approximate mappings need exact independent validation; asset and DSP gaps remain explicit. Native host automation/recall, VST3 in Ableton, complete CTest, subjective listening and owner approval remain gates. No supervisor pin update.
