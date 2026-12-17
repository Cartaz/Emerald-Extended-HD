#!/usr/bin/env python3
"""Recover private GBA Flash128 data from a My Boy!-style GBASTATE snapshot.

Read-only source. Requires 28 valid consecutive Gen III sectors, arranged as
two independent complete generations of 14 sections. No ROM required.
NEVER commit exported personal save data.
"""
import argparse
import gzip
import json
import struct
import zipfile
from pathlib import Path

FLASH=131072
SECTOR=4096
SIGNATURE=0x08012025

def checksum(data):
    if len(data)!=3968: raise ValueError("invalid sector payload")
    n=sum(struct.unpack("<992I",data))&0xffffffff
    return ((n&65535)+(n>>16))&65535

def sections(buf):
    rows=[]
    for i in range(len(buf)//SECTOR):
        sector=buf[i*SECTOR:(i+1)*SECTOR]
        sid,stored,magic,count=struct.unpack_from("<HHII",sector,0xff4)
        if magic==SIGNATURE and sid<14 and checksum(sector[:3968])==stored:
            rows.append((i,sid,count))
    return rows

def validate_flash(data,min_generations=1):
    """Validate raw 128 KiB Gen III Flash; recovery exports remain pure Flash."""
    if len(data)!=FLASH: raise ValueError("expected exactly 128KiB")
    rows=sections(data)
    counts={}
    for _,sid,n in rows: counts.setdefault(n,set()).add(sid)
    complete=sorted((n for n,s in counts.items() if s==set(range(14))),reverse=True)
    if len(complete)<min_generations: raise ValueError("missing complete Gen III save generations")
    return dict(valid_sectors=len(rows),complete_generations=complete)


def validate_mgba_savedata(data,min_generations=1):
    """Validate original mGBA Flash128, with optional 16-byte RTC footer.

    mGBA 0.10.5's GBASavedataRTCWrite appends 7 bytes of time,
    1 control byte and an 8-byte latch. Do not strip this data when loading.
    """
    if len(data) not in (FLASH, FLASH + 16):
        raise ValueError("expected Flash128 or Flash128 with 16-byte mGBA RTC")
    result=validate_flash(data[:FLASH],min_generations)
    return dict(result,rtc_footer_bytes=len(data)-FLASH)

def recover_state(path):
    with gzip.open(path,"rb") as f: data=f.read(2*1024*1024+1)
    if len(data)>2*1024*1024 or data[:8]!=b"GBASTATE" or data[24:28]!=b"BPEI":
        raise ValueError("expected small BPEI GBASTATE gzip")
    candidates={}
    magic=struct.pack("<I",SIGNATURE)
    cursor=0
    while True:
        at=data.find(magic,cursor)
        if at<0: break
        cursor=at+1
        start=at-0xff8
        if start<0 or start+FLASH>len(data): continue
        block=data[start:start+FLASH]
        try: info=validate_flash(block,2)
        except ValueError: continue
        if info["valid_sectors"]>=28: candidates[start]=(block,info)
    if len(candidates)!=1: raise ValueError("could not unambiguously identify Flash128")
    offset,(block,info)=next(iter(candidates.items()))
    return block,dict(source="GBASTATE",offset=offset,**info)

def recover_zip(path):
    with zipfile.ZipFile(path) as z:
        files=[x for x in z.infolist() if not x.is_dir()]
        if len(files)!=1 or files[0].file_size!=65536: raise ValueError("expected a single 64KiB .sav")
        data=z.read(files[0])
    # Copy intact, append only erased Flash sectors; actual runtime import remains unverified.
    candidate=data+b"\xff"*65536
    info=validate_flash(candidate)
    latest=info["complete_generations"][0]
    if {sid for _,sid,c in sections(data) if c==max(c for _,_,c in sections(data))}!=set(range(14)):
        raise ValueError("latest generation incomplete")
    return candidate,dict(source="64KiB_save",padding="65536_erased_FF_bytes",
                          latest=latest,**info)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--state-gz",type=Path)
    p.add_argument("--sav-zip",type=Path)
    p.add_argument("--out-dir",type=Path,required=True)
    a=p.parse_args()
    if not a.state_gz and not a.sav_zip:
        p.error("provide --state-gz or --sav-zip")
    outputs=[]
    if a.state_gz:
        outputs.append(("smeraldo_st2_flash128_recovered.sav",recover_state(a.state_gz)))
    if a.sav_zip:
        outputs.append(("angelo_flash128_experimental.sav",recover_zip(a.sav_zip)))
    a.out_dir.mkdir(parents=True,exist_ok=True)
    for name,(data,info) in outputs:
        dest=a.out_dir/name
        if dest.exists(): raise FileExistsError(dest)
        dest.write_bytes(data)
        print(json.dumps(dict(name=name,size=len(data),**info)))
if __name__=="__main__":main()
