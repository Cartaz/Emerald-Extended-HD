#!/usr/bin/env python3
"""Read-only source verification and safe Flash128 copy of a 64KiB Gen III save.

A single valid latest generation is sufficient to TRY an original-game boot.
It is not a guarantee of complete game progress or perfect recoverability.
Original source is never overwritten. Outputs stay outside version control.
"""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from research.save_preflight import inspect_sav
from research.save_recovery import validate_flash

ROOT = Path(__file__).resolve().parents[1]


def prepare(source: Path, out: Path) -> dict:
    raw = source.read_bytes()
    if len(raw) not in (65536, 131072):
        raise ValueError("Expected Gen III Flash64 or Flash128 save")
    audit = inspect_sav(raw)
    if not audit["complete_latest_generation"] or audit["valid_sector_count"] < 14:
        raise ValueError("No complete valid latest Gen III save generation")
    converted = raw + b"\xff" * (131072 - len(raw))
    checked = validate_flash(converted)
    if len(checked["complete_generations"]) < 1:
        raise ValueError("Canonical Flash128 copy failed validation")
    out.parent.mkdir(parents=True, exist_ok=True)
    digest = hashlib.sha256(converted).hexdigest()
    if out.exists():
        if hashlib.sha256(out.read_bytes()).hexdigest() != digest:
            raise FileExistsError("Different user save copy exists; never overwrite")
    else:
        with out.open("xb") as f:
            f.write(converted)
    report = dict(source_sha256=hashlib.sha256(raw).hexdigest(),
                  validated_copy_sha256=digest,
                  original_length=len(raw),
                  converted_length=len(converted),
                  valid_gen_iii_sectors=audit["valid_sector_count"],
                  latest_generation=audit.get("complete_generation_counter"),
                  original_preserved=True,
                  gameplay_boot_confirmed=False,
                  note="The extra erased Flash sectors are a copy-only compatibility padding. In-game progress unverified.")
    meta = out.with_suffix(".validation.json")
    if not meta.exists():
        with meta.open("x", encoding="utf-8") as f:
            json.dump(report, f, indent=2)
    return report


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--input", type=Path, default=ROOT / "Pokemon - Versione Smeraldo.sav")
    p.add_argument("--output", type=Path, default=ROOT / "Salvataggi_privati/recuperati/user_complete_flash128.sav")
    a = p.parse_args()
    print(json.dumps(prepare(a.input, a.output), indent=2))


if __name__ == "__main__":
    main()
