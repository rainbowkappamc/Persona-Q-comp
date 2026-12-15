# Startup and runtime pass 2 (USA)

Reference: original decompressed code SHA-256 `2c35a688f9f5df986105b5ca0a24756642fc0b72c05f778b907cfd01fb483140`. Addresses below are ARM unless marked Thumb. Names are analyst labels.

## Verified control flow

- `100000`: calls `100024` (BSS), `1011cc` (startup configuration), `33db58` (falls through `101ac4`/`101ae0` chain), `101240` (memory setup), `100d60` Thumb (relative constructors), `101198` (absolute constructors), `101220`, `101178`; tail branch to `101170` (SVC 3).
- `101240` supplies `0x02b00000`, `0x10000`, `0x100000` to `1012b0`. That routine queries memory, invokes `101884` and `1019bc`, clears 48 bytes through the pointer at `0x58a440+4`, writes base `0x08000000 + 0x110000` and size returned by `101874` minus `0x110000`, then invokes `104658`. Native memory service and allocator implementations remain unresolved.
- `101220` invokes `101b4c`, `101414(0)`, `101258(0)`, `101b08`. The thread creation path at `101be0` passes callback `102e38`, which waits on a handle and dispatches a virtual method. This is not established as the game main loop.
- `101178` calls `10138c` once, then repeats `101354` until its result is nonzero. `101354` calls eight routines and `10182c` (normalizes nonzero to 1). `101590` calls `1022ec`, `102208`, `10234c`, `1021b4` and returns 1. `102208` is a task-list dispatcher, calling `1034ac` for each task. This is a verified runtime loop, not proof of the gameplay frame loop.
- `10138c` registers multiple phase callbacks. `101eb8` checks low 16 bits of r1 for 1, initializes subsystems, allocates two 512 KiB resources via `104638`, and passes the original string `data.cpk` at `101f58` to `104684`. `102450` is another registered callback: on phase 1 it references `kernel/application.cpp` (string at `10250c`), allocates 2,506,752 bytes, sets callback `103eec`, invokes `104dc4` with the configuration, then `103c00(3)`. `103eec` dispatches on phase 1 or 2. These are strong application-entry anchors; the specific gameplay update function and original class names are still unconfirmed.

## Layout evidence

All addresses and offsets below come from loads/stores, not recovered C++ declarations. The task global block at `0x58a368` contains list heads at `+0`, `+0x0c`, `+0x18`, `+0x24`, a current-task slot at `+0x2c` and a traversal slot at `+0x30`. Task fields: flags `+0x1c` (bit 5 skip; low nibble 3 participates in removal), counter `+0x28`, 16-bit countdowns `+0x2c`/`+0x2e`, callback `+0x30`, next pointer `+0x3c`, removal argument `+0x4c`, signed countdown-like field `+0x54` (not translated), callback scratch `+0x58`, negated scratch `+0x5c`. Task minimum observed extent is 0x60 bytes, not a proven sizeof. Guest addresses are 32-bit; the Thumb bit in function pointers is preserved.

## C99 additions

`src/runtime/dispatch.c`: direct control-flow reconstruction of entry call order, one poll, counter increment, buffer setup, mode predicate, two countdown routines, task step and list traversal. Memory-layout arithmetic is a separate partial translation, not an allocator. Callback adapters deliberately do not emulate unspecified CPU registers or unresolved functions. Source remains in runtime until original compilation-unit boundaries are verified. `make test` runs the original startup tests and new runtime host tests with compiler warnings treated as errors. No native 3DS runtime or complete gameplay main has been built. Next: resolve callback registration and application update chain, then `104684` archive path and the allocator/service dependencies.

`make parity` additionally executes original ARM leaf instructions using a deliberately limited interpreter and compares guest memory writes and return values with compiled C99: 38 cases across counter tick, fixed buffer setup and the low-three-bit mode predicate pass. The test requires local extracted code and a POSIX host C compiler. Scheduler tests use synthetic callbacks, not original-console execution.
