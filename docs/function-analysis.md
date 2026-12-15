# USA executable-wide function discovery

Source: original decompressed USA executable, SHA-256 `2c35a688f9f5df986105b5ca0a24756642fc0b72c05f778b907cfd01fb483140`. Text virtual range starts at 0x00100000, length 3,969,964 bytes. LLVM 19.1 ARM/Thumb disassembler was used locally.

## Results

- 19,540 distinct candidate entry addresses (19,488 ARM, 52 Thumb).
- 19,476 with a decodable first instruction; 64 failed decoding and remain listed but excluded from the progress denominator.
- 10,779 targets have direct-call evidence from 47,745 decoded call sites, including calls discovered from speculative prologue roots.
- 15,452 have ARM stack-saving prologue evidence; 670 are actual relative constructor targets recovered from the original table; 54 are previously documented anchors. Evidence categories overlap.
- 8,077 have only stack-prologue evidence and warrant lower confidence than constructor/call targets. No instruction overlap flag was observed at proposed entries in this run.
- Highest direct-call site counts: 0x0033DD08 (1,066), 0x0033DB20 (805), 0x002FF25C (727), 0x0033DA0C (587), 0x0033CD58 (556). These are useful shared-routine investigation targets; their original names/roles are not established by counts.

## Inventory and reproduction

`config/discovery/entries-01.csv` through `entries-04.csv` contain the full sorted candidate list. Columns: address (Thumb bit cleared), mode, combined evidence, direct_call_sites, disassembled. No original executable bytes are included. The original combined CSV SHA-256 is recorded in `scan-summary.json` in that directory. Rebuild the combined CSV from your local extracted original:

```sh
python tools/scan_functions.py extracted/exefs/code.bin --out discovered_functions.csv
```

Requires an LLVM shared library exporting ARM disassembler functions (tested on Linux, LLVM 19.1; use --llvm to specify a path). This is an optional analysis tool, not a dependency of build.bat. The scanner traverses direct branches/calls from known anchors, seeds ARM stack-saving signatures across text, and checks Thumb pointer/prologue evidence. It terminates basic paths on recognized control transfers, invalid instructions and return-like operations.

## Limits and next analysis

A decoded instruction does not establish a valid function entry. Data may resemble instructions or prologues; direct calls can come from falsely identified code; tail-call targets, indirect calls, vtables, jump tables and unreferenced leaf routines can be missed. This is an initial executable-wide candidate inventory, not a confirmed total function count, exhaustive control-flow graph, function-size coverage or matching decompilation. Review the 64 undecodable entries and prologue-only candidates first; cross-check against Ghidra analysis and recover indirect dispatch targets, boundaries, calling conventions and original symbols. Preserve existing tested translation statuses. No gameplay or renderer changes in this pass.
