#!/usr/bin/env python3
"""Private, original-first BPEI save exploration runner.

Requires the user's own original Italian BPEI ROM, and a ROM-free compiled
mGBA 0.10.5 runner. Keeps ROM bytes off GitHub and does not edit input saves.
"""
from __future__ import annotations
import argparse
import csv
import hashlib
import json
import os
import subprocess
import tempfile
import zipfile
from pathlib import Path

# Support both direct execution and unittest import from the repository root.
if __package__ in (None, ""):
    import sys
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from research.save_recovery import recover_state,validate_flash
from research.visit_audit import summarize

BPEI_SHA1="1692db322400c3141c5de2db38469913ceb1f4d4"
ROM_BYTES=16*1024*1024
MAX_BYTES=18*1024*1024

def read_rom(path: Path)->bytes:
    if zipfile.is_zipfile(path):
        with zipfile.ZipFile(path) as archive:
            entries=[m for m in archive.infolist() if not m.is_dir()]
            if len(entries)!=1 or not entries[0].filename.lower().endswith(".gba"):
                raise ValueError("ZIP must contain one GBA file")
            if entries[0].file_size!=ROM_BYTES:
                raise ValueError("Unexpected ROM length in archive")
            rom=archive.read(entries[0])
    else:
        if path.stat().st_size!=ROM_BYTES: raise ValueError("Expected 16MiB ROM")
        rom=path.read_bytes()
    if len(rom)!=ROM_BYTES or rom[0xac:0xb0]!=b"BPEI":
        raise ValueError("Not the expected original Italian BPEI ROM")
    actual=hashlib.sha1(rom).hexdigest()
    if actual!=BPEI_SHA1:
        raise ValueError("ROM fingerprint mismatch: refusing unverified variant")
    return rom

def read_save(*, state:Path|None, save:Path|None)->bytes:
    if bool(state)==bool(save): raise ValueError("Provide exactly one of state or save")
    if state: data, _=recover_state(state)
    else: data=save.read_bytes()
    validate_flash(data)
    return data

def run(rom:bytes,save:bytes,binary:Path,frames:int,
        script:Path|None,catalog:Path,out_dir:Path):
    out_dir.mkdir(parents=True,exist_ok=True)
    if not binary.is_file(): raise ValueError("mGBA runner binary does not exist")
    with tempfile.TemporaryDirectory(prefix="smeraldo_private_") as temp_dir:
        p=Path(temp_dir)/"temporary.sav"
        p.write_bytes(save)
        try:
            p.chmod(0o600)
            argv=[str(binary.resolve()),"--save",str(p),"--frames",str(frames)]
            if script: argv+=["--script",str(script.resolve())]
            if "mgba_local_scout" in binary.name:
                if frames<=0: raise ValueError("Headless runner requires --frames > 0")
                argv+=["--trace-map","30"]
            elif "mgba_sdl_world" not in binary.name:
                raise ValueError("Runner must be mgba_local_scout or mgba_sdl_world")
            env=os.environ.copy()
            env["LD_LIBRARY_PATH"]=str(binary.resolve().parent)+(
                os.pathsep+env["LD_LIBRARY_PATH"] if env.get("LD_LIBRARY_PATH") else "")
            process=subprocess.run(argv,input=rom,capture_output=True,env=env,check=False)
        finally:
            p.write_bytes(b"\0"*len(save))
    stdout=process.stdout.decode("utf-8",errors="replace")
    stderr=process.stderr.decode("utf-8",errors="replace")
    (out_dir/"mGBA_private_run.log").write_text(stdout+"\n"+stderr,encoding="utf-8")
    with catalog.open(newline="",encoding="utf-8-sig") as f:
        inventory=list(csv.DictReader(f))
    summary=summarize(inventory,stdout+"\n"+stderr)
    summary["process_exit_code"]=process.returncode
    summary["successful_playthrough"]=False
    summary["note"]="Metadata-only map observations; no claim of completed in-game traversal, HM usage, or HD pixel parity."
    (out_dir/"map_coverage.json").write_text(
        json.dumps(summary,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
    print(f"mGBA exit={process.returncode}; maps observed={summary['observed']}/518.")
    if process.returncode:
        raise RuntimeError("Emulator run failed; see local mGBA_private_run.log")
    return summary

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--rom",type=Path,required=True,help="Your private BPEI .gba or single-file ZIP")
    source=p.add_mutually_exclusive_group(required=True)
    source.add_argument("--state",type=Path,help="Original .st2.gz")
    source.add_argument("--save",type=Path,help="Recovered 128KiB .sav")
    p.add_argument("--binary",type=Path,required=True,
                   help="Compiled mgba_local_scout or mgba_sdl_world")
    p.add_argument("--frames",type=int,default=6000)
    p.add_argument("--script",type=Path)
    p.add_argument("--catalog",type=Path,
                   default=Path(__file__).resolve().parents[1]/"data"/"Classificazione_518_mappe.csv")
    p.add_argument("--output",type=Path,default=Path("local-output/private-exploration"))
    a=p.parse_args()
    if a.frames<0 or a.frames>500000: p.error("frames must be between 0 and 500000")
    run(read_rom(a.rom),read_save(state=a.state,save=a.save),
        a.binary,a.frames,a.script,a.catalog,a.output)

if __name__=="__main__":main()
