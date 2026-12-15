# Progress measurement

The README widget merges the [executable-wide static inventory](../config/discovery) with curated status overrides in [config/functions.csv](../config/functions.csv), keyed by unique address and ARM/Thumb mode validation. New decoded scan entries default to candidate; unresolved scan entries are excluded unless manually curated. Curated entries outside the scan can extend the denominator as new functions are discovered. Current scan has 19,540 candidates, 19,476 decoded entries and 64 unresolved. This is provisional discovered-inventory coverage, not a confirmed complete function count.

| Status | Meaning | Counts as reconstructed |
|---|---|---|
| candidate | Discovered entry, boundaries or identity not reviewed | No |
| reviewed | Original routine/control-flow evidence reviewed or traced | No |
| partial | Some logic recovered, unresolved behavior or boundaries | No |
| host_tested | Original-address-backed C99 behavior implemented and host tested | Yes |
| parity | Tested against original machine instructions for documented cases | Yes |

Reconstruction = (host_tested + parity) / eligible unique entries. Original ARM parity is reported separately. Do not mark custom adapters, partial logic or guesses as reconstructed. A decoded instruction is not proof of a function boundary. This metric is not matching, byte coverage or gameplay readiness.

## Updating

1. Inspect the full candidate CSV shards and the [scan analysis](function-analysis.md). Add or update an address row in config/functions.csv with mode, source symbol, evidence and status. Do not duplicate an existing override.
2. Run `python tools/progress.py` and `python tools/progress.py --check`. Commit inventory and generated outputs together; GitHub Actions also refreshes the widget after changes.
3. Run `make test` and, with the original extracted reference, `make parity` as relevant. Record actual platform execution separately.
4. Refine the scan and resolve false positives using original instructions, Ghidra and call graphs. A complete function count remains unverified.
