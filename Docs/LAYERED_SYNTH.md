# Integrated pitched sample layers
The sampler is a source inside the existing Part/Voice DSP signal path, not a second instrument. Two optional PCM layers per note are mixed with the oscillator/sub signal before the existing drive, resonant filters and amplitude envelope. The existing per-part FX in the offline renderer process the result. Synth gain defaults to 1; each layer is optional. The exact upstream SampleVoice.h is reused without altering its API. Pitch follows shared voice frequency, transpose, legato glide and bend; velocity selects layer ranges at initial note-on and scales the shared envelope. Legato retains the original note-on sample selection and playback position. Layer gain, tuning cents and pan are independent. Sample-only mode is synthGain=0. Inactive/missing layers remain silent. Assets must remain immutable and alive; bind only with no active voices; no file IO or allocation during note/render in this path.
 
## Renderer bank extension
Keep existing eight preset lines. Append optional records (1-based part/slot, MIDI root, key range, velocity range, gain, cents, pan, quoted PCM path resolved against working directory):
 
    synthgain 1 0.65
    layer 1 1 60 0 127 1 127 0.55 0 0 "local/texture.wav"
    layer 1 2 60 0 127 1 127 0.30 0 0 "local/attack.wav"
 
Synth-only old bank files still work. Sample-only use synthgain 1 0. Failed file load returns an error. Supports mono/stereo PCM16/24/32 through existing loader. No bank audio is committed.
 
## Validation and limitations
Local GCC 14.2 CMake Release: core, drumkit, drum_sample, layers 4/4 passed. Layers exercise 44.1/48/96 kHz, shared pitch/bend, release, velocity selection, mono legato and polyphony. Same 16-note 44.1 kHz fixture rendered in synth-only, sample-only and hybrid modes, all exit 0, no clipping. Peak 0.0800107/0.0481733/0.0698734 respectively; old vs new synth-only WAV byte-identical for this fixture. Samples were generated sine-based test signals, not production recordings. This does not prove improved perceptual quality or general realtime performance. No completed Akai emulation, loop engine, high-quality resampling, multisample keygroup switching beyond two slots, velocity crossfade, saved VST3 sample references/UI, or production preset bank yet. Plugin adapter still lacks layer controls and JUCE validation. DrumKit remains separate and tested; old renderer drum path is unchanged. Existing sample reader linear interpolation is provisional. No user audio or private manifests in Git.
