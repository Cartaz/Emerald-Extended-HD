#!/usr/bin/env python3
"""Deterministic controller replay to test an *actual* outdoor-to-indoor warp.

No ROM, save data or copyrighted assets. Requires the user's private BPEI ROM
when executed with the SDL research runner.
"""
from __future__ import annotations
import argparse
from pathlib import Path
from intro_input import events

def replay() -> list[tuple[int,int]]:
    out=events()
    for frame in range(8500,10000,42):
        out.extend(((frame,1),(frame+5,0)))
    return out

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--output",type=Path,required=True)
    args=p.parse_args()
    args.output.parent.mkdir(parents=True,exist_ok=True)
    args.output.write_text("".join(f"{f} {k}\n" for f,k in replay()),encoding="utf-8")
    print(f"Reproducible transition script saved ({len(replay())} input events)")

if __name__=="__main__":
    main()
