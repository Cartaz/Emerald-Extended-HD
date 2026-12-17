#!/usr/bin/env python3
"""Original-core same-frame regression: verify extra-view NPCs with NO ROM edits.

Uses the player's verified Italian BPEI dump and an optional private research save.
Never commits, uploads, replaces, or exports ROM/save material. Source frames are
created privately in a temporary folder; only QA screenshots remain local.
"""
from __future__ import annotations
import argparse
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import uuid

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from research.run_private_exploration import read_rom
from research.intro_input import events as intro_events
from research.save_recovery import validate_flash
from research.zone_fieldwork_runner import parse_replay

SHA1_BPEI = "1692db322400c3141c5de2db38469913ceb1f4d4"
FRAME_SIZE_STOCK = 240 * 160 * 4
from research.viewport import HD_W,HD_H,CENTER,HD_SIZE
FRAME_SIZE_HD = HD_W * HD_H * 4


def run(scene: str, directory: Path, hd_bin: Path | None = None) -> dict:
    if scene not in ("albanova", "cuordilava"):
        raise ValueError("Unsupported scene")
    rom = read_rom(ROOT / "Pokemon - Versione Smeraldo.gba")
    if hashlib.sha1(rom).hexdigest() != SHA1_BPEI:
        raise ValueError("Wrong original Italian BPEI ROM")
    stock = ROOT / "local-build/bin/mgba_local_scout.exe"
    world = hd_bin.resolve() if hd_bin else ROOT / "local-build/bin/SmeraldoHD_World_HD.exe"
    if not stock.is_file() or not world.is_file():
        raise FileNotFoundError("Compile the local HD build and stock scout first")
    frame = 7000 if scene == "albanova" else 1700
    save = None
    if scene == "cuordilava":
        save = ROOT / "Salvataggi_privati/zone-seeds/Z08.sav"
        boot_file = ROOT / "Salvataggi_privati/zone-seeds/Z08.boot.txt"
        if not save.is_file() or not boot_file.is_file():
            raise FileNotFoundError("Authenticated local research Z08 save and boot replay needed")
        validate_flash(save.read_bytes(), min_generations=2)
        parse_replay(boot_file)
    else:
        boot_file = None
    run_name = (datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%SZ") +
                "-" + uuid.uuid4().hex[:8])
    directory = directory / run_name / scene
    directory.mkdir(parents=True, exist_ok=False)
    # Privately persist only this result's exact joypad timings, never copyrighted data.
    if boot_file is None:
        boot_file = directory / "intro-replay.txt"
        boot_file.write_text(
            "".join(f"{f} {mask}\n" for f, mask in intro_events()),
            encoding="ascii")
    env = {k: v for k, v in os.environ.items() if k.upper() in
           {"SYSTEMROOT", "WINDIR", "PATH", "TMP", "TEMP", "USERPROFILE",
            "LOCALAPPDATA", "APPDATA"}}
    env["SDL_VIDEODRIVER"] = "dummy"
    env["SDL_AUDIODRIVER"] = "dummy"
    with tempfile.TemporaryDirectory(prefix="emerald_npc_qa_", dir=ROOT/"_migration") as td:
        temp = Path(td)
        a_prefix = temp / "stock"
        b_prefix = temp / "hd"
        common = ["--frames", str(frame), "--script", str(boot_file.resolve())]
        if save:
            common.extend(("--save", str(save.resolve())))
        orig = subprocess.run(
            [str(stock), *common, "--shots", str(a_prefix), "--start-shots",
             str(frame), "--every", str(frame)],
            cwd=ROOT, input=rom, capture_output=True, env=env, timeout=180, check=False)
        exp = subprocess.run(
            [str(world), "--rom", str(ROOT / "Pokemon - Versione Smeraldo.gba"),
             *common, "--snapshot", str(b_prefix), "--snapshot-frame", str(frame)],
            cwd=ROOT, capture_output=True, env=env, timeout=180, check=False)
        originals = temp / f"stock_{frame:06d}.bgra"
        modified = temp / f"hd_{frame:06d}.rgba"
        if orig.returncode or exp.returncode or not originals.is_file() or not modified.is_file():
            raise RuntimeError("Independent stock/HD execution failed; no parity claim")
        src, dst = originals.read_bytes(), modified.read_bytes()
        if len(src) != FRAME_SIZE_STOCK or len(dst) != FRAME_SIZE_HD:
            raise ValueError("Wrong source screenshot dimensions")
        pixels = sum(
            src[((y * 240 + x) * 4):((y * 240 + x) * 4 + 3)] !=
            dst[(((y + CENTER[1]) * HD_W + x + CENTER[0]) * 4):(((y + CENTER[1]) * HD_W + x + CENTER[0]) * 4 + 3)]
            for y in range(160) for x in range(240))
        log = exp.stderr.decode("utf-8", "replace")
        snapshot = re.search(
            rf"world-snapshot:{frame} map=(-?\d+) extended=([01]) registered=([01]) "
            rf"ui_relocated=([01]) npcs_extra=(\d+) npc_pixels=(\d+)",
            log)
        if not snapshot:
            raise ValueError("HD NPC runtime evidence missing")
        map_idx, ext, reg, ui, extra, changed = [int(v) for v in snapshot.groups()]
        # This is a limited sample proof, NOT all-NPC or perimeter certification.
        passed = (pixels == 0 and ext == 1 and reg == 1 and ui == 0
                  and extra >= 1 and changed > 0)
        report = {
            "scene": scene, "frame": frame,
            "original_core_exit": orig.returncode,
            "hd_core_exit": exp.returncode,
            "original_rom_sha1": SHA1_BPEI,
            "map_index": map_idx,
            "center_rgb_pixels": 38400,
            "center_mismatches": pixels,
            "camera_registered": bool(reg),
            "hd_extended": bool(ext),
            "external_live_npcs": extra,
            "extra_npc_sprite_pixels": changed,
            "no_rom_or_save_modified": True,
            "physical_perimeters_certified": 0,
            "status": "PASS_SCOPED_ACTUAL_NPCS" if passed else "FAIL_UNVERIFIED"
        }
        if passed:
            Image.frombytes("RGBA", (240,160), src).save(directory / "originale.png")
            Image.frombytes("RGBA", HD_SIZE, dst).save(directory / "hd.png")
        (directory / "report.json").write_text(json.dumps(report, indent=2)+"\n",encoding="utf-8")
        return report


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--scene", choices=("albanova", "cuordilava"), required=True)
    p.add_argument("--hd-bin", type=Path, help="Alternative isolated HD executable for parallel testing")
    p.add_argument("--output", type=Path, default=ROOT / "local-output/hd-npc-qa")
    args = p.parse_args()
    result = run(args.scene,args.output,args.hd_bin)
    print(json.dumps(result,indent=2,ensure_ascii=False))
    return 0 if result["status"].startswith("PASS") else 1


if __name__ == "__main__":
    raise SystemExit(main())
