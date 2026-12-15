# Native 3DS build (current dual-screen test)

Place one decrypted **USA Persona Q** original `.cci`, `.3ds` or `.cia` in the repository's `baserom/` directory. No game assets are included in Git. Each build indexes the original RomFS CPK and extracts the existing boot assets and compatible CTPK/ADX test assets; the CIA repacks their original CRILAYLA stored bytes into its own `RomFS/data.cpk`. The 3DSX uses an adjacent `pq_boot.assets` containing the original decoded CPK member bytes, not PNGs. The four-byte boot marker is generated locally. No full retail archive is embedded.

Windows: place LLVM 18.1.8 (clang.exe, ld.lld.exe and runtime DLLs) in `platform/3ds/llvm/bin/` and install Python 3. Run the repository-root `build.bat`. The provided freestanding C99 headers are already tracked. Alternatively, from the repository root run `python platform/3ds/build.py --host-tools --rom "path/to/Persona Q.cci"` with Clang/LLD on PATH. Both formats require a decrypted dump; the CIA reader does not decrypt title keys. It supports main content index 0 with plaintext NCCH. Only USA title ID 0004000000123400 is accepted.

Outputs in `exports/3ds/`: `pq_boot.cia` (self-contained, ID 000400000F7A9D00), `pq_boot.cxi`, `pq_boot.elf`, `pq_boot.3dsx` and `pq_boot.assets`. For 3DSX, put the `.3dsx` and `.assets` together on SD; CIA needs no external files. The public platform certificate chain is retained solely for unsigned CIA packaging. The original-game title ID is never used for outputs.

This reproduces the last local source: fiction disclaimer at native pixels on top, Yu on bottom; original CTPK/CRILAYLA, C99 texture and display routines, native FS/GSP service calls, corrected self-RomFS path. The decoder is a partial reconstruction, with software ETC1 and framebuffer presentation rather than fully recovered original GPU routines. User's subsequent local fix was not supplied and is not included. No original game code or assets are checked in; original game execution, Windows batch, actual CIA/3DSX execution and exact retail rendering parity are not verified. See `docs/texture-decoder.md` for the original routine evidence (historical texture pass).

## Audio demonstration

The boot test extracts the original compatible ADX BGM waveforms and the retail DSP component from the supplied USA executable, and submits stereo PCM16 via `dsp::DSP` on the same screen. CSND is no longer used. See [audio reconstruction](docs/audio.md) for the original audio archive, decoder, compatibility and test details. The native playback remains unverified.

Internal debug menu: press START to open or close on the bottom screen, D-pad up/down to select, A to toggle, B to close. The music toggle stops/restarts the selected track; graphics toggles the test images. Music Test and Graphic Test let you select original ADX/CTPK assets. Drop additional compatible files into repository-root `assets/` and rebuild. See [debug menu notes](docs/debug-menu.md).

## Model Test and smaller test builds

See [native Model Test checkpoint](../../docs/native-model-test-wip.md) for the original-code evidence, preview controls, limitations and `build.bat --exclude-extracted` usage. The model preview is not yet the original GPU rendering pipeline.
