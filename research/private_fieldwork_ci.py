#!/usr/bin/env python3
"""Replay real BPEI in private GitHub Actions; archive only new border evidence.

Never saves plaintext ROM/save/checkpoint to repository, logs or artifacts.
Requires verified ROM, sealed save, pinned mGBA, LD_PRELOAD observer and private repo.
"""
from __future__ import annotations

import csv
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile
import zlib

from PIL import Image

import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))

from research.private_fieldwork_transport import decrypt_save
from research.viewport import HD_W,HD_H,HD_SIZE,CENTER,native_box
from research.secure_mgba_boot import verified_rom

ROOT=Path("osservazioni sul campo/albanova")
INVENTORY=Path("data/Inventario_518_mappe_ROM_italiana.csv")
TRACE_HEADERS=["global_step","session","step","frame","group","number","x","y",
               "kind","source","independently_stock_compared","sha256_originale","sha256_hd"]
MAPS={(0,9),(0,16),(0,10),(1,0),(1,1),(1,2),(1,3),(1,4)}
ROM_ENCRYPTED=Path("encrypted-data/emerald_bpei_romzip_v1.aesgcm")
SCRIPT=Path(os.environ.get("SM_FIELDWORK_SCRIPT","research/replays/2026-11-02_albanova_ci_perimeter.txt"))
RUNNER=Path("build/mgba_sdl_fieldwork")  # autopilot build
HOOK=Path("build/libfieldwork_observer.so")

def load_inventory():
    with INVENTORY.open(encoding="utf-8-sig",newline="") as f:
        return {(int(r["group"]),int(r["number"])):(int(r["width_metatiles"]),int(r["height_metatiles"]))
                for r in csv.DictReader(f)}

def execute(out:Path,save:Path):
    raw=verified_rom(ROM_ENCRYPTED)
    env={k:v for k,v in os.environ.items() if k not in ("EMERALD_ROM_AES256_KEY_B64",)}
    env.update(SDL_VIDEODRIVER="dummy",SM_CAPTURE_DIR=str(out.resolve()),
               LD_PRELOAD=str(HOOK.resolve()),LD_LIBRARY_PATH=str(Path("build/mgba").resolve()))
    cap=int(os.environ.get("SM_AUTO_MAX_FRAMES","23900"))
    if not 5000<=cap<=300000:raise ValueError("Frame budget out of range")
    if os.environ.get("SM_AUTO_TARGET"):
        env["SM_AUTO_REPORT"]=str((out/"auto_attempts.csv").resolve())
    argv=[str(RUNNER.resolve()),"--save",str(save),"--script",str(SCRIPT.resolve()),"--frames",str(cap)]
    diagnostic_frame=os.environ.get("SM_AUTO_DEBUG_FRAME")
    if diagnostic_frame:
        f=int(diagnostic_frame)
        if not 1<=f<=cap:raise ValueError("Invalid diagnostic frame")
        argv.extend(["--snapshot",str((out/"private-debug").resolve()),"--snapshot-frame",str(f)])
    try:
        p=subprocess.run(argv,input=raw,stdout=subprocess.PIPE,stderr=subprocess.PIPE,
                         env=env,timeout=900,check=False)
    finally:
        del raw
    # Nothing from ROM or full logs is published. Whitelist only numerical trace markers.
    if p.returncode:
        safe=[s for s in p.stderr.decode("utf-8","replace").splitlines()
              if s.startswith(("world-map-change:","world-runtime-finished","FIELD_STEP ","Private Flash128"))]
        raise RuntimeError("Private mGBA run failed, returncode="+str(p.returncode)+
                           "; safe diagnostics="+repr(safe[-10:])[:1800])
    logs=[s for s in p.stderr.decode("utf-8","replace").splitlines()
          if s.startswith(("world-map-change:","world-runtime-finished","AUTO_START ","AUTO_DONE ","AUTO_RAM_CANDIDATE ","AUTO_SAVE_POINTER "))]
    return logs[-40:]

def load_trace(path:Path):
    if not path.exists():return []
    with path.open(encoding="utf-8",newline="") as f:return list(csv.DictReader(f))

def save_trace(path:Path,rows:list[dict]):
    path.parent.mkdir(parents=True,exist_ok=True)
    with path.open("w",encoding="utf-8",newline="") as f:
        writer=csv.DictWriter(f,fieldnames=TRACE_HEADERS,lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)

def import_fieldwork(raw_dir:Path,log:list[str],report_path:Path):
    trace=raw_dir/"captured_steps.csv"
    if not trace.exists():raise RuntimeError("Observer did not initialize/produce movement trace")
    observed=load_trace(trace)
    if not observed:raise RuntimeError("No qualifying real player movements observed")
    inv=load_inventory()
    frontiers={}
    with Path("data/fieldwork_outer_frontiers.csv").open(newline="",encoding="utf-8") as f:
        for pt in csv.DictReader(f):
            if int(pt["outer_frontier"])!=1:continue
            key=(int(pt["group"]),int(pt["number"]))
            frontiers.setdefault(key,set()).add((int(pt["x"]),int(pt["y"])))
    auto_target=os.environ.get("SM_AUTO_TARGET")
    auto_key=tuple(map(int,auto_target.split(":"))) if auto_target else None
    bymap={}
    for row in observed:
        try:
            group,number,x,y=map(int,[row["group"],row["number"],row["x"],row["y"]])
        except (ValueError,KeyError) as e:raise RuntimeError("Observer trace malformed") from e
        k=(group,number)
        if k not in MAPS:continue
        w,h=inv[k]
        if not (0<=x<w and 0<=y<h):raise RuntimeError("Out-of-bounds observer coordinate")
        bymap.setdefault(k,[]).append(row)
    if not bymap:raise RuntimeError("No supported target maps visited")
    summary={"method":"verified_BPEI_live_mGBA_private_replay","rom_sha1":"1692db322400c3141c5de2db38469913ceb1f4d4",
             "source":"same-frame-original-core-and-HD","independent_stock_parity":"NOT_DONE",
             "map_completion_claims":0,"run_log_sanitized":log,"maps":[],"new_pairs":0,"new_moves":0}
    for (group,number),captured in sorted(bymap.items()):
        mapid=f"{group}-{number}"
        folder=ROOT/mapid
        w,h=inv[(group,number)]
        old=load_trace(folder/"tracciato.csv")
        if any(not r["global_step"].isdigit() for r in old):raise RuntimeError("Invalid historical trace")
        manifest_path=folder/"manifest.json"
        if manifest_path.exists():
            manifest=json.loads(manifest_path.read_text(encoding="utf-8"))
            kept=set(manifest.get("screenshot_global_steps",[]))
        else:
            manifest={"mapid":mapid,"complete":False,"sessions":[],"screenshot_sizes":{"originale":[240,160],"hd":list(HD_SIZE)},
                      "source":"live original mGBA center; experimental HD same frame","independent_stock_cross_process_parity":"NOT_DONE"}
            kept=set()
        prior_coords={(int(r["x"]),int(r["y"])) for r in old if int(r["global_step"]) in kept}
        n=len(old)
        prefix=os.environ.get("SM_FIELDWORK_SESSION","CI-2026-11-02-private-replay")
        # Unique across repeated runs: audit requires per-session step 1..N without resets.
        prefix=f"{prefix}-from-{n+1}"
        segment=0;local_step=0;prev=None
        newphotos=0
        for cap in captured:
            x,y=int(cap["x"]),int(cap["y"])
            frame=int(cap["frame"])
            if prev is None or abs(x-prev[0])+abs(y-prev[1])!=1 or frame<=prev[2]:
                segment+=1;local_step=0
            local_step+=1;n+=1
            name=f"step_{n:05d}.png"
            original_hash=hd_hash=""
            # Albanova interiors have solid north wall rows 0-1 in verified ROM.
            # The actually reachable row y=2 is the conservative north edge inset.
            border=(x in (0,w-1) or y in (0,h-1) or (group==1 and number in (0,1,2,3,4) and y==2)
                    or (group,number)==auto_key and (x,y) in frontiers.get((group,number),set()))
            novel=(x,y) not in prior_coords
            if border and novel:
                file=cap.get("rgba_z_file","")
                if cap["event"]=="CAPTURE_ERROR" or not file:
                    # No photo means no evidence; record metadata but never invent an image.
                    pass
                else:
                    # Hook logs the stem while capture() writes <stem>.rgba.z.
                    if not file.endswith(".rgba.z"):
                        file+=".rgba.z"
                    binary=(raw_dir/file).read_bytes()
                    rgba=zlib.decompress(binary)
                    if len(rgba)!=HD_W*HD_H*4:raise RuntimeError("Captured frame byte count mismatch")
                    hd=Image.frombytes("RGBA",HD_SIZE,rgba)
                    original=hd.crop(native_box(HD_SIZE))
                    for kind,im in (("originale",original),("hd",hd)):
                        path=folder/kind/name
                        path.parent.mkdir(parents=True,exist_ok=True)
                        im.save(path,optimize=True)
                        sha=hashlib.sha256(path.read_bytes()).hexdigest()
                        if kind=="originale":original_hash=sha
                        else:hd_hash=sha
                    kept.add(n);prior_coords.add((x,y))
                    newphotos+=1
            entry={"global_step":str(n),"session":prefix+f"-{segment}","step":str(local_step),
                   "frame":str(frame),"group":str(group),"number":str(number),"x":str(x),"y":str(y),
                   "kind":"position_change","source":"private-ci-actual-BPEI-mGBA-frame",
                   "independently_stock_compared":"False","sha256_originale":original_hash,"sha256_hd":hd_hash}
            old.append(entry);prev=(x,y,frame)
        save_trace(folder/"tracciato.csv",old)
        manifest.update(step_count=len(old),complete=False,
                        screenshot_global_steps=sorted(kept),retained_screenshot_pairs=len(kept),
                        screenshot_policy="ROM_OUTER_FRONTIER_AND_PREVIOUS_GEOMETRIC_PROOFS",
                        screenshot_sampling_is_physical_perimeter_proof=False)
        sessions=list(manifest.get("sessions",[]))
        sessions.extend(prefix+f"-{x}" for x in range(1,segment+1))
        manifest["sessions"]=list(dict.fromkeys(sessions))
        if (group,number)==auto_key:
            manifest["frontier_candidates"]=[list(p) for p in sorted(frontiers.get((group,number),set()))]
        manifest["status_note"]="Private mGBA replay verified real motion. Only novel ROM layout border photos archived. Independent stock and physical accessibility incomplete."
        manifest_path.parent.mkdir(parents=True,exist_ok=True)
        manifest_path.write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
        (folder/"README.md").write_text(
            f"# Albanova · map {group}:{number}\n\n"
            f"Historically observed **{len(old)} movement records**; **{len(kept)} perimeter screenshot pairs** archived. "
            f"Newest private ROM-verified replay added **{len(captured)} movement records** and **{newphotos} previously unphotographed border coordinates**.\n\n"
            "The game was actually emulated; positions came from read-only EWRAM. No teleporting, "
            "no synthetic screenshot and no changes to ROM/game logic. These are geometric map-border positions, "
            "**not** proof that the whole physically accessible perimeter has been visited. Status: IN_PROGRESS.\n",
            encoding="utf-8")
        summary["new_moves"]+=len(captured)
        summary["new_pairs"]+=newphotos
        summary["maps"].append({"mapid":f"{group}:{number}","new_moves":len(captured),"new_pairs":newphotos,
                                "total_moves":len(old),"total_pairs":len(kept),
                                "observed_unique":len({(int(r["x"]),int(r["y"])) for r in old})})
    # Keep the canonical fieldwork overview synchronized with current manifests.
    total_moves=total_pairs=0
    for src in ROOT.rglob("tracciato.csv"):
        total_moves+=len(load_trace(src))
        total_pairs+=len(json.loads((src.parent/"manifest.json").read_text(encoding="utf-8"))["screenshot_global_steps"])
    summary["cumulative"]={"moves":total_moves,"pairs":total_pairs}
    (ROOT.parent/"README.md").write_text(
        f"# Osservazioni sul campo — perimetri di rendering\n\n"
        f"**{total_moves} movimenti confermati, {total_pairs} coppie autentiche originale/HD** "
        "selezionate sui confini esterni delle mappe e sul bordo settentrionale realmente "
        "raggiungibile degli interni Albanova. I tracciati conservano tutti i movimenti; "
        "gli screenshot interni ridondanti sono esclusi. Nessuna mappa e' dichiarata completa; "
        "mancano prove di collisione/warp esaustive e confronto indipendente stock mGBA.\n",
        encoding="utf-8")
    if auto_key:
        log=raw_dir/"auto_attempts.csv"
        if not log.is_file():raise RuntimeError("Autonomous controller did not log probes")
        with log.open(newline="",encoding="utf-8") as f:
            actions=list(csv.DictReader(f))
        transitions=[r for r in actions if r.get("event")=="WARP"]
        exits=[r for r in actions if r.get("event")=="FINISHED"]
        if not exits:raise RuntimeError("Autonomous controller did not report a termination reason")
        folder=ROOT/f"{auto_key[0]}-{auto_key[1]}"
        traced=load_trace(folder/"tracciato.csv")
        unique={(int(r["x"]),int(r["y"])) for r in traced}
        target=frontiers.get(auto_key,set())
        reached=target & unique
        summary["autonomous_probe"]={
            "target":f"{auto_key[0]}:{auto_key[1]}",
            "controller":"joypad_inputs_only_original_core",
            "goal_coordinate_count":len(target),
            "visited_goal_coordinates":len(reached),
            "remaining_goal_coordinates":[list(p) for p in sorted(target-unique)],
            "blocked_attempts":sum(r.get("event")=="BLOCKED" for r in actions),
            "blocked_edges":[{"frame":int(r["frame"]),"x":int(r["x"]),"y":int(r["y"]),
                              "direction":int(r["direction"])}
                             for r in actions if r.get("event")=="BLOCKED"],
            "reprobe_rounds":sum(r.get("event")=="REPROBE" for r in actions),
            "successful_actions":sum(r.get("event")=="MOVED" for r in actions),
            "warp_events":len(transitions),
            "termination":exits[-1].get("detail"),
            "physical_perimeter_verified_complete":False,
            "stock_independent_comparison":"NOT_DONE",
        }
    report_path.parent.mkdir(parents=True,exist_ok=True)
    report_path.write_text(json.dumps(summary,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
    print("BPEI private in-game session: "+json.dumps({"new_moves":summary["new_moves"],
          "new_pairs":summary["new_pairs"],"maps":summary["maps"]}))
    return summary

def run_independent_stock_comparison(raw_dir:Path,save:Path):
    """Replay exact joypad inputs in a SEPARATE unmodified libmGBA scout."""
    target=os.environ.get("SM_AUTO_TARGET")
    if not target:return {"status":"NOT_RUN"}
    trace=raw_dir/"auto_attempts.csv"
    moves=raw_dir/"captured_steps.csv"
    if not trace.is_file() or not moves.is_file():return {"status":"UNAVAILABLE_NO_CAPTURE"}
    with trace.open(newline="",encoding="utf-8") as f:
        events=list(csv.DictReader(f))
    start=[r for r in events if r.get("event")=="START"]
    if len(start)!=1:return {"status":"UNAVAILABLE_NO_AUTOPILOT_START"}
    activation=int(start[0]["frame"])
    with SCRIPT.open(encoding="utf-8") as f:
        boot=[tuple(map(int,line.split())) for line in f if line.strip()]
    inputs=[(f,m) for f,m in boot if f<=activation]
    inputs.append((activation+1,0))
    for r in events:
        if r["event"] not in ("INPUT_DOWN","INPUT_UP"):continue
        frame=int(r["frame"])
        mask=int(r["detail"].split("mask=")[-1])
        if frame>activation:inputs.append((frame,mask))
    inputs.sort()
    combined=[]
    for event in inputs:
        if combined and combined[-1][0]==event[0]:
            if combined[-1][1]!=event[1]:
                raise RuntimeError("Conflicting deterministic input event frames")
            continue
        combined.append(event)
    with moves.open(newline="",encoding="utf-8") as f:
        captures=[r for r in csv.DictReader(f) if r["rgba_z_file"]]
    checked=[]
    for cap in captures:
        if f"{cap['group']}:{cap['number']}"!=target:continue
        stem=cap["rgba_z_file"]
        if not stem.endswith(".rgba.z"):stem+=".rgba.z"
        rgba=zlib.decompress((raw_dir/stem).read_bytes())
        if len(rgba)!=HD_W*HD_H*4:raise RuntimeError("Invalid HD capture for stock sample")
        original=Image.frombytes("RGBA",HD_SIZE,rgba).crop(native_box(HD_SIZE)).convert("RGB").tobytes()
        checked.append((int(cap["frame"]),zlib.crc32(original)&0xffffffff))
    checked=sorted(set(checked))
    if not checked:return {"status":"UNAVAILABLE_NO_FRAME_SAMPLES"}
    samples=raw_dir/"stock_samples.txt"
    samples.write_text("".join(f"{f}\n" for f,crc in checked),encoding="ascii")
    script=raw_dir/"stock_joypad_replay.txt"
    script.write_text("".join(f"{f} {mask}\n" for f,mask in combined),encoding="ascii")
    raw=verified_rom(ROM_ENCRYPTED)
    env={k:v for k,v in os.environ.items() if k not in ("EMERALD_ROM_AES256_KEY_B64","LD_PRELOAD","SM_CAPTURE_DIR")}
    env["LD_LIBRARY_PATH"]=str(Path("build/mgba").resolve())
    executable=Path("build/mgba_local_scout").resolve()
    argv=[str(executable),"--save",str(save),"--script",str(script),
          "--frames",str(checked[-1][0]),"--sample-list",str(samples)]
    try:
        p=subprocess.run(argv,input=raw,stdout=subprocess.PIPE,stderr=subprocess.PIPE,
                         env=env,timeout=480,check=False)
    finally:del raw
    if p.returncode:
        return {"status":"STOCK_EXECUTION_FAILED","returncode":p.returncode}
    from_stock={}
    for line in p.stdout.decode("utf-8","replace").splitlines():
        part=line.split()
        if len(part)==3 and part[0]=="STOCK_RGB_CRC":
            from_stock[int(part[1])]=int(part[2],16)
    matched=sum(from_stock.get(frame)==crc for frame,crc in checked)
    report={"status":"PASS" if matched==len(checked) else "MISMATCH",
            "method":"independent_process_same_pinned_libmGBA_version_full_joypad_replay",
            "sampled_frames":len(checked),"matching_frames":matched,
            "nonmatching_frames":[frame for frame,crc in checked if from_stock.get(frame)!=crc],
            "private_save_and_ROM":"memory_only_or_ephemeral"}
    return report


def main():
    if not os.environ.get("GITHUB_ACTIONS"):raise RuntimeError("Runner restricted to GitHub Actions")
    with tempfile.TemporaryDirectory(prefix="emerald_fieldwork_") as d:
        temp=Path(d)
        save=temp/"research.sav"
        photos=temp/"captures";photos.mkdir()
        decrypt_save(save)
        try:
            result=execute(photos,save)
            diagnostic_frame=os.environ.get("SM_AUTO_DEBUG_FRAME")
            if diagnostic_frame:
                raw=photos/f"private-debug_{int(diagnostic_frame):06d}.rgba"
                if raw.is_file():
                    pixels=raw.read_bytes()
                    if len(pixels)!=HD_W*HD_H*4:raise RuntimeError("Unexpected diagnostic RGB frame")
                    dest=Path(os.environ["RUNNER_TEMP"])/"route-101-temporary-diagnostic.png"
                    Image.frombytes("RGBA",HD_SIZE,pixels).crop(native_box(HD_SIZE)).save(dest)
                    print("Private temporary in-emulator diagnostic frame captured (not committed)")
            report_path=Path("docs/QA_NEW_PRIVATE_FIELDWORK_2026_11_02.json")
            summary=import_fieldwork(photos,result,report_path)
            parity=run_independent_stock_comparison(photos,save)
            summary["stock_independent_replay"]=parity
            summary["independent_stock_parity"]=parity["status"]
            if "autonomous_probe" in summary:
                summary["autonomous_probe"]["stock_independent_comparison"]=parity["status"]
            report_path.write_text(json.dumps(summary,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
            print("Independent original mGBA process pixel comparison:",json.dumps(parity))
            if "autonomous_probe" in summary:
                print("AUTONAV_DIAGNOSTICS:",json.dumps(summary["autonomous_probe"]))
        finally:
            save.unlink(missing_ok=True)
if __name__=="__main__":
    main()
