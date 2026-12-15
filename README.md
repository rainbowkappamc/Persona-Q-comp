# Persona Q (USA) reverse-engineering workspace

[![Discovered function reconstruction progress](docs/progress.svg)](docs/progress.md)

[Roadmap](docs/plan.md) · [Executable-wide function inventory](config/discovery) · [Curated function statuses](config/functions.csv) · [Progress data](docs/progress.json) · [Session handoff](AGENTS.md)

Independent C99-first project. Original game binaries and assets remain local. The source tree follows paths found in Persona Q's executable.

## Verified contents
- Product CTR-P-AQQE, title 0004000000123400, application PSQ.
- Decompressed executable: 4,837,376 bytes.
- data.cpk: 7,722 indexed members.
- 243 original source-path references and 670 relative constructor entries.
- Executable-wide static scan: 19,540 distinct candidate entries; 19,476 decoded, 64 unresolved. See [analysis](docs/function-analysis.md).
- Partial C99 startup, scheduler and texture reconstruction; see the tracked progress above. No playable or matching retail build yet.

## Reproduce
Requires Python 3.8+, C99 compiler, make and LLVM tools (clang, ld.lld, llvm-objcopy, llvm-objdump).
Place a decrypted cartridge at baserom/personaq.cci, then:
```sh
make inspect
make index
make reference
make test
```
Import extracted/reference.elf into Ghidra as ARM little-endian 32-bit v6. Generated indexes and disassembly are rebuilt locally. See docs/ for the plan.

## Native 3DS boot / texture demonstration

See [platform/3ds/README.md](platform/3ds/README.md). Put a decrypted original USA Persona Q CCI/3DS/CIA in `baserom/`, supply the local LLVM compiler and Python 3, then run `build.bat` on Windows. The build extracts only the necessary original game assets automatically and generates a self-contained CIA (title ID 000400000F7A9D00), CXI, ELF, 3DSX and external .assets file for homebrew. No retail files or LLVM binaries are tracked.

Build outputs are written to `exports/3ds/`.

Current example: original fiction disclaimer and Yu portrait, with C99 runtime, partial texture reconstruction, native CPK/CRILAYLA and self-RomFS access. This is a boot/graphics demonstration, not a playable recompiled Persona Q.

Local verification: rebuilt the last local CIA byte-for-byte from the original CCI (SHA-256 `41f69ea16efe2e953dda403e88c289ef734b14a6592f8c054e1da8fcb7999c4e`). Asset, RomFS/CPK and texture C99 tests passed. CIA-input extraction was checked with a synthetic decrypted CIA wrapper, not an actual retail CIA. Emulator/hardware launches and Windows builds were not independently tested; the user's subsequent local display fix has not been provided.

test
