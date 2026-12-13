# Local sample import core

`loadPCM(path, rootNote)` supports mono/stereo 16/24/32-bit PCM WAV. Load off the audio thread, retain immutable Sample objects for the lifetime of voices, and call Voice::render per frame. A one-shot mode is available for percussion. This is a standalone sampler foundation, not a finished VST3 or synthesizer patch recovery. Sample bank manifest v1 supplies local file, role, source hash, estimated root, envelope and spectral measurements; require explicit audition before loading. No private source audio or metadata is committed to this public repository.

Test: `g++ -std=c++17 -O2 -Wall -Wextra -Werror Tests/SampleVoiceTest.cpp -o sample-test` then `./sample-test /path/to/44100Hz.wav`. The exact core passed playback tests on 142 locally supplied PCM24 WAVs. Native host, polyphonic allocator and UI remain pending.

Batch test: pass multiple local WAV paths to the test executable. The same loader and voice passed 310 PCM24 WAVs from a private audition bank. This verifies decoding and playback, not source isolation or suitability as instrument presets. No bank audio or source metadata is distributed here.
