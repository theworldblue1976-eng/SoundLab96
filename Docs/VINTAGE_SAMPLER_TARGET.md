# Vintage sampler design target — Sound Lab 96
Owner direction: base the sampler on widely used techno/trance hardware from the late 1990s. Primary reference: Akai S3000XL (documented in December 1995); Akai S1000/S1100 and S900/S950 secondary optional character references. No reliable genre-specific market-share ranking establishes a single most-used model. S3000XL is an engineering choice, not a proven market leader.

## Evidence
- Contemporary review: https://www.soundonsound.com/reviews/akai-s3000xl
- Manufacturer operator manual (mirror): https://www.manualzz.com/doc/1044514/akai-s3000xl-user-manual
- Dance production historical context: https://www.attackmagazine.com/features/long-read/nine-samplers-that-defined-dance-music/5/
- S-series history: https://reverb.com/uk/news/found-on-reverb-the-legacy-of-akai-s-series-samplers

## Target behavior
Original design inspired by the documented workflow: stereo 16-bit/44.1 kHz era playback character, programs, keygroups, up to four velocity zones with switching/crossfades, note ranges, root tuning, loop modes and release, resonant lowpass, envelopes, LFOs, modulation, legato/portamento, mute groups, pan and multitimbral routing. Verify exact hardware behavior before any fidelity claim. Do not copy firmware, factory samples, presets, or UI.

Retain modern transparent playback as default for high-quality assets; add optional Vintage 96 profile. Preserve original PCM, generate derived processing only when chosen. Model interpolation, quantization and reconstruction separately; do not assume crude bitcrushing or added saturation reproduces Akai hardware. S950-inspired 12-bit character is a separate optional profile, not the S3000XL signal path. Design controlled level-matched comparisons and measure aliasing, transient fidelity, pitch accuracy, DC, clipping, loop discontinuities, and output spectra across rates. Actual converter/interpolation measurements are not yet available.

## Integration
Build on existing Core/SampleVoice.h rather than a competing sampler. Keep audio-thread-safe fixed voice allocation and immutable asset lifetimes. Support one-shot drums and pitched multisamples, preserve hybrid drum kit adapter; coordinate any API changes with PR #3. Share sample bank metadata privately; no private samples or manifests in public Git. Prioritize keygroups, velocity layers, loops, quality resampling and modulation, followed by vintage coloration. The current linear-interpolation reader is a foundation, not a validated hardware emulation. This document is a design target only.
