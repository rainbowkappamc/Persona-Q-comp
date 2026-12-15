#!/usr/bin/env python3
"""Generate the README widget from tracked original function entries, not LOC."""
import argparse
import csv
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
INVENTORY = ROOT / "config" / "functions.csv"
FIELDS = ("address", "mode", "subsystem", "name", "status", "source", "symbol", "test")
STATES = ("candidate", "reviewed", "partial", "host_tested", "parity")


def load_inventory():
    with INVENTORY.open(newline="", encoding="utf-8") as stream:
        reader = csv.DictReader(stream)
        if tuple(reader.fieldnames or ()) != FIELDS:
            raise ValueError("Unexpected inventory header")
        rows = list(reader)
    seen = set()
    for r in rows:
        addr = int(r["address"], 16)
        if addr in seen or r["mode"] not in ("arm", "thumb") or addr % (4 if r["mode"] == "arm" else 2):
            raise ValueError("Duplicate or invalid entry: " + r["address"])
        seen.add(addr)
        if r["status"] not in STATES or not r["name"] or not r["subsystem"]:
            raise ValueError("Invalid inventory row: " + r["address"])
        if r["status"] in ("partial", "host_tested", "parity"):
            for key in ("source", "test"):
                p = ROOT / r[key]
                if not r[key] or not p.is_file() or ROOT not in p.resolve().parents:
                    raise ValueError("Missing evidence: " + r["address"] + " " + key)
            if not r["symbol"] or not re.search(r"\b" + re.escape(r["symbol"]) + r"\s*\(", (ROOT / r["source"]).read_text(encoding="utf-8")):
                raise ValueError("Missing source symbol: " + r["address"])
    if not rows:
        raise ValueError("No tracked functions")
    # Overlay curated statuses onto the executable-wide candidate catalogue.
    curated = {int(r["address"], 16): r for r in rows}
    discovered = {}
    for path in sorted((ROOT / "config" / "discovery").glob("entries-*.csv")):
        with path.open(newline="", encoding="utf-8") as stream:
            for r in csv.DictReader(stream):
                addr = int(r["address"], 16)
                if addr in discovered:
                    raise ValueError("Duplicate discovery address: " + r["address"])
                if r["mode"] not in ("arm", "thumb") or r["disassembled"] not in ("0", "1"):
                    raise ValueError("Invalid discovery entry: " + r["address"])
                discovered[addr] = r
    if not discovered:
        raise ValueError("Missing executable-wide discovery catalogue")
    unresolved = 0
    for addr, r in discovered.items():
        if addr in curated:
            if r["mode"] != curated[addr]["mode"]:
                raise ValueError("Discovery mode conflicts with curated entry: " + r["address"])
            continue
        if r["disassembled"] != "1" or "mode_overlap" in r["evidence"].split("+"):
            unresolved += 1
            continue
        curated[addr] = dict(address=r["address"], mode=r["mode"],
                             subsystem="unclassified", name="sub_" + r["address"][2:],
                             status="candidate", source="", symbol="", test="")
    return list(curated.values()), len(discovered), unresolved


def render(rows, scanned, unresolved):
    counts = {state: 0 for state in STATES}
    for r in rows:
        counts[r["status"]] += 1
    total = len(rows)
    ported = counts["host_tested"] + counts["parity"]
    pct = ported * 100 / total
    parity_pct = counts["parity"] * 100 / total
    report = dict(scope="discovered_function_inventory", whole_game_total=None,
                  total=total, scanned_entries=scanned, unresolved_scan_entries=unresolved,
                  counts=counts, reconstructed=ported,
                  reconstructed_percent=round(pct, 2),
                  parity_percent=round(parity_pct, 2))
    svg = f'''<svg xmlns="http://www.w3.org/2000/svg" width="680" height="96" viewBox="0 0 680 96" role="img" aria-label="Discovered function reconstruction: {pct:.2f}%">
  <title>Discovered function reconstruction: {pct:.2f}%</title>
  <rect width="680" height="96" rx="8" fill="#20252d"/>
  <text x="16" y="21" fill="#e6edf3" font-family="Verdana,sans-serif" font-size="13">Discovered function inventory (not whole-game coverage)</text>
  <rect x="16" y="31" width="648" height="10" rx="4" fill="#454c56"/>
  <rect x="16" y="31" width="{648 * ported / total:.2f}" height="10" rx="4" fill="#2ea043"/>
  <text x="16" y="58" fill="#e6edf3" font-family="Verdana,sans-serif" font-size="14">{ported} / {total} reconstructed ({pct:.2f}%)</text>
  <text x="16" y="79" fill="#aab6c2" font-family="Verdana,sans-serif" font-size="12">{counts["parity"]} original ARM parity-tested ({parity_pct:.2f}%) | {counts["partial"]} partial | {counts["candidate"]} candidates</text>
</svg>
'''
    return report, svg


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Fail if committed generated files are stale")
    args = parser.parse_args()
    report, svg = render(*load_inventory())
    outputs = {ROOT / "docs/progress.svg": svg,
               ROOT / "docs/progress.json": json.dumps(report, indent=2) + "\n"}
    for path, content in outputs.items():
        if args.check:
            if not path.exists() or path.read_text(encoding="utf-8") != content:
                raise SystemExit("Stale " + str(path.relative_to(ROOT)) + "; run python tools/progress.py")
        else:
            with path.open("w", encoding="utf-8", newline="\n") as stream:
                stream.write(content)
    print(f'{report["reconstructed"]}/{report["total"]} tracked entries reconstructed ({report["reconstructed_percent"]:.2f}%)')


if __name__ == "__main__":
    main()
