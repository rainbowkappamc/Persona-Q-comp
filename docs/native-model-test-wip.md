# Native Model Test and lightweight build checkpoint

## Original-code audit

The model container, dictionary, shape/mesh/primitive spans and descriptor accessors are direct translations in `src/asdsdk/Sys/Graphics/gfx/AsdGfxModel.c`, mirrored in the shared desktop/native loader. The original indexed-draw routine begins at `0x0048A228`. Its mode lookup at `0x0048A238..0x0048A24C` selects 4/5/6 from the original table at `0x004D945C`, or 0x6010 on the forced path. The translated `pq_model_draw_packet` reproduces all 28 words emitted at `0x0048A290..0x0048A3A4` with an already-resolved buffer offset. It rejects unsupported mode bytes on its checked input path. 144 new instruction comparisons cover all three table entries, forced/non-forced mode, 8/16-bit indices, and multiple address/count values; total 658 comparisons with the original ARM/VFP harness and three local game assets.

Both native and desktop model loaders now use the translated packet's index count and primitive word. For the preview-only triangle list bridge, mode 0 preserves the observed original triangles; modes 1 and 2 expand strips and fans. A synthetic mutation of the locally extracted Yu BAM tests both expansion paths and rejects unknown mode bytes. The original unmodified Yu still produces 2,015 vertices and 2,619 triangles. Original model fixtures are not checked in.

The 3DS Model Test uses the shared loader, the Circle Pad, and protected framebuffer page swaps. Its top-screen preview is a custom CPU rasterizer at 200x120 (scaled to 400x240), **not original PICA200 rendering**. The translated command packet is used for geometry interpretation, not submitted as a complete original GPU pipeline. Original material/shader setup, skeletal animation, full vertex-buffer binding and GPU execution remain incomplete. Multi-texture assets and non-interleaved/unsupported vertex layouts are not faithfully reproduced. The 2 MiB model-file limit also excludes 38 of the 1,059 original BAM/BCMDL files based on the local CPK inventory. The native implementation is a checkpoint, not a claim of completed rendering reconstruction.

## Test on hardware

`START` opens the debug menu. D-pad to `Model Test`, press A to enter and A again to select a model. Circle Pad rotates it horizontally and vertically. B returns to the menu. Only supported model layouts are previewable; failure displays the existing error line. The original model data is not stored in the Git repository.

## Lightweight build

From the repository root:

```bat
build.bat --exclude-extracted
```

This mode does not open a baserom or extract the original archive. It includes local compatible ADX, CTPK, BAM, BCMDL and raw CGFX files under `assets/`. Example: copy a locally extracted `pc001.bam` to `assets/yu.bam`. Startup skips the original title/disclaimer tests in lightweight mode so the debug menu works with only custom assets. Audio requires the original DSP component. Supply `assets/sound/dsp_component.bin` locally (its exact US executable-derived SHA-256 and length are checked), or add `--rom PATH` to extract only that component. If it is not present when audio is selected, the bottom screen shows the missing path and the application loop halts. The same missing-asset handling applies to required selected files and archive metadata. To resume, rebuild with the required asset and restart.

`--model-filter` is repeatable for regular builds and limits extraction by path glob. Full original extraction is still the default. Large models and unsupported layouts remain outside the current preview's coverage.

## Verification for this checkpoint

- 658 original ARM/VFP parity cases, including 144 full draw-packet comparisons (final 28-word memory state).
- Original Yu camera regression: 35,824 non-background pixels, 35,027 changed on orbit, zero pan-shift differences; reset reproduces the original camera output byte for byte.
- Synthetic strip/fan bridge test passed.
- Native debug input, HID ring, framebuffer bounds and missing-asset screen regression passed.
- No-ROM custom model and texture packaging passed; output directory contains only the selected custom files and generated metadata.
- Both native Windows C99 tool executables cross-compiled and linked. Windows source compiler path was corrected separately for CI.
- ARM11 lightweight build compiled and packaged CIA (6,685,632 bytes), 3DSX (62,160 bytes) and adjacent assets (6,497,182 bytes) with local Yu, custom audio and custom texture. All package hashes and relocations verified by the existing packers. No physical-console execution was available for this checkpoint.
