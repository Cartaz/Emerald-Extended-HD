#!/usr/bin/env python3
"""Verify private BPEI original-vs-HD central framebuffer at one exact frame.

Both mGBA 0.10.5 cores independently replay the same input from reset.
No save is created or modified; the raw snapshots live in a private temp dir.
This proves CENTER pixel parity only, not the authenticity of offscreen pixels.
"""
from __future__ import annotations
import argparse
import hashlib
import json
import os
import re
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from research.run_private_exploration import read_rom

ORIG_W, ORIG_H, HD_W, HD_H = 240, 160, 960, 640

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--frame", type=int, default=420)
    parser.add_argument("--script", type=Path)
    parser.add_argument("--report", type=Path, help="Unique local-only report path (no overwrite)")
    parser.add_argument("--expect-black-periphery", action="store_true")
    parser.add_argument("--expect-extended", action="store_true")
    args = parser.parse_args()
    if args.frame < 1 or args.frame > 100_000:
        parser.error("frame must be between 1 and 100000")
    if args.script and not args.script.is_file():
        parser.error("replay file missing")
    rom = read_rom(ROOT / "Pokemon - Versione Smeraldo.gba")
    exe = ROOT / "local-build" / "bin"
    scout, world = exe / "mgba_local_scout.exe", exe / "SmeraldoHD_World.exe"
    if not scout.is_file() or not world.is_file():
        raise SystemExit("Local binaries missing. Rebuild first.")
    env = os.environ.copy()
    env["SDL_VIDEODRIVER"] = "dummy"
    env["SDL_AUDIODRIVER"] = "dummy"
    report_path = args.report or (ROOT / "_migration" / f"windows-hd-stock-parity-frame-{args.frame:06d}.json")
    if args.report and report_path.exists():
        raise SystemExit("Refusing to overwrite an existing per-run parity report")
    with tempfile.TemporaryDirectory(prefix="emerald_parity_",dir=ROOT / "_migration") as td:
        td = Path(td)
        common = ["--frames", str(args.frame)]
        if args.script:
            common += ["--script", str(args.script.resolve())]
        stock_prefix, hd_prefix = td / "original", td / "hd"
        a = subprocess.run(
            [str(scout), *common, "--shots", str(stock_prefix),
             "--start-shots", str(args.frame), "--every", str(args.frame)],
            input=rom, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            cwd=ROOT, env=env, timeout=120, check=False,
        )
        b = subprocess.run(
            [str(world), "--rom", str(ROOT / "Pokemon - Versione Smeraldo.gba"),
             *common, "--snapshot", str(hd_prefix),
             "--snapshot-frame", str(args.frame)],
            stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            cwd=ROOT, env=env, timeout=120, check=False,
        )
        original = td / f"original_{args.frame:06d}.bgra"
        hd = td / f"hd_{args.frame:06d}.rgba"
        report = dict(frame=args.frame, replay=str(args.script) if args.script else None,
                      stock_exit=a.returncode, hd_exit=b.returncode,
                      original_capture=original.is_file(), hd_capture=hd.is_file(),
                      same_rgb=False, center_mismatches=None,
                      stock_tail=a.stderr.decode("utf-8","replace").splitlines()[-3:],
                      hd_tail=b.stderr.decode("utf-8","replace").splitlines()[-4:])
        snapshot_match = re.search(
            rf"world-snapshot:{args.frame} map=(-?\d+) extended=([01]) registered=([01])",
            b.stderr.decode("utf-8", "replace"),
        )
        report["active_map_index"] = int(snapshot_match.group(1)) if snapshot_match else None
        report["extension_active"] = bool(int(snapshot_match.group(2))) if snapshot_match else None
        report["camera_registered"] = bool(int(snapshot_match.group(3))) if snapshot_match else None
        report["expected_extension_active"] = args.expect_extended
        if a.returncode == 0 and b.returncode == 0 and original.is_file() and hd.is_file():
            src, dst = original.read_bytes(), hd.read_bytes()
            report["original_size"]=len(src)
            report["hd_size"]=len(dst)
            if len(src)==ORIG_W*ORIG_H*4 and len(dst)==HD_W*HD_H*4:
                mid = bytearray()
                for y in range(ORIG_H):
                    offset = ((y+(HD_H-ORIG_H)//2)*HD_W+(HD_W-ORIG_W)//2)*4
                    mid.extend(dst[offset:offset+ORIG_W*4])
                mismatch = sum(
                    1 for i in range(0,len(src),4)
                    if src[i:i+3]!=mid[i:i+3]
                )
                report["center_mismatches"]=mismatch
                report["same_rgb"] = (mismatch==0)
                report["stock_rgb_sha256"] = hashlib.sha256(
                    b"".join(src[i:i+3] for i in range(0,len(src),4))
                ).hexdigest()
                report["hd_center_rgb_sha256"] = hashlib.sha256(
                    b"".join(mid[i:i+3] for i in range(0,len(mid),4))
                ).hexdigest()
                report["center_pixels"]=ORIG_W*ORIG_H
                left, top = (HD_W-ORIG_W)//2, (HD_H-ORIG_H)//2
                nonblack = 0
                for y in range(HD_H):
                    for x in range(HD_W):
                        if top <= y < top+ORIG_H and left <= x < left+ORIG_W:
                            continue
                        offset = (y*HD_W+x)*4
                        if any(dst[offset:offset+3]):
                            nonblack+=1
                report["offscreen_nonblack_pixels"] = nonblack
                report["offscreen_pixels"] = HD_W*HD_H-ORIG_W*ORIG_H
                report["expected_black_periphery"] = args.expect_black_periphery
        report_path.parent.mkdir(parents=True, exist_ok=True)
        report_path.write_text(json.dumps(report,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
        print(json.dumps(report,ensure_ascii=False))
        return 0 if (report["same_rgb"] and
                     (not args.expect_black_periphery or
                      report.get("offscreen_nonblack_pixels") == 0) and
                     (not args.expect_extended or report.get("extension_active") is True)) else 1

if __name__ == "__main__":
    raise SystemExit(main())
