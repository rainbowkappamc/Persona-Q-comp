# Original model handling: pass 1 (USA)

## Scope and evidence

This is direct C99 reconstruction of selected original ARM/VFP routines, not an independent model renderer. The executable inspected is the decompressed USA `.code`, SHA-256 `2c35a688f9f5df986105b5ca0a24756642fc0b72c05f778b907cfd01fb483140`, mapped at `0x00100000`. All addresses below are original virtual addresses. Names prefixed `pq_model_` are descriptive names, not recovered original symbols.

Source path strings embedded in the executable establish `AsdSDK/Source/Sys/Graphics/AsdGxModel.cpp` (e.g. `0x003168D8`) and `AsdSDK/Source/Sys/Graphics/gfx/AsdGfxModel.cpp` (e.g. `0x0017D9B8`, `0x00181898`, `0x00184310`). Other embedded paths include `core/AsdGxRenderOt.cpp`, `core/AsdGxCommandList.cpp`, `core/AsdGxShader.cpp`, `DgAreaModel.cpp`, `DgModel.cpp` and `BattleUnitDraw.cpp`. These are evidence of components, not function symbols or proof of a particular draw algorithm.

## Real assets

The CPK index contains 1,030 `.bam` and 29 `.bcmdl` files. Three original members were extracted locally with `tools/extract_asset.py` from the cartridge image, including CRILAYLA decompression. The translated count and dictionary access routines were tested on all six model entries across these three files:

| Asset | CGFX start in file | Count | Entry offsets relative to CGFX |
|---|---:|---:|---|
| battle/model/player/pc001.bam | 0xA100 | 1 | 0x26C |
| battle/model/enemy/em003.bam | 0x200 | 1 | 0x1B4 |
| dungeon/model/d04_area.bcmdl | 0x0 | 4 | 0x26C, 0x7840, 0xDF38, 0x146A0 |

Both BAM samples have an `ATBC` container header, with embedded CGFX. BCMDL sample starts with `CGFX`. All returned entry addresses point to records whose bytes at +4 are `CMDL`. Other observed chunks include `SOBJ`, `MTOB`, `DICT`, `CANM`. These observations do not establish how every BAM variant stores data. Locating CGFX by signature in the parity harness is fixture selection, **not** a translation of the original BAM loader.

## Confirmed call sequence

`0x00178534` calls `0x0017D754` at `0x0017857C`; the latter calls `0x00180F5C` at `0x0017D7E0` and stores its return at caller object +0x0C, clears +0x10 and sets flag bit 0. `0x00180F5C`:

1. Calls `0x001878F4` at `0x00180F78`, obtains count from wrapped CGFX +0x1C, returns zero on empty count.
2. Calls `0x001818D8` to map input flags and `0x00181848` to allocate an array. Allocation size is `8 + 156*count` (32-bit arithmetic); header +0 holds array base (+8), +4 holds count. Allocation and debug helpers are not yet translated.
3. For each index, calculates record address at 156-byte stride (`0x00180FB8`–`0x00180FC4`), retrieves the dictionary entry via `0x001874AC`, initializes the new record via `0x001809CC` and stores a newly allocated 8-byte object at +0x90 via `0x00184354`. The latter stores the record pointer and initial count 1.
4. Calls `0x00183E8C` on the selected resource, stores result at +0x08 and ORs the mapped flags into +0x00.
5. Creates two resource pointer arrays, stored at +0x0C and +0x10, using `0x00184734`; fills via calls to `0x001840E0` and `0x00184A64`. Their semantics and full resource types are still under investigation.
6. Calls `0x00180B34`, `0x00181A54`, `0x00184DC4`, `0x00181E78`, `0x0018190C`; stores results at +0x14, +0x18, +0x78 and +0x74 as applicable. `0x00181E78` loops over entries of the +0x78 object, calling `0x00181D5C`. That routine forwards a flag mask to `0x001853A8`, which reads resource +0x48 and branches on flags and a byte count at subobject +0x05. It also invokes resource state setters and initializes four-float fields using exact 1.0 and 0.0 constants. Full state and GPU command semantics are not established yet.

A second construction path `0x001783A4` creates a new array from existing records using the same flag mapping, 156-byte stride and initializer, then copies/recreates dependent resources. These paths establish the original CPU-side model/resource management design; they are not a recovered GPU draw loop.

## Directly translated functions

| ARM entry | C99 function | Behavior |
|---|---|---|
| 0x00328358 | pq_model_relative | Resolve nonzero relative offset from field address, else null |
| 0x001878F4 | pq_model_count | Read wrapped resource +0x1C |
| 0x001874AC | pq_model_entry | Resolve CGFX +0x20 dictionary pointer, then entry at dict +0x28 +16*index; resolve relative pointer |
| 0x001818D8 | pq_model_flags | Map five flag bits exactly |
| 0x0033A8B8 | pq_model_identity | Store 3x4 identity matrix with original IEEE754 bit values and store order |
| 0x001809CC | pq_model_record_init | Unit scale at +0x60..+0x68, identity at +0x30, set bits 1/2, +0x6C=0xFFFFFFFF, +0x70=0, +0x7C=0x3F99999A |

The dictionary accessor also collapses its original stack-local pointer wrapper helper calls. Original accessors assume valid pointers/indices; the translations retain those preconditions. They use the existing `PqRuntime` guest-memory callbacks rather than assuming host pointers are 32 bits. The parity harness runs original instructions including nested BL calls, stack operations and the VFP moves/stores in the initializer; compares return values and ordered externally visible writes, excluding original scratch stack writes. It rejects unsupported instruction forms. It is not a full ARM emulator or GPU emulator.

## Build and reproduce

From the project root after applying this update (requires your original locally extracted `.code` and sample assets):

```sh
cc -std=c99 -O2 -Wall -Wextra -Werror -shared -fPIC -Iinclude src/asdsdk/Sys/Graphics/gfx/AsdGfxModel.c -o model_parity.so
python tests/model_arm_parity.py extracted/exefs/code.bin model_parity.so extracted/assets/battle/model/player/pc001.bam extracted/assets/battle/model/enemy/em003.bam extracted/assets/dungeon/model/d04_area.bcmdl
```

Verified: 85 cases passed, including all six real model entries. C99 compiled on host and for ARM11 (`--target=arm-none-eabi -mcpu=mpcore -marm`, freestanding). The separately provided ARM object is relocatable, not a standalone program. The source is placed in the project-root reconstruction tree; no platform runtime, GUI, audio or build packaging files changed. No original assets or executable bytes included.

## Remaining work

The asset wrapper loader, model instance construction dependencies, mesh/index data binding, skeletal animation evaluation, material state and actual PICA200 command submission still need direct reconstruction. No arbitrary substitute renderer was added; no 3D image or new CIA/3DSX is claimed. Repository and progress counters unchanged.

## Pass 2: shape accessors and desktop proof

The following routines are directly translated and tested against original ARM instructions: 00187950 (shape count), 00187670 (shape relative-offset array entry), 00187910 (attribute count), 001875A4 (attribute entry), 0018BFD0 (mesh count). The expanded parity harness passed 200 cases across Yu, enemy and dungeon fixtures. Both desktop tools compile these translations into their model loader. The original `battle/model/player/pc001.bam` contains `pc001_model` and texture `sd_p4player_t01`: five mesh parts, 2,015 vertices, 2,619 triangles, 256x256 ETC1 texture. Exported positions match the original float32 bits and all 7,857 indices match the original buffers.

The desktop bridge interprets the observed interleaved float attributes and 8/16-bit triangle lists; its textured orthographic rasterizer is custom. Neither PICA200 command submission, original shaders/material evaluation nor skeletal animation is reconstructed by this proof. The default Yu preview hides card and weapon meshes for the body bind-pose view; All meshes displays the untransformed accessory geometry. Multi-texture models are shown without textures; unsupported layouts are rejected. The tools do not claim full CGFX compatibility or model import/re-encoding. No game-runtime build changed.
