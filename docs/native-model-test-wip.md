# Native Model Test and lightweight packaging (work in progress)

This checkpoint preserves current implementation progress, not a completed original renderer.

- The model accessor translations are in `src/asdsdk/Sys/Graphics/gfx/AsdGfxModel.c`; the added routines cover the ATBC/MDLSIGN container, mesh and primitive spans, attribute descriptors, and the original index-count/offset packet fields. The local original ARM/VFP parity harness passed 514 comparisons on three original model fixtures. The fixtures and original executable are not committed.
- `Model Test` lists compatible BAM and BCMDL model entries, selects with A, and orbits with the Circle Pad. The native preview uses the existing custom CPU rasterizer at 200x120, upscaled to the top display. It is not a translation of the full original PICA200 pipeline, original materials, or skeletal animation. Unsupported layouts are not claimed to work. Native interactive playback has not been verified.
- `build.bat --exclude-extracted` packages custom assets without requiring the original ROM. Supplying `--rom` with this option extracts the original DSP component only, for audio playback. `--model-filter` can limit extracted model paths in a full build. Required missing assets have a Rosalina-style bottom-screen diagnostic and halt the application loop.
- A previous local lightweight ARM11 build produced both CIA and 3DSX packages; this checkpoint does not claim hardware verification. The debug-menu regression test was rerun successfully.
- Reconstruction progress must not count custom debug/preview code as translated game functions. Full geometry binding, material and shader execution, animation and PICA200 submission remain open.

No retail game assets, executable bytes or compiled homebrew packages are committed here.
