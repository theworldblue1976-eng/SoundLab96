# Trance Factory Hybrid 100
This revision adds named local sample layer profiles to the 100-preset factory catalog. Use `--bundle` with a local directory containing `Bank/sample_bank.json`, `approvals.json` and `hybrid100.json`. The profile maps a preset ID to the same explicit config object accepted by `--config`; string preset selections (including defaults) resolve through the profile, while explicit config objects override it. The bank loader checks the manifest schema, allowed candidate roles, SHA256, path containment, approval and root note. User supplied audio is not vendored in the public repository. No sample auto-loading without a supplied profile/approval manifest.
 
Validation on owner-supplied local bank: 310/310 WAV hashes matched, 100/100 isolated patch renders at 44.1 kHz returned success, zero clipping, missing drum samples or dropped drum triggers. 88 hybrid patch candidates and 12 synth-only percussion patches; 59 unique sample candidates selected by role and numeric screening; one optional tonal loop. Eight-channel test MIDI rendered successfully with 8 aligned stems. Tests are numerical, not a human listening evaluation. Mix-derived fragments may have bleed; no exact patch recovery or hardware emulation claim. Current implementation is offline, JUCE UI and VST host validation pending.
 
Build and render:
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
python Renderer/render_midi.py --binary build/sl96-render --midi song.mid --out song.wav --stems stem- --bundle /path/to/private/factory
```
Use build/Release/sl96-render.exe on Windows if applicable. MIDI channels 1 through 7 correspond to bass, chords, lead, arpeggio, pad, acid and details; channel 8 or GM channel 10 drums. `--channel-map` uses zero-based channels. Config and sample files are read off the audio thread. No IPC changes.
