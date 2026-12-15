# Persona-Q-comp session handoff

Read README.md, docs/plan.md, docs/progress.md, docs/runtime-trace.md and platform/3ds/docs/texture-decoder.md before modifying the project.

- C99 first; reconstruct original ARM/Thumb functions from the supplied USA dump and evidence. Use original native asset formats and layouts. Label custom adapters, partial translations and unverified guesses accurately.
- Original game title ID 0004000000123400; custom builds use 000400000F7A9D00. No original game binaries/assets or toolchain binaries in Git.
- Root build.bat builds the current 3DS demonstration from a decrypted CCI/3DS/CIA in baserom/ (or --rom). Outputs live in exports/3ds/. CIA is self-contained; 3DSX needs adjacent pq_boot.assets. Preserve existing build behavior and paths.
- Use config/discovery/entries-*.csv for the executable-wide candidate list; keep reviewed function addresses, mode, evidence, source symbol, and verification status in config/functions.csv. Run python tools/progress.py and commit the generated SVG/JSON after changes. Do not count provisional or custom code as completed original functions. The current percentage is discovered-inventory coverage only.
- Next priority: original callback/application dispatch, then original resource and GPU presentation paths (see roadmap). The current demo is not the complete game; the user's local screen fix is not in this repository.
- Keep scope limited to the requested changes. Report actual tests and blockers; never claim emulator/hardware execution without performing it.
