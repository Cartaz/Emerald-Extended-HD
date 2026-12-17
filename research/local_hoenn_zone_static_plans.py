#!/usr/bin/env python3
"""Read-only collision/frontier/connection/warp planning for all 20 Hoenn zones.

These are static hypotheses from the user's local ROM, not runtime observations.
Never marks a map completed; never writes the ROM, save, screenshots or secrets.
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
from pathlib import Path
import sys

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT))
from research.fieldwork_zone_plan import generate_nav, generate_zone_connections
from research.fieldwork_zone_warp_plan import generate_zone_warp_candidates

EXPECTED_SHA1="1692db322400c3141c5de2db38469913ceb1f4d4"


def run(root:Path, out:Path)->dict:
    rom_path=root/"Pokemon - Versione Smeraldo.gba"
    raw=rom_path.read_bytes()
    if hashlib.sha1(raw).hexdigest()!=EXPECTED_SHA1:
        raise ValueError("Unrecognized original BPEI ROM; refusing static plans")
    zones=[]
    targets=[]
    for idx in range(1,21):
        zid=f"Z{idx:02d}"
        zone_dir=out/zid
        nav=generate_nav(raw,zid,zone_dir/"rom_static_navigation.csv")
        links=generate_zone_connections(raw,zid,zone_dir/"rom_static_connections.csv")
        warps=generate_zone_warp_candidates(raw,zid,zone_dir/"rom_static_warps.csv")
        zones.append(dict(zone=zid,map_count=len(nav["maps"]),
                          static_frontier_candidates=sum(m["static_frontier_candidates"] for m in nav["maps"]),
                          static_connection_exit_candidates=links["connection_exit_candidates"],
                          static_warp_approach_candidates=warps["static_approach_candidates"],
                          status="ROM_STATIC_ONLY_NOT_VISITED"))
        for m in nav["maps"]:
            targets.append(dict(zone=zid,**m))
        print(f"{zid}: {len(nav['maps'])} maps, "
              f"{zones[-1]['static_frontier_candidates']} static frontier candidates, "
              f"{links['connection_exit_candidates']} connection exits, "
              f"{warps['static_approach_candidates']} warp approaches",flush=True)
    ids=[m["map_id"] for m in targets]
    if len(ids)!=518 or len(set(ids))!=518:
        raise ValueError("Local zone planning does not cover all 518 unique map IDs")
    fields=("zone","map_id","width","height","static_frontier_candidates")
    out.mkdir(parents=True,exist_ok=True)
    with (out/"hoenn_518_static_frontier_targets.csv").open("w",encoding="utf-8-sig",newline="") as f:
        writer=csv.DictWriter(f,fieldnames=fields)
        writer.writeheader()
        for m in targets:writer.writerow(m)
    result=dict(rom_sha1=EXPECTED_SHA1,zones=zones,assigned_unique_maps=518,
                static_frontier_candidates=sum(m["static_frontier_candidates"] for m in targets),
                directed_connection_exit_candidates=sum(x["static_connection_exit_candidates"] for x in zones),
                static_warp_approach_candidates=sum(x["static_warp_approach_candidates"] for x in zones),
                actual_gameplay_movements=0,certified_perimeters=0,
                disclaimer="This is collision-derived ROM-static planning. It cannot prove reachable contours, authentic warps or actual mGBA gameplay.")
    (out/"hoenn_20_zone_static_plans_summary.json").write_text(
        json.dumps(result,ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
    return result


def main()->int:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--out",type=Path,
                   default=ROOT/"local-output/hoenn_518_2026_11_06/zone-plans")
    args=p.parse_args()
    result=run(ROOT,args.out)
    print(json.dumps({k:v for k,v in result.items() if k!="zones"},indent=2))
    return 0


if __name__=="__main__":
    raise SystemExit(main())
