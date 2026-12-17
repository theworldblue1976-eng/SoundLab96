# Build and render
Requires CMake 3.16+, C++17 and Python 3.10+ (standard library). Windows: install MSVC Build Tools and CMake; commands from Developer PowerShell. No GitHub Actions required.
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
# Linux:
python Scripts/generate.py build/sl96-render
python Tests/design_test.py build/sl96-render
# Windows MSVC (multi-config):
python Scripts/generate.py build/Release/sl96-render.exe
python Tests/design_test.py build/Release/sl96-render.exe
```
To render an SMF, use `python Renderer/midi.py source.mid 48000 > events.txt` (in legacy Windows PowerShell use `Out-File -Encoding ascii` instead of `>` to avoid UTF-16), then `sl96-render 48000 Examples/demo-1/bank.txt events.txt mix.wav stems-`. Channels 1–8 correspond to zero-based 0–7 in the event file. File with no tempo defaults to 120 BPM. Use the same MIDI and substitute another bank to compare timbres. Sample peak and RMS reported, not true peak or LUFS. WAV PCM16, 3-second tail; source render gain .5, MP3 preview gain +5 dB. Original MIDI fixtures have eight bars and 146 BPM; not complete songs. Private integration fixture is not included in public GitHub; its file hash was checked against source. 

Bank rows: wave, unison, filter mode, detune cents, sub mix, cutoff Hz, resonance, drive, attack s, decay s, sustain, release s, env octaves, width, gain, pulse width, mono, glide s. Modes 0 LP12,1 BP,2 HP,3 cascaded LP24; waves 0 saw,1 pulse,2 sine,3 triangle. Optional `drums` line uses channel 8 for synthetic kit; optional `fx` line eight chorus/delay pairs. The delay is fixed time, not tempo synced. Drum snare currently shares clap algorithm. The renderer does not provide complete GM/program changes or CC64, SMPTE or arbitrary track-to-channel remapping.

Preset generator: `Presets/design.py` provides functions `generate`, `variant`, `sound_match`; no GUI. It measures candidate RMS, peak, DC and spectral proxy, rejects exact duplicate audio hashes. Does not perform perceptual deduplication or contextual spectral masking optimization. Lock checks are limited to defined parameter groups. No VST3 yet. Core test covers deterministic output, note release, voice limit, mono note fallback; no realtime stress guarantees. Aliasing test uses FFT harmonic bins in the coherent saw oscillator at 48 kHz. Benchmarks are local offline measurements.
