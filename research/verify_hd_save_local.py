#!/usr/bin/env python3
"""Original-first, local-only end-to-end test of HD Flash128+RTC saves.

Uses the authentic Z08 research save and its ordinary joypad boot script,
executes Pokémon Emerald's actual "SALVA" menu (including overwrite
confirmation), and independently reloads the resulting save in stock mGBA.
Creates no synthetic game data and never writes to any source ROM/save.
All artifacts are private and isolated. The saved slot is temporary.
"""
from __future__ import annotations

import argparse
from datetime import datetime
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from research.save_recovery import validate_flash
from research.run_private_exploration import read_rom

def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--hd-bin", type=Path, default=ROOT / "local-build/bin/SmeraldoHD_World_HD.exe")
    args = parser.parse_args()
    hd = args.hd_bin.resolve()
    rom = ROOT / "Pokemon - Versione Smeraldo.gba"
    seed = ROOT / "Salvataggi_privati/zone-seeds/Z08.sav"
    boot = ROOT / "Salvataggi_privati/zone-seeds/Z08.boot.txt"
    scout = ROOT / "local-build/bin/mgba_local_scout.exe"
    for name, path in (("HD runtime", hd), ("stock mGBA", scout),
                       ("BPEI ROM", rom), ("research seed", seed), ("authentic boot", boot)):
        if not path.is_file():
            parser.error(f"{name} not found: {path}")
    read_rom(rom)  # Existing BPEI SHA-1 verification; no ROM mutation.
    source = seed.read_bytes()
    validate_flash(source)
    digest = hashlib.sha256(source).hexdigest()
    # Every input below is a normal GBA joypad transition (bitmask), never
    # a memory edit, teleport, RNG override or direct save-file write.
    game_save_inputs = "\n".join([
        "850 8", "858 0",                    # START: open field menu
        "1000 128", "1007 0", "1025 128", "1032 0",
        "1050 128", "1057 0", "1075 128", "1082 0",
        "1100 128", "1107 0",               # Navigate to SALVA
        "1150 1", "1158 0",                 # A: select SALVA
        "1480 1", "1488 0",                 # A: yes, save?
        "1830 1", "1838 0",                 # A: confirm overwrite
    ]) + "\n"
    output = ROOT / "local-output" / "launcher"
    output.mkdir(parents=True, exist_ok=True)
    stamp = datetime.now().strftime("%Y%m%d-%H%M%S")
    report = output / f"save-e2e-{stamp}.json"
    with tempfile.TemporaryDirectory(prefix="emerald-save-e2e-", dir=output) as t:
        temporary = Path(t)
        slot = temporary / "private-session.sav"
        replay = temporary / "legitimate-menu-inputs.txt"
        shutil.copyfile(seed, slot)
        replay.write_text(boot.read_text(encoding="utf-8").rstrip() + "\n" +
                          game_save_inputs, encoding="utf-8")
        env = os.environ.copy()
        env["SDL_VIDEODRIVER"] = "dummy"
        env["SDL_AUDIODRIVER"] = "dummy"
        run = subprocess.run([
            str(hd), "--rom", str(rom), "--save-session", str(slot),
            "--script", str(replay), "--frames", "2200",
        ], cwd=ROOT, env=env, capture_output=True, timeout=120)
        log = run.stderr.decode("utf-8", "replace")
        if run.returncode or "HD_SAVE_SESSION persistent_original_mgba_api=1" not in log:
            raise RuntimeError(f"HD session failed ({run.returncode}): {log[-500:]}")
        raw = slot.read_bytes()
        if len(raw) != 131072 + 16:
            raise RuntimeError(f"Expected native Flash128+RTC, got {len(raw)} bytes")
        generation = validate_flash(raw[:131072])
        if hashlib.sha256(raw).hexdigest() == digest:
            raise RuntimeError("Actual game save did not persist")
        if hashlib.sha256(seed.read_bytes()).hexdigest() != digest:
            raise RuntimeError("Source research seed was modified")
        comparison = temporary / "stock-parity.json"
        parity = subprocess.run([
            sys.executable, str(ROOT / "research/local_sdl_parity.py"),
            "--hd-bin", str(hd), "--save", str(slot),
            "--script", str(boot), "--frame", "1600",
            "--expect-extended", "--report", str(comparison),
        ], cwd=ROOT, env=env, capture_output=True, timeout=120)
        if parity.returncode or not comparison.is_file():
            raise RuntimeError("Independent stock reload failed: " +
                               parity.stderr.decode("utf-8", "replace")[-500:])
        result = json.loads(comparison.read_text(encoding="utf-8"))
        if result.get("center_mismatches") != 0 or not result.get("camera_registered"):
            raise RuntimeError("Independent reload did not pass native center parity")
        if hashlib.sha256(seed.read_bytes()).hexdigest() != digest:
            raise RuntimeError("Source research seed changed after reload")
        conclusion = {
            "status": "PASS",
            "scope": "authentic in-game menu save, Flash128+RTC, independent mGBA stock reload",
            "hd_executable": hd.name,
            "flash_size": 131072,
            "rtc_suffix": 16,
            "complete_save_generations": len(generation["complete_generations"]),
            "native_center_pixels_compared": 38400,
            "native_center_mismatches": 0,
            "source_save_unchanged": True,
            "rom_sha1_authenticated": True,
            "test_save_discarded": True,
            "notes": "No live speaker/audio quality or offscreen 100% parity claim."
        }
    if report.exists():
        raise FileExistsError(report)
    report.write_text(json.dumps(conclusion, indent=2) + "\n", encoding="utf-8")
    print("SAVE_E2E_PASS authentic menu + full RTC + stock independent reload")
    print(f"LOCAL_REPORT {report}")
    return 0

if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, RuntimeError, ValueError, subprocess.TimeoutExpired) as exc:
        print(f"SAVE_E2E_FAIL {exc}", file=sys.stderr)
        raise SystemExit(1)
