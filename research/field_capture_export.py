#!/usr/bin/env python3
"""Export original+HD PNGs from the SAME emulated SDL frame.

The normal (240x160) frame is the authentic unmodified mGBA framebuffer
composited in the center of the HD frame, NOT an independently re-run
emulator. This establishes same-instant capture; independent stock-mGBA
pixel parity requires a separate state-aligned replay. All maps are
IN_PROGRESS until tile-by-tile perimeter and the 2nd baseline are verified.

A CSV with columns frame,step,x,y,command,verified_move,kind can mark
real tile steps. Never infer a step merely from advancing 8/16 frames.
"""
import argparse
import csv
import hashlib
import json
from pathlib import Path
from PIL import Image

import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from research.viewport import HD_W as W,HD_H as H,CENTER
LEFT,TOP=CENTER

def export(raw:bytes, root:Path, number:int, *,
           step=None, x=None,y=None,command="",verified_move=False,kind="ricognizione"):
    if len(raw)!=W*H*4:
        raise ValueError(f"expected {W}x{H} RGBA8888")
    if kind=="passo" and (step is None or x is None or y is None or not verified_move):
        raise ValueError("cannot label unverified frame as tile step")
    hi=Image.frombytes("RGBA",(W,H),raw)
    lo=hi.crop((LEFT,TOP,LEFT+240,TOP+160))
    base = f"step_{int(step):05d}" if kind=="passo" else f"frame_{number:06d}"
    prefix=root if kind=="passo" else root/"ricognizione_iniziale"
    for d,im in (("hd",hi),("originale",lo)):
        dst=prefix/d
        dst.mkdir(parents=True,exist_ok=True)
        im.save(dst/f"{base}.png",optimize=True)
    original_hash=hashlib.sha256(lo.tobytes()).hexdigest()
    return {"frame":number,"kind":kind,"step":step,"x":x,"y":y,
            "command":command,"movement_verified":verified_move,
            "original_source":"HD_center_live_mGBA_240x160",
            "independent_stock_parity":"NOT_TESTED",
            "center_rgba_sha256":original_hash,
            "hd_rgba_sha256":hashlib.sha256(raw).hexdigest()}

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--source-dir",type=Path,required=True)
    ap.add_argument("--area-dir",type=Path,required=True)
    ap.add_argument("--events",type=Path,required=True,
                    help="CSV columns frame,step,x,y,command,verified_move,kind")
    args=ap.parse_args()
    records=[]
    with args.events.open(newline="",encoding="utf-8") as fd:
        for row in csv.DictReader(fd):
            frame=int(row["frame"])
            kind=row.get("kind","ricognizione")
            verified=row.get("verified_move","0")=="1"
            to_int=lambda name: int(row[name]) if row.get(name,"").strip() else None
            raw=(args.source_dir/f"frame_{frame:06d}.rgba").read_bytes()
            records.append(export(raw,args.area_dir,frame,step=to_int("step"),
                                  x=to_int("x"),y=to_int("y"),
                                  command=row.get("command",""),
                                  verified_move=verified,kind=kind))
    args.area_dir.mkdir(parents=True,exist_ok=True)
    (args.area_dir/"tracciato_catture.json").write_text(
        json.dumps(records,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
    return 0
if __name__=="__main__":
    raise SystemExit(main())
