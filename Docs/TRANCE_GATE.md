# Trance Gate — SoundLab96 v0.6.0
Original per-part rhythmic VCA insert. References: Image-Line PoiZone Trance Gate
https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/plugins/Poizone_TranceGate.htm
reFX Nexus https://refx.com/nexus/manual/
Kilohearts https://kilohearts.com/products/trance_gate
Xfer LFOTool https://xferrecords.com/products/lfo-tool/
Miller Puckette, smoothed amplitude control https://msp.ucsd.edu/~msp/techniques/v0.11/book-html/node21.html
These references establish tempo-synced rhythmic amplitude modulation and smoothing; all patterns and DSP here are original proposals. Not noise gating, arpeggiation, or copied preset banks.

## DSP
Quarter-note clock b[n+1]=b[n]+BPM[n]/(60 Fs). At straight step length q quarter notes,
i=floor(b/q) mod N. Swing uses a pair of duration 2q, with successive durations
q(1+s), q(1-s), preserving total time. Pattern levels digits 0..9 normalized by 9;
hold fraction h of each step is active, remainder closed. The right channel can
shift pattern indices by an integer number of steps. For step target p, smoothed gain
g[n]=g[n-1]+(p-g[n-1])*(1-exp(-1/(Fs*tau))); tau is attack or release in seconds,
chosen by direction. Effective output y=x*(1-D+D*g); D (depth) smooths at 15 ms.
No gain >1 from the gate; default exact bypass. Adjacent steps at the same value
with hold=1 are tied. Phase continues while bypassed; selection does not reset
song position. CC29 selects a stable index (0..47, higher clamps to 47) and restores
the selected pattern's default step, hold, swing, stereo offset; other settings
remain. CC28 depth (0 bypass). Proposed Lab96 mapping; not universal GM.
Patterns independent of 124 sound presets: 48 original, 8 classic, 8 syncopated,
8 pad/multilevel, 8 psy/triplet, 8 cuts/builds, 8 stereo. 12–32 steps in this bank.
Offline controls per role, config example:
```
{"gate":{"pad":{"pattern":"pad-soft","depth":0.8,"attack_ms":5,"release_ms":12,"post_fx":false}}}
```
Optional step_beats .0625–4, hold .05–1, swing 0–.45, attack_ms .5–200,
release_ms .5–500, stereo_steps 0..pattern length-1, post_fx bool. Default depth=0.
Use --list-gates for index/ID/defaults. Gate before modulation and spatial effects
(after EQ/tape) leaves downstream tails; post_fx after reverb/delay, before width,
also gates tails. No separate dry/wet stem export implied.
Host source exposes partN.gate.depth and partN.gate.pattern, uses host PPQ/BPM at
block start while playing, free-runs at last tempo otherwise. JUCE compilation,
host seek/loop/sample-accurate parameter automation and custom grid editor
unverified. Offline SMF tempo map supported. No note modification. Pattern editing
in GUI, arbitrary user patterns and MIDI note-retrigger mode are not implemented.
No extra latency from gate stage; existing tape alignment remains separate.

## Musical intent
Use optional short gestures at selected tension cuts, before drop, or later in a
loop to introduce variation without adding tracks. Pad may be gated or ungated
for whole sections; no automatic gate on bass/kick; caller honors protected roles.
Pre-FX vs post-FX is chosen per role. At a cut, leave a genuine rest in the
arrangement if needed; a running gate alone does not guarantee silence.
Coordinate with macro SPACE and PUNCH, do not enable all effects automatically.

## Validation
GCC 14.2 Release, CTest 10/10; all 48 gate patterns at 44.1/48/96 kHz finite and
bounded, varying gain, stereo channel separation, swing boundaries, phase continuity
under tempo change, exact bypass after neutral, invalid config and pre/post FX
difference. Hybrid 12-bar original chord-loop fixture, 146 -> 132 BPM, same notes
in A dry/B pre/C post. 1,032,931 frames each (44.1 kHz), 12 new CC events in B/C
(6 depth, 6 pattern), no unsupported controls, clips, missing samples or drum
voice drops. A exactly equals previous v0.5 renderer WAV. Seven unaffected stems
byte-identical A/B/C, pad differs, pre/post mixes differ. Listening previews all
apply same +10 dB (no normalization, no limiter), not a quality judgment.
No full Generate validation, no human audition; these are effect demos, not new
high-quality timbre presets. Preserve all prior banks and source audio privacy.
