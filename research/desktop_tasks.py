#!/usr/bin/env python3
"""Local desktop-hub workflows. No shell, no CI, no changes to the ROM/save.

This is an orchestrator, not a second map auditor: each stage invokes the
existing authoritative project tool and preserves its exact result in a
separate output directory. No STATIC_ONLY result is called a field visit.
"""
from __future__ import annotations

import argparse
from datetime import datetime
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
EXPECTED_ROM = "1692db322400c3141c5de2db38469913ceb1f4d4"
ROM = ROOT / "Pokemon - Versione Smeraldo.gba"
COMPILER = Path(r"C:\msys64\mingw64\bin\gcc.exe")


def verified_rom() -> None:
    if not ROM.is_file():
        raise RuntimeError("Dump BPEI originale assente")
    with ROM.open("rb") as stream:
        digest = hashlib.file_digest(stream, "sha1").hexdigest()
    if digest != EXPECTED_ROM:
        raise RuntimeError("La ROM non corrisponde alla BPEI verificata: audit interrotto")


def hoenn_audit() -> int:
    verified_rom()
    if not COMPILER.is_file():
        raise RuntimeError("Compilatore MinGW64 assente")
    root = ROOT / "local-output" / "hoenn_518_runs"
    root.mkdir(parents=True, exist_ok=True)
    stamp = datetime.now().strftime("%Y%m%d_%H%M%S")
    target = root / stamp
    for suffix in range(100):
        target = root / (stamp if suffix == 0 else f"{stamp}_{suffix:02d}")
        try:
            target.mkdir()
        except FileExistsError:
            continue
        break
    else:
        raise RuntimeError("Nessuna directory isolata disponibile")
    python = sys.executable
    stages = (
        ("fieldmap", [python, "research/fieldmap_518_reference_audit.py",
                      "--rom", str(ROM), "--out", str(target)]),
        ("native", [python, "research/compare_native.py",
                    "--rom", str(ROM), "--compiler", str(COMPILER),
                    "--output", str(target / "native_parity_518.json")]),
        ("archive", [python, "research/local_hoenn_518_control.py",
                     "--pixel-check", "--out", str(target)]),
        ("zoneplans", [python, "research/local_hoenn_zone_static_plans.py",
                       "--out", str(target / "zone-plans")]),
        ("tests", [python, "-m", "unittest", "discover", "-s", "tests"]),
    )
    print(f"Audit Hoenn locale: output isolato {target}", flush=True)
    for index, (label, command) in enumerate(stages, 1):
        print(f"[{index}/{len(stages)}] {label}", flush=True)
        with (target / f"stage_{label}.log").open("wb") as log:
            completed = subprocess.run(command, cwd=ROOT, stdout=log,
                                       stderr=subprocess.STDOUT,
                                       env=os.environ.copy(), check=False)
        if completed.returncode:
            print(f"FAIL {label}: exit {completed.returncode}. "
                  f"Controllare {target / ('stage_' + label + '.log')}", flush=True)
            return completed.returncode or 1
        print(f"PASS {label}", flush=True)
    dashboard = target / "hoenn_518_dashboard.html"
    if dashboard.is_file():
        # This dashboard is a self-contained HTML snapshot, with no external assets.
        latest = ROOT / "local-output" / "hoenn_518_dashboard.html"
        pending = latest.with_name("hoenn_518_dashboard.pending.html")
        shutil.copyfile(dashboard, pending)
        pending.replace(latest)
        print(f"Dashboard corrente: {latest}", flush=True)
    print("AUDIT_STATIC_PASS: 518 mappe inventariate. "
          "NON significa 518 perimetri verificati in gioco.", flush=True)
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("task", choices=["hoenn-audit"])
    args = parser.parse_args()
    try:
        if args.task == "hoenn-audit":
            return hoenn_audit()
    except (OSError, ValueError, RuntimeError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr, flush=True)
        return 2
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
