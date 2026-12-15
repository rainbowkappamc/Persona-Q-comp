# Persona Q (USA) reverse-engineering workspace

Independent C99-first project. Original game binaries and assets remain local. The source tree follows paths found in Persona Q's executable.

## Verified contents
- Product CTR-P-AQQE, title 0004000000123400, application PSQ.
- Decompressed executable: 4,837,376 bytes.
- data.cpk: 7,722 indexed members.
- 243 original source-path references and 670 relative constructor entries.
- Four C99 routines reconstructed and host-tested. No playable or matching build yet.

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
