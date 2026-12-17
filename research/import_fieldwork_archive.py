#!/usr/bin/env python3
"""Import real in-game fieldwork PNG pairs into the owner's PRIVATE Git checkout.

Validate the complete input ZIP before copying any files:
 - screenshot path and matching original/HD step;
 - lossless PNG dimensions (240x160 and 960x640);
 - pixel-identical 240x160 center in HD from the same captured frame;
 - image format and no duplicate/path traversal;
 - optional Git staging/commit and push of ONLY imported fieldwork files.

No ROM, AES key, save file, or .rawstate will be copied or committed.
This script cannot authenticate to GitHub on its own. Run within an already
authenticated LOCAL clone of the owner's private repository.
"""
from __future__ import annotations
import argparse
import hashlib
import io
import json
import re
import subprocess
import sys
from collections import defaultdict
from pathlib import Path, PurePosixPath
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from research.viewport import ARCHIVED_HD_SIZES,native_box
from zipfile import ZipFile

ROOT_DIR = "osservazioni sul campo"
AREA_RE = re.compile(r"^[a-z0-9][a-z0-9_-]{0,75}$")
MAP_RE = re.compile(r"^\d{1,2}-\d{1,3}$")
STEP_RE = re.compile(r"^step_(\d{5})\.png$")
META = {"tracciato.csv","manifest.json","README.md"}
MAX_SIZE = 5 * 1024 * 1024
MAX_TOTAL = 20 * 1024 * 1024 * 1024
EXPECTED_IMAGES = {"originale":(240,160),"hd":ARCHIVED_HD_SIZES}
OWNER_REPO = "Cartaz/Pokemon-emerald-extended-HD-research"


def _validate_entry(name):
    if name.startswith("/") or "\\" in name:
        raise ValueError(f"Unsafe archive path: {name!r}")
    pieces=PurePosixPath(name).parts
    if len(pieces)<4 or pieces[0]!=ROOT_DIR or not AREA_RE.fullmatch(pieces[1]) \
       or not MAP_RE.fullmatch(pieces[2]):
        raise ValueError(f"Unexpected fieldwork path: {name!r}")
    if any(part in (".","..") for part in pieces):
        raise ValueError("Directory traversal refused")
    if len(pieces)==4 and pieces[3] in META:
        return (pieces[1],pieces[2],None,None)
    if len(pieces)==5 and pieces[3] in EXPECTED_IMAGES:
        match=STEP_RE.fullmatch(pieces[4])
        if match:
            return (pieces[1],pieces[2],pieces[3],int(match.group(1)))
    raise ValueError(f"Not a permitted fieldwork file: {name!r}")


def validate_archive(path):
    """Return validated relative file paths and a compact report."""
    from PIL import Image
    manifest={}
    pairs=defaultdict(dict)
    totals=defaultdict(int)
    content={}
    total_size=0
    skipped=[]
    with ZipFile(path) as z:
        for item in z.infolist():
            if item.is_dir():
                continue
            # Earlier archives also carry old reconnaissance pictures and
            # raw trace logs; import ONLY approved canonical step screenshots.
            # Refuse unknown, hidden or non-image payloads rather than stage
            # accidental saves/ROM/keys.
            parts=PurePosixPath(item.filename).parts
            if len(parts)>=4 and parts[0]==ROOT_DIR and parts[3] in (
                "passi_verificati","ricognizione_iniziale","raw","raw_a",
                "raw02","raw_stairs"
            ):
                if item.filename.lower().endswith((".sav",".gba",".zip",".key",
                                                   ".rawstate",".aesgcm")):
                    raise ValueError("Forbidden private payload in archive")
                skipped.append(item.filename)
                continue
            area,map_id,mode,step=_validate_entry(item.filename)
            if item.filename in manifest:
                raise ValueError("Duplicate ZIP path")
            if item.file_size>MAX_SIZE:
                raise ValueError("One archive member exceeds 5 MiB")
            total_size+=item.file_size
            if total_size>MAX_TOTAL:
                raise ValueError("Archive too large")
            raw=z.read(item)
            digest=hashlib.sha256(raw).hexdigest()
            manifest[item.filename]=digest
            if mode is not None:
                im=Image.open(io.BytesIO(raw))
                if im.format!="PNG" or (im.size not in EXPECTED_IMAGES[mode] if mode=="hd" else im.size!=EXPECTED_IMAGES[mode]):
                    raise ValueError(f"Wrong PNG format/size: {item.filename}")
                im.load()
                rgb=im.convert("RGBA")
                key=(area,map_id,step)
                pairs[key][mode]=rgb
                totals[(area,map_id,mode)]+=1
            content[item.filename]=raw
        if not pairs:
            raise ValueError("Missing screenshot pairs")
        for key,modes in pairs.items():
            if modes.keys() != EXPECTED_IMAGES.keys():
                raise ValueError(f"Incomplete original/HD pair: {key}")
            center=modes["hd"].crop(native_box(modes["hd"].size))
            if center.tobytes()!=modes["originale"].tobytes():
                raise ValueError(f"Center pixel mismatch at {key}")
    return content,{"pairs":len(pairs),"files":len(manifest),
                    "bytes":total_size,"skipped_historical":len(skipped),
                    "maps":len({x[:2] for x in pairs}),
                    "per_map":{f"{area}/{map_id}":n for (area,map_id,mode),n in totals.items() if mode=="hd"},
                    "sha256_by_path":manifest}


def import_archive(zip_path,repo_path, *,overwrite=False):
    content,report=validate_archive(zip_path)
    root=repo_path.resolve()
    if not (root/".git").exists():
        raise ValueError("Destination must be an existing Git checkout")
    for name,raw in content.items():
        dest=root/name
        if not dest.resolve().is_relative_to(root):
            raise ValueError("Unsafe path")
        if dest.exists() and (not overwrite) and dest.read_bytes()!=raw:
            raise ValueError(f"Existing file differs (use --overwrite): {name}")
    for name,raw in content.items():
        dest=root/name
        dest.parent.mkdir(parents=True,exist_ok=True)
        dest.write_bytes(raw)
    return report


def _git(repo,*args):
    return subprocess.run(["git","-C",str(repo),*args],
                          check=True,text=True,capture_output=True).stdout.strip()


def publish(repo,report,*,push):
    # Never stage the full repository, which may contain a private ROM or save.
    remote=_git(repo,"remote","get-url","origin")
    if OWNER_REPO.lower() not in remote.lower():
        raise ValueError("Refusing push to an unexpected GitHub repository")
    if _git(repo,"branch","--show-current") != "main":
        raise ValueError("Expected main branch")
    if _git(repo,"status","--porcelain","--",ROOT_DIR):
        # The only changed paths should be images and approved metadata just imported.
        pass
    allowed=sorted(report["sha256_by_path"])
    # Stage only ZIP-validated files. Force-add the PNGs even if an old
    # global *.png ignore rule is still present in a user's checkout.
    for offset in range(0,len(allowed),64):
        _git(repo,"add","-f","--",*allowed[offset:offset+64])
    tracked=_git(repo,"ls-files","--cached","--",ROOT_DIR).splitlines()
    screenshot_paths={p for p in tracked if p.endswith(".png")}
    expected={p for p in allowed if p.endswith(".png")}
    if not expected.issubset(screenshot_paths) or len(expected)!=2*report["pairs"]:
        raise ValueError(f"Git did not stage all screenshot pairs: {len(expected & screenshot_paths)}/{len(expected)}")
    changes=_git(repo,"diff","--cached","--name-only")
    if not changes:
        print("No new screenshots to commit")
        return
    if any(path not in report["sha256_by_path"] for path in changes.splitlines()):
        raise ValueError("Unsafe or unexpected staged path; aborting")
    _git(repo,"commit","-m",f"fieldwork: publish {report['pairs']} same-frame original/HD screenshot pairs")
    if push:
        _git(repo,"push","origin","main")


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--archive",required=True,type=Path)
    p.add_argument("--repo",required=True,type=Path)
    p.add_argument("--overwrite",action="store_true")
    p.add_argument("--commit",action="store_true")
    p.add_argument("--push",action="store_true")
    p.add_argument("--report",type=Path)
    a=p.parse_args()
    if a.push and not a.commit: p.error("--push requires --commit")
    report=import_archive(a.archive,a.repo,overwrite=a.overwrite)
    if a.report:
        a.report.parent.mkdir(parents=True,exist_ok=True)
        a.report.write_text(json.dumps(report,indent=2,ensure_ascii=False),encoding="utf-8")
    print(f"Validated and installed {report['pairs']} original/HD pairs into {report['maps']} maps.")
    if a.commit:
        publish(a.repo,report,push=a.push)
        print("Committed"+(" and pushed" if a.push else "")+" to the private repository.")

if __name__=="__main__":
    main()
