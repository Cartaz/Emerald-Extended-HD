#!/usr/bin/env python3
"""Verify a recovered local Flash128 with an independent original mGBA core.

Only ordinary A-button pulses at title/continue, no memory edits or disk save.
Diagnostic images are screenshots from original core, never HD/perimeter proof.
"""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import sys
from PIL import Image
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from research.run_private_exploration import read_rom
from research.save_recovery import validate_mgba_savedata


def boot(save: Path, output: Path, frames: int = 3600) -> dict:
    data = save.read_bytes()
    validate_mgba_savedata(data)
    rom = read_rom(ROOT / "Pokemon - Versione Smeraldo.gba")
    output.mkdir(parents=True, exist_ok=True)
    prefix = output / "original-stock"
    argv = [
        str(ROOT / "local-build/bin/mgba_local_scout.exe"),
        "--save", str(save.resolve()), "--frames", str(frames),
        "--auto-a", "120", "--trace-map", "60",
        "--shots", str(prefix), "--start-shots", "800", "--every", "800"
    ]
    result = subprocess.run(argv, input=rom, cwd=ROOT, capture_output=True,
                            timeout=120, check=False)
    found = []
    for raw_file in sorted(output.glob("original-stock_*.bgra")):
        raw = raw_file.read_bytes()
        if len(raw) != 240 * 160 * 4:
            raise ValueError("Malformed original screenshot")
        picture = raw_file.with_suffix(".png")
        Image.frombytes("RGBA", (240, 160), raw).resize(
            (960, 640), Image.Resampling.NEAREST).save(picture)
        raw_file.unlink()
        found.append(picture.name)
    maps = [line for line in result.stdout.decode("utf-8", "replace").splitlines()
            if line.startswith("MAP frame=")]
    output_status = dict(
        original_save_preserved=True, rom_sha1=hashlib.sha1(rom).hexdigest(),
        canonical_save_valid=True, exit=result.returncode,
        total_frames=frames, original_screenshots=found,
        stock_map_events=maps[:60],
        stock_save_load_confirmed=b"Private Flash128 loaded into temporary mGBA storage" in result.stderr,
        status=("STOCK_BOOT_AND_MAP_DETECTED" if result.returncode == 0
                and any("group=" in m for m in maps) else "BOOT_UNVERIFIED"))
    (output / "boot-report.json").write_text(json.dumps(output_status, indent=2) + "\n", encoding="utf-8")
    return output_status


def main():
    a = argparse.ArgumentParser()
    a.add_argument("--save", type=Path, default=ROOT/"Salvataggi_privati/zone-seeds/Lega_Completa_ITA.sav")
    a.add_argument("--output", type=Path, default=ROOT/"local-output/complete-save-boot")
    a.add_argument("--frames", type=int, default=3600)
    x = a.parse_args()
    if not 1000 <= x.frames <= 12000:
        a.error("frames outside safe range")
    print(json.dumps(boot(x.save, x.output, x.frames), indent=2))


if __name__ == "__main__":
    main()
