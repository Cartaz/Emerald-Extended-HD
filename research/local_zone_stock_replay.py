#!/usr/bin/env python3
"""Reconstruct stock-mGBA input from a normal gameplay boot and read-only zone log.

Joypad events only; never edits emulated memory or manufactures movement.
A replay comparison proves rendered RGB parity only at the requested frame,
not that the game's whole physical perimeter has been visited.
"""
from __future__ import annotations
import argparse
import csv
import json
from pathlib import Path
import re

MASK_PATTERN=re.compile(r"^mask=(0|[1-9][0-9]*)$")


def read_boot(path:Path)->list[tuple[int,int]]:
    result=[];last=-1
    with path.open(encoding="ascii") as f:
        for line_number,line in enumerate(f,1):
            if not line.strip() or line.lstrip().startswith("#"):continue
            fields=line.split()
            if len(fields)!=2:
                raise ValueError(f"Malformed original input at line {line_number}")
            frame,mask=map(int,fields)
            if frame<=last or frame<1 or not 0<=mask<=1023:
                raise ValueError("Original boot replay must contain increasing frames and valid masks")
            result.append((frame,mask));last=frame
    return result


def merge(boot:list[tuple[int,int]], rows:list[dict], target_frame:int,
          require_movement:bool=False)->tuple[list[tuple[int,int]],dict]:
    if target_frame<1 or target_frame>2_000_000:
        raise ValueError("Target frame outside safe replay bound")
    starts=[r for r in rows if r.get("event")=="START"]
    if len(starts)!=1 or not starts[0].get("detail","").startswith("verified_original_ram"):
        raise ValueError("No unique original-core verified zone START")
    start=int(starts[0]["frame"])
    if not 1<=start<target_frame:
        raise ValueError("Target frame is before original zone start")
    # The zone agent owns the joypad after START; later scripted boot
    # events are ignored by the game and must not enter stock replay.
    events=[(frame,mask) for frame,mask in boot if frame<=start]
    actions=0
    movements=0
    previous=-1
    for r in rows:
        event=r.get("event")
        frame=int(r["frame"])
        if frame<previous:
            raise ValueError("Zone trace is not ordered by original frame")
        previous=frame
        if event=="MOVED" and start<frame<=target_frame:
            movements+=1
        if event not in ("INPUT_DOWN","INPUT_UP") or frame>target_frame:
            continue
        if frame<=start:
            raise ValueError("Controller input before stable START")
        match=MASK_PATTERN.fullmatch(r.get("detail",""))
        if not match:raise ValueError("Malformed original controller mask")
        mask=int(match.group(1))
        if not 0<=mask<=1023:
            raise ValueError("Untrusted controller key mask")
        if event=="INPUT_UP" and mask!=0:
            raise ValueError("Release event must clear keys")
        if event=="INPUT_DOWN" and mask==0:
            raise ValueError("Down event must hold a key")
        events.append((frame,mask))
        actions+=1
    if require_movement and not movements:
        raise ValueError("No actual original-core movement at or before requested frame")
    events.sort()
    checked=[]
    for pair in events:
        if checked and checked[-1][0]==pair[0]:
            if checked[-1][1]!=pair[1]:
                raise ValueError("Conflicting original and controller input at same frame")
            continue
        checked.append(pair)
    return checked,{
        "method":"original_core_controller_input_replay_only",
        "start_frame":start,"target_frame":target_frame,
        "boot_events":sum(f<=start for f,_ in boot),
        "controller_events":actions,"observed_real_movements":movements,
        "replay_events":len(checked),
        "certifies_perimeter":False,
    }


def main()->int:
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--boot",required=True,type=Path)
    parser.add_argument("--trace",required=True,type=Path)
    parser.add_argument("--frame",required=True,type=int)
    parser.add_argument("--out",required=True,type=Path)
    parser.add_argument("--require-movement",action="store_true")
    a=parser.parse_args()
    with a.trace.open(encoding="utf-8-sig",newline="") as f:
        rows=list(csv.DictReader(f))
    events,report=merge(read_boot(a.boot),rows,a.frame,a.require_movement)
    a.out.parent.mkdir(parents=True,exist_ok=True)
    if a.out.exists():
        raise SystemExit("Refusing to overwrite an existing original-core replay")
    with a.out.open("x",encoding="ascii") as f:
        f.write("".join(f"{frame} {mask}\n" for frame,mask in events))
    print(json.dumps(report,indent=2))
    return 0


if __name__=="__main__":
    raise SystemExit(main())
