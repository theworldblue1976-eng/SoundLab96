# Sound references — preliminary evidence and design mapping
This is a research triage, not a component-level reverse engineering. No proprietary assets are used. Verified features refer to published manufacturer material; mappings are our own approximations. Exact phase laws, drift, circuit topology, gain staging, distortion, artist usage and measured spectra remain open unless separately supported.

| Instrument | Evidence / design direction |
|---|---|
| SH-101 | Roland describes mixed pulse/saw/sub/noise; analog mono rolling bass; phase and drift not established. |
| TB-303 | Roland describes accent, slide, resonance and an 18 dB ladder response; current implementation only SVF cascade with velocity and overlapping notes; dedicated circuit model needed. |
| Juno-106 | Roland specifications: DCO, PWM, chorus; warm poly and strings, original stereo modulated delay rather than circuit match. |
| Jupiter-8 | Classic polysynth; use warm multi-oscillator design direction, verify original manual before assigning exact topology. |
| Alpha Juno 1/2 | Rave candidate uses detuned pulse, not a faithful Hoover; verify PWM and envelope behavior. |
| Minimoog Model D | Ladder design reference; no ladder implementation yet. |
| Prophet-5 | Sequential confirms dual multi-wave analog oscillators, resonant lowpass and per-voice envelopes; vintage variation is a direction. |
| MS-20 | Korg confirms resonant HP/LP, ring mod and dual VCO in its model; current filters separate modes, not a circuit replica. |
| JP-8000 | Roland confirms seven detuned saws and documented trance relevance; classic unison 1/2/3/7, no measured detune curve. |
| JP-8080 | Related reference; verify separate manual and specific differences. |
| Access Virus A/B | OS4 manual describes suboscillator and filter split routing; dark VA direction, no circuit claim. |
| Nord Lead 1/2 | Nord Lead 2 product page confirms oscillator and PWM/FM modulation; current digital profile only subtractive. |
| Novation Supernova | Manufacturer history verifies family lineage; VA, voice/FX routing to research further. |
| Yamaha AN1x | Yamaha confirms 1997 VA lineage; expressive control direction. |
| Roland JD-800 | Roland documents 1991 digital waveform engine and resonant filters; future original additive/wavetable textures. |
| Roland JV-1080 | Roland PCM family; no PCM assets imported. |
| Korg M1 | PCM/workstation research lead; no sampled organs/pianos yet. |
| Korg Wavestation | Vector/wave sequencing research lead; not implemented. |
| Yamaha DX7 | Yamaha documents FM; future operators, no existing patches copied. |
| Yamaha TX81Z | Yamaha documents four-operator engine; future FM bass/donk experiments. |
| Korg Prophecy | Modeling reference; specific algorithms still to verify. |

## Sources inspected (manufacturer unless specified)
- https://support.roland.com/hc/en-us/articles/360040302291-JUPITER-X-When-I-select-JUNO-106-and-SH-101-turning-the-OSC-TYPE-knob-does-not-change-the-type-Why
- https://www.roland.com/global/support/owners_manuals/
- https://www.roland.com/uk/products/jp-8000/
- https://articles.roland.com/jupiter-king-of-the-polysynths/
- https://support.roland.com/hc/en-us/articles/201966419-JUNO-106-Technical-Specifications
- https://www.roland.com/global/products/tb-3/support/
- https://articles.roland.com/beyond-acid-pushing-the-tb-303-into-new-sonic-territory/
- https://sequential.com/2021/02/p-5-and-p-10-modules-ship/
- https://www.korg.com/us/products/software/kc_ms_20/
- https://stage.nordkeyboards.com/legacy-products/nord-lead-2/
- https://novationmusic.com/articles/thirty-years-of-novation-by-the-decade/
- https://usa.yamaha.com/musical-instruments/keyboards/explore/synth-50th/history/chapter002.html
- https://usa.yamaha.com/musical-instruments/keyboards/explore/synth-50th/history/chapter004.html
- https://articles.roland.com/roland-engineering-the-story-of-the-jd-800/
- https://www.roland.com/global/products/rc_jv-1080/
- https://support.korguser.net/hc/en-us/articles/115005875266-PDF-Manuals
- https://manualmachine.com/access/virusb/5410793-user-manual/ (manufacturer manual mirrored by third party)
- https://ieeexplore.ieee.org/abstract/document/4117934 (antialiasing literature)
- https://faustlibraries.grame.fr/libs/vaeffects/ (TPT bibliography; Zavalishin)
