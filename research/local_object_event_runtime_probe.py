#!/usr/bin/env python3
"""Independent original-mGBA RAM ObjectEvent witness, never touches game saves."""
from __future__ import annotations
import argparse
import json
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from research.run_private_exploration import read_rom


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--frames", type=int, required=True)
    ap.add_argument("--script", type=Path, required=True)
    ap.add_argument("--save", type=Path)
    ap.add_argument("--output", type=Path, required=True)
    args = ap.parse_args()
    if not 600 <= args.frames <= 120000:
        ap.error("Frame bound exceeded")
    if args.output.exists():
        ap.error("Refusing to overwrite earlier diagnostics")
    cmd = [str(ROOT/"local-build/bin/object_event_runtime_probe.exe"),
           "--frames", str(args.frames), "--script", str(args.script.resolve())]
    if args.save:
        cmd += ["--save", str(args.save.resolve())]
    p = subprocess.run(cmd, input=read_rom(ROOT/"Pokemon - Versione Smeraldo.gba"),
                       cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                       timeout=180, check=False)
    signals = [line for line in p.stdout.decode("utf-8","replace").splitlines()
               if line.startswith(("EVENT_PROBE ", "EVENT_RAM_BASE ", "EVENT_LIVE ", "EVENT_AMBIGUOUS ", "EVENT_CANDIDATE ", "SPRITE_SCAN ", "SPRITE_LIVE ", "SPRITE_POSITION ", "SPRITE_EVENT_FLAGS ", "SPRITE_PALETTE ", "SPRITE_VRAM ", "BG_REGISTER ", "BG_VRAM_TILE "))]
    info = dict(exit=p.returncode, frame=args.frames, source="read-only stock mGBA 0.10.5",
                result=signals, artifact="runtime object event RAM, NOT NPC rendering",
                save_attached=bool(args.save), source_rom_verified=True)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with args.output.open("x", encoding="utf-8") as file:
        json.dump(info, file, indent=2, ensure_ascii=False)
    print(json.dumps(info, ensure_ascii=False))
    raise SystemExit(p.returncode)

if __name__=="__main__":
    main()
