#!/usr/bin/env python3
"""Quantify the observed off-screen HD content in authentic field captures.

Does not assert correctness of off-screen pixels, collision or stock fidelity.
Opaque black is unresolved/background and may be expected by map geometry.
"""
from __future__ import annotations
import argparse
import json
from pathlib import Path
from PIL import Image, ImageChops, ImageStat

ROOT=Path("osservazioni sul campo/albanova")
ROIS={"north":(0,0,960,240),"south":(0,400,960,640),
      "west":(0,240,360,400),"east":(600,240,960,400)}

def nonblack_fraction(im:Image.Image,roi:tuple[int,int,int,int])->float:
    channels=im.crop(roi).convert("RGB").split()
    merged=ImageChops.lighter(ImageChops.lighter(channels[0],channels[1]),channels[2])
    nonblack=merged.point(lambda p:255 if p else 0)
    return round(ImageStat.Stat(nonblack).mean[0]/255,6)

def audit():
    data={"method":"actual_private_BPEI_screenshot_HD_margins","not_independent_stock_fidelity":True,
          "center_crop":(360,240,600,400),"maps":[]}
    for mid in ("0-9","0-16"):
        folder=ROOT/mid
        if not (folder/"manifest.json").exists():continue
        manifest=json.loads((folder/"manifest.json").read_text())
        records=[]
        for n in manifest["screenshot_global_steps"]:
            filename=folder/"hd"/f"step_{int(n):05d}.png"
            if not filename.exists():raise RuntimeError(f"Missing archived HD perimeter photo {filename}")
            with Image.open(filename) as pic:
                if pic.size!=(960,640):raise RuntimeError("Unexpected HD capture dimensions")
                record={"step":n,**{name:nonblack_fraction(pic,roi) for name,roi in ROIS.items()}}
            records.append(record)
        summary={"map_id":mid,"same_frame_hd_pairs":len(records),"areas":{},
                 "not_a_map_completion_or_parity_claim":True}
        for name in ROIS:
            vals=[row[name] for row in records]
            summary["areas"][name]={
                "min_nonblack_fraction":min(vals) if vals else None,
                "max_nonblack_fraction":max(vals) if vals else None,
                "mean_nonblack_fraction":round(sum(vals)/len(vals),6) if vals else None,
                "fully_black_samples":sum(v==0 for v in vals),
            }
        summary["sample_values"]=records
        data["maps"].append(summary)
    return data

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--output",type=Path,required=True)
    a=p.parse_args()
    result=audit()
    a.output.parent.mkdir(parents=True,exist_ok=True)
    a.output.write_text(json.dumps(result,indent=2)+"\n")
    for m in result["maps"]:
        print(f"{m['map_id']}: {m['same_frame_hd_pairs']} authentic HD frames, "
              "offscreen nonblack fraction", {k:v["mean_nonblack_fraction"]
              for k,v in m["areas"].items()})
if __name__=="__main__":main()
