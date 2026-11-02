#!/usr/bin/env python3
"""ROM-static walkability hints for real fieldwork; never substitutes live collision."""
from __future__ import annotations
import collections
import json
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from research.secure_mgba_boot import verified_rom
from research.rom_audit import ROM,read_maps

def main():
    rom=ROM(verified_rom(Path("encrypted-data/emerald_bpei_romzip_v1.aesgcm")))
    maps={(a["group"],a["number"]):a for a in read_maps(rom)}
    target=[(0,9),(0,16),(0,10),(1,0),(1,1),(1,2),(1,3),(1,4)]
    output={"method":"validated_BPEI_rom_static_collision_flag_only_NOT_VERIFIED_RUNTIME",
            "game_code":"BPEI","maps":[],"caveats":["Collision bit 0 does not ensure actual traversability","Static flags do not include NPCs, scripts, warps or dynamic modes","The player must confirm every route by in-game movement"]}
    for group,number in target:
        a=maps[(group,number)]
        w,h=a["width"],a["height"]
        offset=rom.ptr(a["layout"]+12,align=2)
        flags=[[((rom.u16(offset+2*(y*w+x))>>10)&3) for x in range(w)] for y in range(h)]
        walkable=[[x,y] for y in range(h) for x in range(w) if flags[y][x]==0]
        output["maps"].append({"id":f"{group}:{number}","dimensions":[w,h],
                               "flags":flags,"flag_zero_locations":walkable,
                               "legend":"0=layout collision flag clear; 1-3=flag set (not a live movement test)"})
    p=Path("docs/QA_BPEI_ROUTE101_ROM_COLLISION_HINTS_2026_11_02.json")
    p.write_text(json.dumps(output,indent=2)+"\n",encoding="utf-8")
    print("Static-only BPEI layout check, 8 maps, no gameplay completion.")
if __name__=="__main__":main()
