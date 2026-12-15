# Persona Q USA reconstruction roadmap

## Current checkpoint (December 2026)

- Original USA title 0004000000123400, ARM/Thumb reference executable, 7,722 CPK entries, 243 source-path references and 670 unique constructor targets indexed.
- C99 startup, scheduler and texture routines partially recovered. Three leaf routines have 38 original-ARM comparison cases; other host tests are not instruction parity.
- Reproducible 3DS boot/texture demo produces CIA, CXI, ELF, 3DSX and assets under `exports/3ds/` from a decrypted original CCI/3DS or CIA. CIA includes a small self-contained RomFS/data.cpk containing original stored texture members. 3DSX uses an adjacent .assets file. Output title ID remains 000400000F7A9D00.
- Dual-screen rendering is provisional; the supplied original CTPK/STEX/TMX data is used unchanged. Software ETC1, framebuffer composition, CPK/CRILAYLA and service adapters are reimplementations, not proven retail routine translations. The user's later local display fix has not been supplied. No full retail gameplay, full-ROM matching, or independent console/emulator validation is claimed.

## Phase 1 — inventory and evidence (executable-wide first pass complete; review ongoing)

- Preserve original dump hashes, extracted ARM/Thumb code and section addresses. Never commit copyrighted original assets or executable bytes.
- `make inspect`, `make index`, `make reference` produce local analysis inputs. Load reference.elf in Ghidra as ARM little-endian 32-bit v6; use the existing symbol-import script. Record real function entry, mode, boundaries, cross-references and evidence before naming functions.
- `config/discovery/entries-*.csv` contains the 19,540 unique static candidates from the original executable; 19,476 decoded at their proposed entry addresses. `config/functions.csv` overlays curated statuses and symbols. Review the 64 undecodable candidates, resolve indirect calls/vtables, confirm boundaries and merge reviewed Ghidra exports. The scan is not a definitive total or proof of a function boundary. See [function analysis](function-analysis.md).
- Run `python tools/progress.py` after updating the inventory. The README SVG and JSON derive from the same data. Do not inflate progress with adapters, guessed names, incomplete routines or duplicate addresses. See [progress rules](progress.md).

## Phase 2 — recover application startup and resource path (next)

1. Follow callback registration at 0x10138c, phase-1 application allocation at 0x102450, and 0x103eec dispatch. Identify the actual application update function, state transitions and original object layouts before building the title flow.
2. Resolve original memory/allocator dependencies (0x1012b0, 0x104638, 0x104658), service initialization and scheduler callbacks. Reconstruct complete functions with explicit guest/host pointer handling; compare return values, writes and callback effects.
3. Trace original archive opening 0x104684 from 0x101eb8, then resource lifetimes, texture creation/upload, sprite coordinates, UVs and filtering. Compare current native decoder/presentation with original behavior; replace provisional components only when supported by evidence.
4. Establish original title/logo and disclaimer sequence, input, screen selection and timing. Verify against an original-game capture and test on Citra/hardware when available.

## Phase 3 — original gameplay subsystems (planned)

- Recover script VM and messages (BF/BAM/TBL as identified by actual file signatures and call graphs), font and UI rendering, input/save, audio and resource management.
- Trace dungeon navigation, map/grid, movement, encounters and battle command dispatch, turn order, damage, skills, effects and results. Recover original tables and layouts instead of inventing gameplay behavior.
- Progressively integrate each recovered subsystem into the 3DS target, retaining a host-testable C99 core. No new platform target until requested.

## Phase 4 — parity and completeness (continuous)

- Use fixed-width types, explicit this pointers and vtables, C99 layout assertions, documented guest addresses. Preserve original function behavior; label guesses and incomplete service boundaries.
- For each original function: document address/mode, name (analyst label unless proven), source symbol, test and status. Run host unit tests, original instruction parity where practical, compare build outputs and record actual platform tests separately.
- Track whole-game coverage only after a credible executable-wide function inventory exists. Matching compiled retail bytes is a distinct future metric, not the current reconstruction percentage.
