# Step 2 — renderer call-site audit continuation

## Evidence

Examined the supplied decompressed US ARM11 executable from the earlier `personaq_decomp.zip`, with code mapped at 0x00100000. SHA-256 is `2c35a688f9f5df986105b5ca0a24756642fc0b72c05f778b907cfd01fb483140`, matching the Step 2 checkpoint. Text segment length: 0x3C93AC bytes. ARM instructions were decoded with LLVM 17 using the ARM1176JZF-S CPU profile. Findings below use the original instruction stream, not visual comparisons or guessed C implementations.

## Confirmed new findings

* The routine at 0x001480EC is a caller of the previously studied vertex-binding routines. Its direct call at 0x0013D5D8 is a further upstream lead. It checks a record type of 0x10000001, and uses a separate allocation through an indirect call before generating binding and reset command data.
* The routine at 0x00152298 is another size-calculation routine used alongside the already documented 0x00152224. The call at 0x001481D8 is verified, and the caller uses both returned lengths for command-buffer allocation. This establishes that inspecting binding generation alone is insufficient to understand the containing resource setup.
* The shader setup routine at 0x0010DA10 contains an inline literal naming `defaulttexturevs.shbin` at 0x0010DB94. One branch calls shader initialization at 0x00118FA0; another calls the studied shader upload at 0x0011D62C. This is a specific default-texture-shader path, not evidence that the same path handles all 3D materials.
* The original routine at 0x00118FA0 references five shader symbols, verified against inline ASCII literals and the instructions passing their addresses into 0x0032FC3C.

| Literal address | Shader symbol | Lookup call site |
|---|---|---|
| 0x001190D4 | aPosition | 0x00119014 |
| 0x001190E0 | aColor | 0x00119040 |
| 0x001190E8 | aTexCoord | 0x0011906C |
| 0x001190F4 | uMatrix | 0x00119098 |
| 0x001190FC | uMaterialColor | 0x001190C0 |

* Within this shader path, two subsequent command-writing routines at 0x0011B1F8 and 0x0011B138 are called after shader upload. These provide evidence for separate uniform command generation, but not yet for material evaluation or skeletal transformation.
* The helper at 0x003384CC consumes the distance between two pointers (rounded down to a multiple of four) and forwards it to 0x0016F4DC. Calling that helper is not, by itself, proof of hardware GPU submission.
* The addresses associated with the original AsdGfxModel.cpp source path in the source-path inventory are not necessarily function entries. In particular 0x0017D9B8, 0x0017E05C and 0x00184310 are ASCII source-path literals, verified directly from the executable. They must not be counted as recovered functions.

## Cross-reference verification

Selected direct ARM branch-link instructions from the original text segment; all listed sites were manually decoded with LLVM. This does not include indirect calls or Thumb call sites, so it is not a full call graph.

| Caller instruction | Destination |
|---|---|
| 0x0013D5D8 | 0x001480EC |
| 0x001481C8 | 0x00152224 |
| 0x001481D8 | 0x00152298 |
| 0x00148224 | 0x0015E91C |
| 0x00148234 | 0x00152018 |
| 0x0010DA90 | 0x00118FA0 |
| 0x00118FCC | 0x0012BA88 |
| 0x00118FE4 | 0x0012B8AC |
| 0x0010DAB4 | 0x0011D62C |
| 0x0010DAD4 | 0x0011B1F8 |
| 0x0010DAFC | 0x0011B138 |
| 0x0010DB7C | 0x0011B1F8 |
| 0x0010DB84 | 0x003384CC |

## Status

This is an analysis-only checkpoint. No runtime C99 implementation, assets or executable are included, and no GitHub changes were pushed in this pass. The prior checkpoint's instruction-level test count has not been increased or rerun here. General material selection, texture state, skeletal transformations, and actual native GPU submission remain unverified. No hardware or visual parity claim is made.
