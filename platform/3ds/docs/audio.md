# Persona Q audio reconstruction (USA)

## Pass 2: native retail DSP component and BGM_001

The current build supersedes the CSND playback adapter described below. It uses `dsp::DSP` and extracts the original 49,800-byte DSP1 component from the original decompressed USA ExeFS code at file offset `0x48C214`, with the reference executable and component SHA-256 verified at build time. The component is included in the local CIA CPK and 3DSX `.assets`; no separate firmware file is needed. Component SHA-256: `944b40b54693f4b1d952be8487e9e91f667fc489f815790f3d3e89265fe089c4`.

### Original ARM evidence used

- `0x45FCBC`: open `dsp::DSP`. `0x45FEB4`: original component address `0x58C214`, size `0xC288`, program/data masks `0xFF`.
- `0x4668F0` region and `0x467224`: register pipe-2 IRQ, obtain semaphore, mask `0x2000`, write four-byte start command, set semaphore `0x4000`, receive variable count and halfword addresses, convert both banks, start frame counter at 4. The narrow C99 implementation follows this protocol and adds bounded waits/error checks instead of the retail infinite waits.
- `0x460174`, `0x4601F0`, `0x460228`, `0x460270`, `0x4602D8`, `0x46030C`, `0x460348`: respective IPC command headers `0x00070040`, `0x00170040`, `0x000D0082`, `0x001000C0`, `0x00160000`, `0x00150082`, `0x000C0040`. Pipe reads save and restore the TLS static-buffer descriptor at `+0x180`.
- `0x467224` establishes 24 source records, 192-byte configuration stride, 12-byte status stride. `0x4674D0` writes enable at `+0xA0` and dirty bit `0x10000`; `0x467524` writes sync count at `+0xA2` with dirty bit `0x10000000`; `0x467704` converts linear buffer addresses to physical, rotates address/count by 16 bits, writes the 20-byte queue slot and sets dirty bit `0x80000`. `PqDsp.c` implements the corresponding wire layout for one stereo PCM16 source; other fields cross-checked with the standard DSP ABI.

### Current scope and verification

One interleaved stereo BGM voice, original sample rate 32,728 Hz, initial full-track buffer followed by the original loop segment (831,936 to 3,049,740 frames). The DSP frame counter and pipe IRQ are serviced in the existing main loop while the unchanged fiction/Yu framebuffers remain displayed. The CIA access list requests `dsp::DSP`, not `csnd:SND`. The PCM memory is still 12,198,960 bytes, not a bounded stream. Full original CRI player/mixer, HCA, pause/sleep lifecycle and original game timing remain unrecovered.

Host tests validate the DSP buffer layout and flags, full interleaved PCM from both packaged formats (identical SHA-256 `77ecea7b106c8b6514cec785ce107c86b1b87e926668f4a09b06b2b44e513065`), original image bytes and texture decodes. Native ARM11 build, CIA hashes and 3DSX relocation tests pass. Actual DSP IPC execution and audible playback on Citra Nightly 2104 or hardware are not verified locally. The ELF exposes `pq_audio_result`, `pq_dsp_stage` (8 = submission completed), `pq_dsp_frames`, `pq_dsp_position`, `pq_dsp_sequence`, `pq_dsp_timeouts`. No diagnostic graphics were added.

ABI references (not linked dependencies): https://github.com/devkitPro/libctru/tree/master/libctru/source/ndsp and https://github.com/devkitPro/libctru/blob/master/libctru/source/services/dsp.c. The original ARM evidence above is the reconstruction basis.

## Pass 1 (historical, CSND superseded)

Original decompressed executable SHA-256 `2c35a688f9f5df986105b5ca0a24756642fc0b72c05f778b907cfd01fb483140`.

## Retail evidence

- Source-path string `program/src/sound/adx2/3ds/soundAdx2_3ds.cpp`. Retail middleware identifies itself as CRI Atom Sound/3DS Ver.1.38.00, built Apr 4 2014.
- `sound/bgm/sys_stream.acb`: 77,664 bytes; 467 cue records and 475 waveform records. `sound/bgm/sys_stream_streamfiles.awb`: 318,712,066 bytes; AFS2 v1, 4-byte offsets, 2-byte IDs, 32-byte alignment, 475 members. Direct scan: 397 ADX type 3/version 4 unencrypted, 32,728 Hz, cutoff 500 Hz (240 mono, 157 stereo); 78 HCA. 64 ADX headers contain a loop. Sound effects and event voice archives also exist: 724 ACB and 629 AWB entries across the original CPK. The 475 music-bank entries include short clips and multiple waveforms, not necessarily 475 songs.
- `BGM_001` CueNameTable row -> CueIndex 1 -> CueTable reference type 2, index 2 -> SynthTable reference type 2, index 3 -> SynthTable reference type 1, index 1 -> WaveformTable ID 1 (ADX). The original header defines 3,049,740 sample frames, stereo, 32,728 Hz; loop 831,936 inclusive to 3,049,740 exclusive. No WAV or music conversion is required during build.
- Original ARM function at `0x00226DE8` references the AWB path at `0x00226E9C` and ACB path at `0x00226EC4` through PC-relative addressing. `0x00226DF4` calls `0x002FC584` with both paths; `0x00226E0C` calls `0x00316770` with the BGM label and returned object; `0x002D2DEC` writes fields +0x40,+0x44,+0x48 and sets bit 1 at +4. The function also references the common SE bank. Analyst labels only; original semantics are not completely recovered.
- `dsp::DSP` string at `0x004D3FC8`; pointer at `0x0045FD7C`. A DSP1 component header occurs at file offset `0x48C314` (magic; component starts 0x48C214, length field 49,800). Further trace required before integrating the retail DSP interface.

## Current implementation

C99 `PqAdx.c` reads native AFS2 metadata and decodes original ADX frames into planar PCM16 with initial predictor histories and loop metadata, using fixed Q12 coefficients for the actual observed 32,728/500-Hz stream format. It does not implement all possible ADX variants. It is a format-compatible reimplementation, not recovered retail machine code. HCA and original CRI cue mixer are not implemented. No progress count is awarded for these new custom functions.

The existing build extracts original ACB and selects waveform ID 1 from the original AWB; the demonstration packs one unchanged ADX waveform in a standard AFS2 subset under the original AWB path, plus original ACB metadata. The ACB still describes the complete bank; only the selected cue can be played in this test. Original compressed stream SHA-256: `11cf0e31529c8972d63e74db251c1e122bb436cddbf4ba7f9569f4ac8cf5fbc8`. CIA uses its internal CPK, 3DSX uses adjacent `.assets` as before. Both retain original texture assets and unchanged display composition.

After the existing display appears, the native test requests two CSND channels, decodes the selected track into linear PCM memory (12,198,960 bytes; 16 MiB cap), flushes DMA data and submits PCM16 playback with separate left/right channels and original intro/loop boundaries. Compressed input reads are batched; this version predecodes the selected track into memory, not a bounded streaming PCM ring. It is a provisional CSND output adapter, not the retail DSP mixer. Audio error is independent of the graphics path; `pq_audio_result`, `pq_audio_samples`, `pq_audio_rate`, `pq_audio_loop_start` are ELF diagnostic symbols. No new external build tools required. Older Citra builds may not implement CSND; use a CSND-capable emulator such as Azahar or hardware. Actual emulator/hardware playback is unverified. User's later local display fix remains unavailable and is not included.

## Verification

- Full original bank: 397/397 ADX entries decoded successfully, 78 HCA identified and skipped. No claim of sample-by-sample parity for all 397. Test `audio_bank_scan.c` uses original CCI offset 708411536 and size 318712066; use matching USA ROM only.
- Both exported CIA RomFS and 3DSX asset archives decode BGM_001 into identical interleaved PCM16. Compare all 3,049,740 declared stereo frames to FFmpeg ADX reference (excluding the last 20 padding frames in FFmpeg): exact, SHA-256 `77ecea7b106c8b6514cec785ce107c86b1b87e926668f4a09b06b2b44e513065`.
- Host original texture, asset archive and RomFS/CRILAYLA tests pass. ARM11 build, ELF linking, 3DSX relocations and CIA hash checks pass. No physical/emulated playback verification.

## Next

Trace original bank/voice/player allocation and cue command functions starting with 0x226DE8 and 0x316770; identify DSP pipe initialization and original streaming/mixer data structures. Implement bounded playback buffers and HCA decoding before expanding the native cue test. Keep source assets in original encodings and mark temporary adapters separately from translated functions.

Platform ABI references: https://www.3dbrew.org/wiki/CSND_Services ; https://docs.mikage.app/CSND_Shared_Memory/ ; libctru CSND interface (service ABI and loop command behavior only). ADX validation: FFmpeg ADX decoder reference, independent PCM comparison.
