#!/usr/bin/env python3
"""Read-only trainer availability *candidates* from authenticated Emerald BPEI.

This is not a gameplay simulator: a valid Flash checksum and an unset trainer
flag do not prove a save can be continued or an NPC can currently be challenged.
Only a replay in independent stock mGBA can certify the encounter.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from research.rom_audit import ITALIAN_SHA1, ROM, read_maps
from research.save_recovery import SECTOR, sections, validate_mgba_savedata

TEMPLATE_BYTES = 24

FLAGS_OFFSET = 0x1270    # pret/pokeemerald/include/global.h SaveBlock1.flags
TRAINER_FLAGS_START = 0x500  # pret/pokeemerald/include/constants/flags.h
TRAINER_BATTLE = 0x5c  # pret/pokeemerald/include/constants/event_script.h


def latest_saveblock1(raw_save: bytes) -> tuple[bytes, int]:
    """Return four original Flash sections without mutating their layout."""
    latest = validate_mgba_savedata(raw_save)["complete_generations"][0]
    records = {sid:sector for sector,sid,generation
               in sections(raw_save[:131072]) if generation == latest}
    if not all(i in records for i in range(1, 5)):
        raise ValueError("Incomplete active SaveBlock1 sections")
    content = b"".join(raw_save[records[i]*SECTOR:
                                 records[i]*SECTOR+3968] for i in range(1, 5))
    if len(content) != 4*3968:
        raise ValueError("Truncated active SaveBlock1")
    return content,latest


def map_trainer_templates(rom: ROM, group: int, number: int) -> list[dict]:
    """Read trainers from authentic EventTemplates and trainerbattle scripts."""
    entries = [m for m in read_maps(rom)
               if (m["group"],m["number"])==(group,number)]
    if len(entries) != 1:
        raise ValueError("Unknown or ambiguous BPEI map")
    events = rom.ptr(entries[0]["header"]+4)
    count = rom.u8(events)
    if count>128:
        raise ValueError("Invalid ROM object count")
    first=rom.ptr(events+4)
    if first+count*TEMPLATE_BYTES>len(rom.data):
        raise ValueError("ROM event array out of range")
    found=[]
    for i in range(count):
        at=first+i*TEMPLATE_BYTES
        trainer_type=rom.u16(at+0x0c)
        if not trainer_type:
            continue
        script=rom.ptr(at+0x10,align=1)
        if rom.u8(script)!=TRAINER_BATTLE:
            raise ValueError("A trainer template lacks a trainerbattle script")
        trainer_id=rom.u16(script+2)
        if trainer_id>=0x360:
            raise ValueError("Trainer ID outside documented flag range")
        found.append(dict(local_id=rom.u8(at),x=struct.unpack_from("<h",rom.data,at+4)[0],
                          y=struct.unpack_from("<h",rom.data,at+6)[0],
                          trainer_id=trainer_id,trainer_type=trainer_type))
    return found


def trainer_defeated(flags: bytes, trainer_id: int) -> bool:
    if len(flags)!=300 or not 0<=trainer_id<0x360:
        raise ValueError("Invalid trainer ID or flag array length")
    bit=TRAINER_FLAGS_START+trainer_id
    return bool(flags[bit//8] & (1<<(bit%8)))


def audit(rom_data: bytes, raw_save: bytes, *, group: int, number: int) -> dict:
    if hashlib.sha1(rom_data).hexdigest()!=ITALIAN_SHA1:
        raise ValueError("ROM SHA-1 differs from authenticated Italian BPEI")
    block,generation=latest_saveblock1(raw_save)
    flags=block[FLAGS_OFFSET:0x139c]
    if len(flags)!=300:
        raise ValueError("SaveBlock1 flag field truncated")
    records=map_trainer_templates(ROM(rom_data),group,number)
    for item in records:
        item["defeated_flag_set"]=trainer_defeated(flags,item["trainer_id"])
        item["candidate_undefeated"]=not item["defeated_flag_set"]
        item["battle_runtime_verified"]=False
    return {
        "rom_sha1":ITALIAN_SHA1,
        "save_sha256":hashlib.sha256(raw_save).hexdigest(),
        "flash_generation":generation,
        "saved_map":[block[4],block[5]],
        "saved_coords":list(struct.unpack_from("<hh",block,0)),
        "target_map":[group,number],
        "total_trainer_templates":len(records),
        "candidate_undefeated":sum(t["candidate_undefeated"] for t in records),
        "runtime_loadability":"UNVERIFIED",
        "actual_battles_observed":0,
        "interpretation":"Only verified flash sectors, ROM scripts and saved trainer flags; "
                         "real loadability, visibility, line of sight and battles require stock mGBA",
        "trainers":records,
    }


def main() -> int:
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom",type=Path,required=True)
    parser.add_argument("--save",type=Path,required=True)
    parser.add_argument("--map-group",type=int,default=0)
    parser.add_argument("--map-number",type=int,default=27)
    parser.add_argument("--output",type=Path)
    args=parser.parse_args()
    report=audit(args.rom.read_bytes(),args.save.read_bytes(),
                 group=args.map_group,number=args.map_number)
    if args.output:
        args.output.parent.mkdir(parents=True,exist_ok=True)
        with args.output.open("x",encoding="utf-8") as out:
            json.dump(report,out,ensure_ascii=False,indent=2)
            out.write("\n")
    print(json.dumps(report,ensure_ascii=False))
    return 0


if __name__=="__main__":
    raise SystemExit(main())
