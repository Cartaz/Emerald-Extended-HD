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
from research.save_recovery import validate_mgba_savedata

from research.viewport import GBA_W as ORIG_W,GBA_H as ORIG_H,HD_W,HD_H,SCENE_SCALE

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--frame", type=int, default=420)
    parser.add_argument("--hd-bin", type=Path, help="Alternative executable for isolated local HD build QA")
    parser.add_argument("--script", type=Path)
    parser.add_argument("--save", type=Path, help="Verified Flash128 seed; loaded independently by both mGBA cores")
    parser.add_argument("--archive-pair-dir", type=Path, help="Write a local-only stock/HD PNG pair after strict center parity")
    parser.add_argument("--report", type=Path, help="Unique local-only report path (no overwrite)")
    parser.add_argument("--expect-black-periphery", action="store_true")
    parser.add_argument("--expect-fullscreen-original", action="store_true",
                        help="Verify every logical HD pixel against the exact nearest-neighbor stock frame")
    parser.add_argument("--expect-extended", action="store_true")
    parser.add_argument("--expect-ui-bottom", action="store_true", help="Validate the original dialogue's lossless relocation to the bottom")
    parser.add_argument("--classic-ui", action="store_true", help="Test pure stock 240x160 center parity without HD UI repositioning")
    args = parser.parse_args()
    if args.expect_fullscreen_original and (args.expect_extended or args.expect_ui_bottom or args.expect_black_periphery):
        parser.error("Full original scene cannot also require extended geography, moved UI or black periphery")
    if args.frame < 1 or args.frame > 100_000:
        parser.error("frame must be between 1 and 100000")
    if args.script and not args.script.is_file():
        parser.error("replay file missing")
    if args.save:
        # Preserve the authentic RTC footer in both independent mGBA cores.
        validate_mgba_savedata(args.save.read_bytes())
    if args.archive_pair_dir and args.archive_pair_dir.exists():
        parser.error("Refusing to overwrite or merge an existing pair directory")
    rom = read_rom(ROOT / "Pokemon - Versione Smeraldo.gba")
    exe = ROOT / "local-build" / "bin"
    scout, world = exe / "mgba_local_scout.exe", (args.hd_bin.resolve() if args.hd_bin else exe / "SmeraldoHD_World_HD.exe")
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
        if args.save:
            common += ["--save", str(args.save.resolve())]
        stock_prefix, hd_prefix = td / "original", td / "hd"
        a = subprocess.run(
            [str(scout), *common, "--shots", str(stock_prefix),
             "--start-shots", str(args.frame), "--every", str(args.frame)],
            input=rom, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            cwd=ROOT, env=env, timeout=120, check=False,
        )
        b = subprocess.run(
            [str(world), "--rom", str(ROOT / "Pokemon - Versione Smeraldo.gba"),
             *(["--classic-ui"] if args.classic_ui else []),
             *common, "--snapshot", str(hd_prefix),
             "--snapshot-frame", str(args.frame)],
            stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            cwd=ROOT, env=env, timeout=120, check=False,
        )
        original = td / f"original_{args.frame:06d}.bgra"
        hd = td / f"hd_{args.frame:06d}.rgba"
        report = dict(frame=args.frame, hd_executable=world.name, replay=str(args.script) if args.script else None,
                      stock_exit=a.returncode, hd_exit=b.returncode,
                      original_capture=original.is_file(), hd_capture=hd.is_file(),
                      same_rgb=False, center_mismatches=None,
                      stock_tail=a.stderr.decode("utf-8","replace").splitlines()[-3:],
                      hd_tail=b.stderr.decode("utf-8","replace").splitlines()[-4:])
        snapshot_match = re.search(
            rf"world-snapshot:{args.frame} map=(-?\d+) extended=([01]) registered=([01])(?: ui_relocated=([01]))?",
            b.stderr.decode("utf-8", "replace"),
        )
        report["active_map_index"] = int(snapshot_match.group(1)) if snapshot_match else None
        report["extension_active"] = bool(int(snapshot_match.group(2))) if snapshot_match else None
        report["camera_registered"] = bool(int(snapshot_match.group(3))) if snapshot_match else None
        report["ui_relocated"] = bool(int(snapshot_match.group(4))) if snapshot_match and snapshot_match.group(4) else False
        report["expected_ui_relocated"] = args.expect_ui_bottom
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
                # When HD presentation lifts a genuine dialogue, only the
                # original 114-row world portion can remain byte-identical.
                # Its original bottom UI pixels must appear losslessly at the
                # bottom of the logical HD image, not duplicated in the center.
                top_end=114*ORIG_W*4
                top_diff=sum(1 for i in range(0,top_end,4)
                             if src[i:i+3]!=mid[i:i+3])
                bottom_diff=0
                for sy in range(114,ORIG_H):
                    dest_y=HD_H-(ORIG_H-114)+(sy-114)
                    for x in range(ORIG_W):
                        si=(sy*ORIG_W+x)*4
                        di=(dest_y*HD_W+(HD_W-ORIG_W)//2+x)*4
                        if src[si:si+3]!=dst[di:di+3]:
                            bottom_diff+=1
                report["non_ui_center_mismatches"]=top_diff
                report["native_dialogue_bottom_mismatches"]=bottom_diff
                report["top_native_pixels"]=114*ORIG_W
                report["dialogue_bottom_pixels"]=(ORIG_H-114)*ORIG_W
                # The old dialogue must not remain duplicated at the
                # former GBA-window position in the center of the HD map.
                samples=(12,60,120,180,220)
                old_border_matches=sum(
                    src[(sy*ORIG_W+x)*4:(sy*ORIG_W+x)*4+3]
                    == mid[(sy*ORIG_W+x)*4:(sy*ORIG_W+x)*4+3]
                    for sy in (115,155) for x in samples
                )
                report["old_dialogue_border_samples_still_visible"]=old_border_matches
                report["ui_bottom_parity"]=(
                    report["ui_relocated"] is True
                    and top_diff==0 and bottom_diff==0
                    and old_border_matches<=2)
                report["stock_rgb_sha256"] = hashlib.sha256(
                    b"".join(src[i:i+3] for i in range(0,len(src),4))
                ).hexdigest()
                report["hd_center_rgb_sha256"] = hashlib.sha256(
                    b"".join(mid[i:i+3] for i in range(0,len(mid),4))
                ).hexdigest()
                report["center_pixels"]=ORIG_W*ORIG_H
                if args.expect_fullscreen_original:
                    full_diff=0
                    for y in range(HD_H):
                        src_y=(y//SCENE_SCALE)*ORIG_W*4
                        dst_y=y*HD_W*4
                        for x in range(HD_W):
                            a=src_y+(x//SCENE_SCALE)*4
                            b=dst_y+x*4
                            if src[a:a+3]!=dst[b:b+3]:
                                full_diff+=1
                    report["fullscreen_original_mismatches"]=full_diff
                    report["fullscreen_original_pixels"]=HD_W*HD_H
                report["expected_fullscreen_original"]=args.expect_fullscreen_original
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
                if args.expect_fullscreen_original:
                    # A magnified 240x160 image is not identical to the
                    # old 240x160 center crop. Suppress meaningless fields;
                    # the exact full-viewport check is the authority.
                    report["center_mismatches"]=None
                    report["same_rgb"]=None
                    report["native_comparison_mode"]="exact_fullscreen_integer"
                else:
                    report["native_comparison_mode"]="native_center_or_relocated_ui"
        if args.save:
            report["save_sha256"] = hashlib.sha256(args.save.read_bytes()).hexdigest()
        frame_ok = (
            report.get("fullscreen_original_mismatches")==0
            if args.expect_fullscreen_original
            else (report["ui_bottom_parity"] if args.expect_ui_bottom
                  else report["same_rgb"])
        ) if report.get("center_pixels") else False
        if (args.archive_pair_dir and frame_ok
                and (not args.expect_black_periphery or report.get("offscreen_nonblack_pixels") == 0)
                and (not args.expect_extended or report.get("extension_active") is True)):
            # Two independent original/HD mGBA framebuffers, same exact frame.
            # Images stay local, never automatically uploaded or committed.
            from PIL import Image
            pair = args.archive_pair_dir
            pair.mkdir(parents=True, exist_ok=False)
            original_png, hd_png = pair / "originale.png", pair / "hd.png"
            Image.frombytes("RGBA", (ORIG_W, ORIG_H), src).save(original_png)
            Image.frombytes("RGBA", (HD_W, HD_H), dst).save(hd_png)
            report["archive_pair"] = {
                "original_sha256": hashlib.sha256(original_png.read_bytes()).hexdigest(),
                "hd_sha256": hashlib.sha256(hd_png.read_bytes()).hexdigest(),
                "folder": str(pair),
                "is_physical_perimeter": False
            }
        report_path.parent.mkdir(parents=True, exist_ok=True)
        report_path.write_text(json.dumps(report,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
        print(json.dumps(report,ensure_ascii=False))
        return 0 if (frame_ok and
                     (not args.expect_black_periphery or
                      report.get("offscreen_nonblack_pixels") == 0) and
                     (not args.expect_extended or report.get("extension_active") is True)) else 1

if __name__ == "__main__":
    raise SystemExit(main())
