#!/usr/bin/env python3
"""Read-only native stock mGBA frame capture at an exact original replay frame.

Private diagnostic output only; not evidence of a perimeter or an HD extension.
"""
from __future__ import annotations
import argparse
from pathlib import Path
import subprocess
import sys
import tempfile
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from research.run_private_exploration import read_rom
from research.zone_fieldwork_runner import parse_replay


def capture(script: Path, frame: int, output: Path) -> Path:
    if frame < 1 or frame > 120000:
        raise ValueError("frame outside safe bound")
    if output.exists():
        raise FileExistsError("Refusing to overwrite an existing diagnostic screenshot")
    events = parse_replay(script)
    if events and events[-1][0] > frame:
        raise ValueError("Replay has events beyond target frame")
    output.parent.mkdir(parents=True, exist_ok=True)
    scout = ROOT / "local-build/bin/mgba_local_scout.exe"
    with tempfile.TemporaryDirectory(prefix="stock_", dir=ROOT / "_migration") as temp:
        prefix = Path(temp) / "native"
        proc = subprocess.run(
            [str(scout), "--frames", str(frame), "--script", str(script.resolve()),
             "--shots", str(prefix), "--start-shots", str(frame), "--every", str(frame)],
            cwd=ROOT, input=read_rom(ROOT / "Pokemon - Versione Smeraldo.gba"),
            stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=180, check=False)
        if proc.returncode:
            raise RuntimeError("Stock emulator returned nonzero")
        raw = Path(str(prefix) + f"_{frame:06d}.bgra")
        data = raw.read_bytes()
        if len(data) != 240 * 160 * 4:
            raise ValueError("Stock framebuffer has wrong dimensions")
        Image.frombytes("RGBA", (240, 160), data).resize(
            (960, 640), Image.Resampling.NEAREST).save(output)
    return output


def main():
    a = argparse.ArgumentParser()
    a.add_argument("--script", type=Path, required=True)
    a.add_argument("--frame", type=int, required=True)
    a.add_argument("--out", type=Path, required=True)
    args = a.parse_args()
    print("STOCK_FRAME_SAVED", capture(args.script, args.frame, args.out))


if __name__ == "__main__":
    main()
