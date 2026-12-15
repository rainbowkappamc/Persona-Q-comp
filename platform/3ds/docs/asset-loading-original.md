# Original ARM archive accessor reconstruction

Original USA decompressed code SHA-256: `2c35a688f9f5df986105b5ca0a24756642fc0b72c05f778b907cfd01fb483140`.

This update supersedes the AWB lookup and UTF accessor paths in the fast-assets update. It integrates directly translated routines into the active debug asset loader, rather than merely adding unused reference functions.

| Original address | Integrated behavior |
|---|---|
| 0x004AE074–0x004AE138 (within 0x004AE028) | AWB binary search with original 16-bit index arithmetic |
| 0x004BC694 | Aligned waveform start and length calculation |
| 0x0031BCB0–0x0031BD8C | UTF column name search, odd first then paired descriptors |
| 0x00311CD4–0x00311DAC | UTF numeric row/constant access |
| 0x00311DB0–0x00311E74 | UTF 64-bit numeric access for representable values |

The original caller at 0x004AF638 supplies resident AWB metadata; the original metadata size calculation is at 0x0016B274. Our compatibility adapter reads the metadata into a persistent 512 KiB workspace before searching. It retains the existing validation and supports 2/4-byte waveform IDs and offsets, power-of-two alignment and the existing 32-bit archive span interface. UTF constant bytes remain in disk byte order in our adapter. The original header checks, full archive binder, file path traversal and asynchronous CRI scheduler have not been fully translated. PQASSET1 is a custom debug archive; its batching and filesystem service adapter remain custom. No claim of complete retail loader reconstruction is made.

## Verification

Run `python tests/cri_arm_parity.py /path/to/code.bin /path/to/original.awb` from platform/3ds using a Linux host C compiler. The test interpreter executes original ARM instructions, with strcmp and 64-bit division ABI hooks. The optional AWB input can contain only its complete metadata header. The original executable and retail assets are not distributed in this source update.

- 1,311 AWB search/range cases (including every one of 475 retail waveform IDs), 152 UTF column search cases and 64 numeric access cases passed: 1,527 total.
- All 760 graphic entries and 397 supported ADX entries retained the previous decoded checksums in CIA and 3DSX host-side tests.
- Music selection plus two initial PCM chunks: 4,548 to 4,151 filesystem read requests across 397 entries, compared with 364,943 in the pre-batching 3DSX version. Graphics decode requests unchanged from the fast-assets update.
- Stereo, mono and custom ADX streaming/loop parity passed (8,848,021 frames).
- ARM11 compilation/link and CIA/3DSX packaging validation passed. The previous RomFS and external asset pack are unchanged. Hardware loading latency is not measured.
