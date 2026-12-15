# Asset selection latency fix

## Original executable evidence
USA decompressed code SHA-256 `2c35a688f9f5df986105b5ca0a24756642fc0b72c05f778b907cfd01fb483140`.
ARM disassembly checked in `reference.elf`:
- `0x101edc–0x101ef0`: allocate two 524288-byte resources via `0x104638` (their specific purpose is not established).
- `0x101f14–0x101f18`: pass `data.cpk` to `0x104684` during phase-one initialization.
- `0x1046dc`: invoke the archive bind wrapper `0x33c3e0`, which forwards to `0x114f10` with an additional constant argument 1.
- `0x1046e4–0x10472c`: poll via `0x33c35c` (reads state at object +0x20, after `0x115328`); terminate on state 2 or 6. The other states run service work via `0x33c34c` and wait-related calls before polling again.

This confirms archive binding occurs during startup rather than each debug selection. It does NOT establish the retail metadata cache implementation. The custom debug loader and PQASSET1 container have no retail instruction equivalent; the changes below are targeted compatibility-runtime optimizations, not claimed original-code translations. No reconstruction credit is claimed.

## Changes
- PQASSET1 directory reads were one 128-byte record per FS request. Retain up to 1024 records (128 KiB) for the active immutable archive, invalidating on open or archive identity change. Larger archives use contiguous batches. `sd_read` still splits requests at 64 KiB. No on-disk changes.
- CPK reuses the existing 512 KiB TOC workspace rather than rereading it on each lookup. Resolve directory and filename columns once per scan. Invalidate on open. No additional full TOC buffer.
- AWB waveform ID scans read up to 1024 bytes at a time instead of one ID per call; retain the existing offset and alignment checks.
- ADX streaming read batch: 128 to 512 blocks. The workspace is caller-owned, persistent on 3DS; PCM allocation and 64 KiB runtime stack remain unchanged.
- Caches assume immutable archives and the existing single-threaded runtime. No menu, display, DSP handshake, codec math, assets or icon changes.

## Verification
`tests/asset_loading_test.c` counts requests split at the runtime's 64 KiB FS read cap, for the same archive and selection order with old and new sources. These are host-side request counts, not measured hardware latencies.

| Archive / workload | Before | After |
|---|---:|---:|
| 3DSX cold graphic list lookup | 630 | 2 |
| 3DSX 760 graphic lookups (warm) | 290466 | 0 |
| 3DSX graphics incl. read/decode | 292446 | 1980 |
| 3DSX 397 music selections incl. two initial PCM chunks | 364943 | 4548 |
| CIA 760 graphic lookups | 1520 | 0 |
| CIA graphics incl. read/decode | 2281 | 761 |
| CIA 397 music selections incl. two initial PCM chunks | 91013 | 4548 |

Matching old/new FNV-1a checksums: decoded graphics `000cb223`, waveform metadata + initial stereo PCM `1a45ef21` for both formats; entry lookup hashes also match within each format. Full streaming-to-reference comparison including loop transitions passed on original stereo, original mono, and custom `adxtest1.adx` (8,848,021 frames combined). ARM11 C99 compilation/link and CIA/3DSX packaging validation passed. Existing RomFS reused unchanged. Hardware timing not measured.
