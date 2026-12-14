# Offline kick/rumble integration diagnostic v1

Status: component and synthetic bridge tests pass; real three-engine integration BLOCKED. This is a proposed SoundLab interface, not a negotiated cross-repository contract. RhythmLab96 was not visible in the authorized repository list; direct repository lookup returned 404. The historical TranceGen96 RhythmLab research branch is not a kick-stem renderer.

## Inputs
Provide aligned isolated kick PCM WAV from RhythmLab96 and bass PCM WAV rendered by SoundLab96 from actual TranceGen96 events. Same sample rate, frame count and sample-zero origin. Preserve source levels and phase; include sufficient dry tail. Do not feed the whole drum bus. A manifest records schema sl96.rumble-stems.v1, mode declared-real (fixture for synthetic tests), arrangementSha256, originFrame=0, sampleRate, frames, bassRegions (ordered, non-overlapping startFrame/endFrame and midiNote, at least four distinct notes). Each kick/bass object contains role, engine (RhythmLab96/TranceGen96 respectively), commit (40 hex), path relative to manifest, sha256, arrangementSha256, originFrame. Bass also contains soundCommit (renderer revision). Hash the actual common arrangement. Metadata is declared, not independently authenticated by this diagnostic; verify the arrangement, native binary and source render logs before promotion.

## Run
Build the standalone target, no JUCE:
```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -I DSP Renderer/rumble_stem.cpp -o rumble_stem
python Tests/test_rumble_stems.py ./rumble_stem -v
python Renderer/rumble_stems.py manifest.json ./rumble_stem new_output_directory
```
Python requires NumPy, SciPy and Python 3.11+ for hashlib.file_digest. Output directory must not exist. Diagnostic writes internal float32 WAV files rumble/dry/mix and report.json. No normalization, limiter or resampling. Mono send is signed stereo mean, detector is max absolute stereo channel; rejects near-total mono cancellation. Appends four seconds of silence to both stems to process tails. Source files are unchanged. Report includes hashes and per-region signed correlation and RMS in 30–150 Hz (same causal diagnostic filter); correlation alone is not a phase/quality pass. Sample peak is not true peak. Report deliberately leaves integratedValidated=false.

## Acceptance still required
- Verify actual Rhythm kick source, Trance bass MIDI/events, matching arrangement and source/renderer revisions. Run representative musical sections with at least four actual bass notes and multiple bass articulations; confirm bass and kick alignment via event/latency records.
- Check low-end level and cancellation by note, dry/wet onset and tails, mono, true peak, detector response and gain/phase interaction in real mix. No automatic global phase flip or preset activation. Compare A/B at identical dry level and loudness-matched listening copies, delivered privately as MP3; do not publish audio or assets.
- Verify integration at 44.1/48/96 kHz, context and host as applicable. Current fixed DSP settings are diagnostic starting values, not a certified mix choice. Do not mark B02 as complete, advance the production pin or retire any presets from fixture evidence.
