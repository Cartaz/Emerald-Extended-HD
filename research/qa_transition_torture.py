#!/usr/bin/env python3
"""Frame-by-frame BPEI transition torture test, including *offscreen* terrain.

Two independent stock/HD emulators replay the same read-only save and GBA
input stream. The HD core optionally exposes the stage BEFORE NPC/UI/native
compositing: RGBA RGB is terrain, A is 0=unknown, 1=active map,
2=finite ROM border, 3=connected ROM layout. The alpha is QA metadata,
not visible gameplay. No game-state changes, patched memory or fake assets.
"""
from __future__ import annotations

import argparse
from collections import Counter
from datetime import datetime
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile

from PIL import Image,ImageChops,ImageDraw

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT))
from research.qa_capture_video import (
    FRAME_PATTERN, GBA_FPS, compare_images, run_capture
)
from research.rom_audit import ROM,read_maps,read_connections
from research.run_private_exploration import read_rom

from research.viewport import HD_SIZE
W,H=HD_SIZE
STAGE_RE=re.compile(
    r"QA_HD_STAGE frame=(\d+) map=(-?\d+) group=(-?\d+) number=(-?\d+)"
    r" cx=(-?\d+) cy=(-?\d+) world=(\d+) npcs=(\d+) npc_pixels=(\d+)")
MAP_RE=re.compile(r"MAP frame=(\d+) group=(\d+) number=(\d+)")
TRUST=[0,255,0,255]+[0]*252
BORDER=[0,0,255,0]+[0]*252
BINARY=[0]+[255]*255


def direct_offset(maps:dict, source:tuple, target:tuple):
    """Position of target top-left in source map pixels; None if unproven."""
    if source==target:return (0,0)
    m=maps.get(source);n=maps.get(target)
    if m is None or n is None:return None
    offsets=set()
    for e in m["connections"]:
        if tuple(e["dest"])!=target:continue
        direction=e["direction"];offset=e["offset"]
        if direction=="south":pos=(offset*16,m["height"]*16)
        elif direction=="north":pos=(offset*16,-n["height"]*16)
        elif direction=="west":pos=(-n["width"]*16,offset*16)
        elif direction=="east":pos=(m["width"]*16,offset*16)
        else:continue
        offsets.add(pos)
    return next(iter(offsets)) if len(offsets)==1 else None


def mask_native(mask:Image.Image,left:int,top:int,size:tuple[int,int]):
    """Exclude *both* hardware rectangles from same-world comparisons."""
    width,height=size
    x0=(width-240)//2-left;y0=(height-160)//2-top
    x1=x0+239;y1=y0+159
    ImageDraw.Draw(mask).rectangle((x0,y0,x1,y1),fill=0)


def compare_terrain(previous:dict,current:dict,maps:dict):
    """Exact overlapping RGB, projecting both configured viewports to world.

    Trust only actual ROM map layouts. The native rectangles are excluded from both projections. Layout colors,
    border colors, and known-to-unknown source changes are reported separately.
    A source loss is never silently certified as stable.
    """
    a=previous["meta"];b=current["meta"]
    size=previous.get("size",(W,H))
    if current.get("size",(W,H))!=size:raise ValueError("Viewport changed within a replay")
    width,height=size
    if not a["world"] or not b["world"]:return {"status":"NO_WORLD"}
    offset=direct_offset(maps,(a["group"],a["number"]),(b["group"],b["number"]))
    if offset is None:
        return {"status":"UNRESOLVED_CONNECTION","map_a":[a["group"],a["number"]],
                "map_b":[b["group"],b["number"]]}
    # All positions share the coordinate origin of previous active map.
    left_a,top_a=a["cx"]-width//2,a["cy"]-height//2
    left_b,top_b=b["cx"]-width//2+offset[0],b["cy"]-height//2+offset[1]
    left=max(left_a,left_b);top=max(top_a,top_b)
    right=min(left_a+width,left_b+width);bottom=min(top_a+height,top_b+height)
    if left>=right or top>=bottom:return {"status":"NO_OVERLAP"}
    abox=(left-left_a,top-top_a,right-left_a,bottom-top_a)
    bbox=(left-left_b,top-top_b,right-left_b,bottom-top_b)
    ia=Image.frombytes("RGBA",size,previous["stage"]).crop(abox)
    ib=Image.frombytes("RGBA",size,current["stage"]).crop(bbox)
    pa=ia.getchannel("A");pb=ib.getchannel("A")
    a_trust=pa.point(TRUST);b_trust=pb.point(TRUST)
    trusted=ImageChops.multiply(a_trust,b_trust)
    previous_only=ImageChops.multiply(a_trust,ImageChops.invert(b_trust))
    current_only=ImageChops.multiply(b_trust,ImageChops.invert(a_trust))
    a_border=pa.point(BORDER);b_border=pb.point(BORDER)
    border=ImageChops.multiply(a_border,b_border)
    unknown=[255]+[0]*255
    border_lost=ImageChops.multiply(a_border,pb.point(unknown))
    border_gained=ImageChops.multiply(pa.point(unknown),b_border)
    for mask in (trusted,previous_only,current_only,border,border_lost,border_gained):
        mask_native(mask,abox[0],abox[1],size)
        mask_native(mask,bbox[0],bbox[1],size)
    difference=ImageChops.difference(ia.convert("RGB"),ib.convert("RGB"))
    red,green,blue=difference.split()
    changed=ImageChops.lighter(ImageChops.lighter(red,green),blue).point(BINARY)
    mismatch=ImageChops.multiply(trusted,changed)
    def count(mask):return mask.histogram()[255]
    counts={
        "status":"CHECKED","mapped_overlap_pixels":(right-left)*(bottom-top),
        "comparable_map_pixels":count(trusted),
        "map_rgb_mismatches":count(mismatch),
        "old_map_to_unknown_or_border":count(previous_only),
        "new_map_from_unknown_or_border":count(current_only),
        "backup_border_compared":count(border),
        "backup_border_to_unknown":count(border_lost),
        "unknown_to_backup_border":count(border_gained),
        "backup_border_rgb_mismatches":count(ImageChops.multiply(border,changed)),
        "camera_shift_world":[left_b-left_a,top_b-top_a],
        "from_map":[a["group"],a["number"]],"to_map":[b["group"],b["number"]],
    }
    counts["unstable"]=(
        counts["map_rgb_mismatches"]>0 or
        counts["backup_border_rgb_mismatches"]>0 or
        counts["backup_border_to_unknown"]>0 or
        counts["unknown_to_backup_border"]>0 or
        counts["old_map_to_unknown_or_border"]>0 or
        counts["new_map_from_unknown_or_border"]>0)
    return counts


def parse_hd_states(log:str):
    states={}
    for fields in FRAME_PATTERN.findall(log):
        (f,map_id,reg,ext,score,ui_top,mode,player,callback,
         battle,field_cb,valid_cb)=fields
        frame=int(f)
        if frame in states:raise RuntimeError("Duplicate QA_HD_FRAME")
        states[frame]={
            "frame":frame,"map_index":int(map_id),"registered":bool(int(reg)),
            "ui_top":int(ui_top),"presentation":int(mode),
            "player":bool(int(player)) if player else None,
            "callback":int(callback,16) if callback else None,
            "battle":bool(int(battle)) if battle else None,
            "field_cb":bool(int(field_cb)) if field_cb else None,
        }
    for found in STAGE_RE.findall(log):
        f,map_id,g,n,cx,cy,world,npcs,pixels=map(int,found)
        if f not in states:raise RuntimeError("Missing native state for geography")
        states[f]["geo"]={
            "frame":f,"map_index":map_id,"group":g,"number":n,"cx":cx,"cy":cy,
            "world":bool(world),"npcs":npcs,"npc_pixels":pixels,
        }
    return states


def discover_warps(stock_bin:Path,rom:bytes,script:Path,save:Path,max_frame:int):
    args=[str(stock_bin),"--frames",str(max_frame),"--script",str(script),
          "--save",str(save),"--trace-map","1"]
    result=subprocess.run(args,input=rom,cwd=ROOT,capture_output=True,timeout=180)
    if result.returncode:raise RuntimeError("Stock map trace failed: "+result.stderr.decode(errors="replace")[-600:])
    events=[];previous=None
    for match in MAP_RE.finditer(result.stdout.decode("utf-8","replace")):
        frame,g,n=map(int,match.groups());current=(g,n)
        if previous is not None and current!=previous:events.append(frame)
        previous=current
    return events


def split_windows(events,start,end):
    """Warp-centered windows, non-overlapping; split to <=180 GBA frames."""
    windows=[]
    for event in events:
        a=max(start,event-85);b=min(end,event+94)
        if a>b:continue
        if windows and a<=windows[-1][1]+1:
            windows[-1]=(windows[-1][0],max(windows[-1][1],b))
        else:windows.append((a,b))
    return [(lo,min(hi,lo+179)) for a,b in windows
            for lo in range(a,b+1,180) for hi in [b]]


def run_test(args):
    width,height=args.viewport
    size=(width,height)
    path=args.output.resolve()
    path.mkdir(parents=True,exist_ok=False)
    rom=read_rom(ROOT/"Pokemon - Versione Smeraldo.gba")
    save_sha=hashlib.sha256(args.save.read_bytes()).hexdigest()
    script_sha=hashlib.sha256(args.script.read_bytes()).hexdigest()
    rom_sha=hashlib.sha256(rom).hexdigest()
    world=ROM(rom);maps_raw=read_maps(world);read_connections(world,maps_raw)
    maps={(m["group"],m["number"]):m for m in maps_raw}
    if args.auto_warp:
        transitions=discover_warps(args.stock_bin,rom,args.script,args.save,args.end)
        windows=split_windows(transitions,args.start,args.end)
        if not windows:raise RuntimeError("No actual stock-map change in requested interval")
    else:
        transitions=[]
        windows=[(a,min(args.end,a+179)) for a in range(args.start,args.end+1,180)]
    print("WINDOWS",windows,"WARP_FRAMES",transitions,flush=True)
    import os
    env=os.environ.copy()
    env["SDL_VIDEODRIVER"]="dummy";env["SDL_AUDIODRIVER"]="dummy"
    for k in ("SM_LIVE_BG","SM_INPUT_REPLAY_OUTPUT","SM_ZONE_NAV_FILE","SM_AUTO_TARGET"):
        env.pop(k,None)
    timeline=[];prev_world=None;last_mode=None
    cross_map=[];errors=[]
    for a,b in windows:
        count=b-a+1
        with tempfile.TemporaryDirectory(prefix="capture-",dir=path) as temp:
            directory=Path(temp)
            orig=directory/"stock.rgba";hd=directory/"hd.rgba";terrain=directory/"geography.rgba"
            common=["--frames",str(b),"--script",str(args.script),
                    "--save",str(args.save)]
            _,stock_log=run_capture(args.stock_bin,common,orig,240,160,a,1,count,
                    stock=True,rom=rom,env=env,cwd=ROOT)
            _,hd_log=run_capture(args.hd_bin,common+["--qa-stage",str(terrain)],
                    hd,width,height,a,1,count,stock=False,rom=rom,env=env,cwd=ROOT)
            states=parse_hd_states(hd_log)
            (path/f"log_{a}_{b}.txt").write_text(hd_log,encoding="utf-8")
            if list(sorted(states))!=list(range(a,b+1)) or any(
                    "geo" not in state for state in states.values()):
                raise RuntimeError("A sampled frame lacks state/terrain metadata")
            with orig.open("rb") as sa,hd.open("rb") as sh,terrain.open("rb") as sg:
                for frame in range(a,b+1):
                    raw_stock=sa.read(240*160*4)
                    raw_hd=sh.read(width*height*4)
                    raw_geo=sg.read(width*height*4)
                    if len(raw_stock)!=240*160*4 or len(raw_hd)!=width*height*4 or len(raw_geo)!=width*height*4:
                        raise RuntimeError("Truncated frame capture")
                    st=states[frame];geo=st["geo"]
                    stock_im=Image.frombytes("RGBA",(240,160),raw_stock)
                    hd_im=Image.frombytes("RGBA",size,raw_hd)
                    center,dialogue=compare_images(stock_im,hd_im,st["ui_top"],st["presentation"])
                    info={
                        "frame":frame,"mode":st["presentation"],
                        "map":[geo["group"],geo["number"]],
                        "camera":[geo["cx"],geo["cy"]],
                        "rgb_stock_mismatch":center+dialogue,
                        "offscreen_npcs_drawn":geo["npcs"],
                        "offscreen_npc_pixels":geo["npc_pixels"],
                    }
                    if center+dialogue:
                        errors.append({"type":"NATIVE_PARITY","frame":frame,"pixels":center+dialogue})
                    if last_mode is not None and last_mode!=st["presentation"]:
                        info["presentation_change"]=[last_mode,st["presentation"]]
                    last_mode=st["presentation"]
                    if geo["world"]:
                        current={"meta":geo,"stage":raw_geo,"size":size}
                        if prev_world is not None:
                            comp=compare_terrain(prev_world,current,maps)
                            if comp["status"]=="CHECKED" and comp["unstable"]:
                                event={"type":"GEOGRAPHIC_DISCONTINUITY",
                                       "frame_a":prev_world["meta"]["frame"],
                                       "frame_b":frame,**comp}
                                errors.append(event)
                                if len([e for e in errors if e["type"]=="GEOGRAPHIC_DISCONTINUITY"])<=args.max_images:
                                    prefix=f"anomaly_{frame:07}"
                                    stock_im.resize(size,Image.Resampling.NEAREST).save(path/(prefix+"_stock.png"))
                                    hd_im.save(path/(prefix+"_hd.png"))
                                    Image.frombytes("RGBA",size,raw_geo).convert("RGB").save(path/(prefix+"_terrain.png"))
                            if tuple(info["map"])!=(
                                    prev_world["meta"]["group"],prev_world["meta"]["number"]):
                                cross_map.append({"frame":frame,**comp})
                            info["terrain"]=comp
                        prev_world=current
                    timeline.append(info)
    if hashlib.sha256(args.save.read_bytes()).hexdigest()!=save_sha:
        raise RuntimeError("Read-only original save changed")
    if hashlib.sha256((ROOT/"Pokemon - Versione Smeraldo.gba").read_bytes()).hexdigest()!=rom_sha:
        raise RuntimeError("Original ROM changed")
    unreliable=[p for p in cross_map if p["status"]!="CHECKED" or
                 p.get("comparable_map_pixels",0)<100]
    result={
        "viewport":list(size),
        "status":"FAIL" if errors else ("INCOMPLETE" if unreliable or not cross_map else "PASS"),
        "original_rom_sha256":rom_sha,"original_save_sha256":save_sha,
        "input_replay_sha256":script_sha,"captured_frames":len(timeline),
        "map_transitions_in_stock":transitions,"windows":windows,
        "cross_map_checks":cross_map,
        "first_30_anomalies":errors[:30],"anomaly_count":len(errors),
        "npcs_drawn_frames":sum(t["offscreen_npcs_drawn"]>0 for t in timeline),
        "limitation":"Offscreen NPC presence is observed, not certified complete: "
                     "inactive/unloaded objects cannot be reconstructed without stock evidence.",
    }
    (path/"report.json").write_text(json.dumps(result,indent=2,ensure_ascii=False)+"\n")
    with (path/"timeline.jsonl").open("w",encoding="utf-8") as f:
        for item in timeline:f.write(json.dumps(item,ensure_ascii=False)+"\n")
    from html import escape
    rows="".join(
      "<tr><td>{}</td><td>{}</td><td>{}</td><td>{}</td><td>{}</td><td>{}</td></tr>".format(
       item["frame"],escape(str(item["map"])),item["mode"],
       item.get("terrain",{}).get("comparable_map_pixels","â€”"),
       item.get("terrain",{}).get("map_rgb_mismatches","â€”"),
       item["offscreen_npcs_drawn"])
      for item in timeline)
    summary=escape(json.dumps({k:v for k,v in result.items()
                               if k not in ("cross_map_checks","first_30_anomalies")},
                              indent=2,ensure_ascii=False))
    (path/"index.html").write_text(
      "<!doctype html><meta charset='utf-8'><title>Emerald HD Â· QA Torture</title>"
      "<style>body{background:#141414;color:#eee;font:14px system-ui;margin:30px}"
      "h1{color:#f60}table{border-collapse:collapse;width:100%}"
      "td,th{padding:6px 12px;text-align:left;border-bottom:1px solid #333}"
      "tr:hover{background:#252525}pre{white-space:pre-wrap}</style>"
      "<h1>Emerald HD â€” controllo frame per frame</h1><pre>"+summary+"</pre>"
      "<table><tr><th>Frame</th><th>Mappa</th><th>Scena</th>"
      "<th>Pixel geografici confrontati</th><th>Differenze</th>"
      "<th>NPC fuori visuale disegnati</th></tr>"+rows+"</table>",encoding="utf-8")
    print("RESULT",result["status"],"FRAMES",len(timeline),"ERR",len(errors),
          "CROSS_MAP",len(cross_map),"REPORT",path/"report.json",flush=True)
    return 1 if errors else 0 if result["status"]=="PASS" else 2


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--script",type=Path,required=True)
    parser.add_argument("--save",type=Path,required=True)
    parser.add_argument("--start",type=int,required=True)
    parser.add_argument("--end",type=int,required=True)
    parser.add_argument("--auto-warp",action="store_true",
                        help="Find *actual* stock map changes, sample each +-90 frames")
    parser.add_argument("--viewport",type=int,nargs=2,default=HD_SIZE,metavar=("WIDTH","HEIGHT"))
    parser.add_argument("--max-images",type=int,default=8)
    parser.add_argument("--output",type=Path,default=ROOT/"local-output/transition-torture"/
                        f"run-{datetime.now().strftime('%Y%m%d-%H%M%S')}")
    parser.add_argument("--hd-bin",type=Path,default=ROOT/
                        "local-build/bin/SmeraldoHD_World_HD.exe")
    parser.add_argument("--stock-bin",type=Path,default=ROOT/
                        "local-build/bin/mgba_local_scout.exe")
    args=parser.parse_args()
    args.script=args.script.resolve();args.save=args.save.resolve()
    args.hd_bin=args.hd_bin.resolve();args.stock_bin=args.stock_bin.resolve()
    if args.viewport not in ((960,640),[960,640],(480,320),[480,320]):
        parser.error("Supported viewports: 960 640 or 480 320")
    if args.start<1 or args.start>args.end or args.end>100000:
        parser.error("Invalid frame range")
    for name in ("script","save","hd_bin","stock_bin"):
        if not getattr(args,name).is_file():parser.error("Missing "+name)
    return run_test(args)


if __name__=="__main__":sys.exit(main())
