# Decompilation plan

## Phase 1: preserve and map (current)
The cartridge, compressed ExeFS code, decoded code and section addresses are the reference. Do not modify originals. Keep SHA-256, byte offsets and guest addresses attached to findings. The ELF is only a container for analysis; the original ARM/Thumb instructions are unchanged. Source path strings name original modules, not necessarily code boundaries. symbols.csv distinguishes reviewed entries, translated routines and constructor-table targets.

## Phase 2: recover executable structure
- Trace the ARM entry at 0x00100000 and Thumb transition at 0x00100d60. BSS clearing, relative constructor walk, empty absolute constructor walk and a 16-bit cursor reader are already translated. Follow initialization, main dispatch, task queues, allocator and application state. Preserve literal pools and distinguish instructions from data.
- Use actual original source strings and cross-references to anchor modules; locate vtables, constructor bodies, RTTI if present, and globals. Don't assign original class names to guessed layouts. Record size, offset, caller, callee and ARM/Thumb mode before moving a function to its final C99 file.
- Represent C++ classes as C99 structs with explicit this pointers, vtables and lifetime functions where required. Use uint32_t for guest addresses/handles and fixed-width fields. Keep host pointers separate. Validate structure offsets with C99 compile-time checks. No C++ runtime assumed.

## Phase 3: reconstruct platform-independent subsystems
- Start with original archive and resource-loading routines (AsdSDK Sys/File, game system/shared). The CPK TOC and CRILAYLA asset extraction tool already provide data access; native C99 runtime archive/decoder still to be implemented from original routines.
- Identify script VM, messages, tasks, map/dungeon exploration and battle modules from their own call graphs, filenames and table references. Decode existing BF, BAM, TBL, model and texture formats directly rather than inventing asset formats. File extensions are evidence of naming only until parsed.
- Identify rendering/input/audio/save/network 3DS dependencies. Keep original calculations/logic independent of host OS and provide explicit adapters for services. Do not pretend SVCs, GPU or SDK functions are already supported.

## Phase 4: verification and rebuild
- Unit-test each C99 function with inputs and outputs derived from the original routine; compare ARM build assembly and runtime behavior where possible. Behavioral equivalence is the first target. Bit-identical retail matching may require the original compiler and ABI, not identified here.
- Track original address, ARM/Thumb mode, bounds, evidence and tests per function. Keep untranslated original bytes referenced in the analysis ELF. Do not count unverified stubs as complete.
- Only after the application and data loaders are recovered, choose a real executable target and linking strategy. No Windows or 3DS runtime port is assumed at this phase.
