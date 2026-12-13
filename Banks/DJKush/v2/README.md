# DJ Kush bank v2 — agent handoff

The owner explicitly requests this bank for SoundLab96 development. The manifest in this directory has 310 actual candidates and SHA-256 checksums. **WAV payload is not yet in GitHub**; do not assume files exist until uploaded. Archive: DJ_Kush_Lab96_Banco_Privado_Ampliado.zip, SHA-256 73393575fdab712a5a1d806f3349e33cc178d7e35111dd3f936236c770c83d8a.

Expected paths are relative to this directory (Samples/Drums, Samples/Instruments, Samples/FX, as enumerated by sample_bank.json). 152 drums, 73 tonal, 85 FX/context. Exclude source ID 9 (bootleg). Source mixes and full research archive must not be copied wholesale. Public repo; owner's publication request is not a blanket license for third-party reuse.

Agent tasks:
1. Validate WAV SHA-256 and format against manifest; reject missing/changed payload.
2. Audition each candidate; check bleed, clipping, pitch confidence, noise and transients. Keep auto_load false until approved.
3. Build percussion one-shots, pitch-aware sample voices, envelope/filter presets and original synthesized approximations based on measured characteristics. Treat context fills as reference loops, not isolated instrument patches.
4. Save curated bank metadata and tests; preserve original provenance. Do not claim source separation or exact preset recovery.

Use the existing PCM reader and Voice implementation in Core/SampleVoice.h. Keep file I/O off the audio thread. No automatic VST integration is claimed.

## Publication package
Use the prepared minimal archive `SoundLab96_DJKush_Bank_v2.zip` (72,861,443 bytes, SHA-256 `0c4aa2d2fed6efaee8f7593b7c757c91be9c80253d1492b4b6b2048974152dca`). It contains only 310 WAVs, manifest and README, not the original mixes or full research corpus. Publish as a release asset with tag `dj-kush-bank-v2`; extract to a local bank directory and resolve paths relative to its manifest. Verify the archive and each WAV before use. The release asset is **pending upload**, not currently available from GitHub.
