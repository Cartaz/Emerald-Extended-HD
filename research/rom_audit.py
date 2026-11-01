#!/usr/bin/env python3
"""Read-only Gen III GBA map metadata audit, focused on Italian Emerald BPEI.

No proprietary ROM, tiles or palettes are included. A local .gba or .zip input
is mandatory. This tool deliberately does *not* infer the graphics of map borders
from their numeric IDs.
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import struct
import zipfile
from collections import Counter, deque
from pathlib import Path

BASE = 0x08000000
ITALIAN_SHA1 = "1692db322400c3141c5de2db38469913ceb1f4d4"
BPEI_GROUP_TABLE = 0x4832BC
MAP_TYPES = {0:"NONE",1:"TOWN",2:"CITY",3:"ROUTE",4:"UNDERGROUND",5:"UNDERWATER",6:"OCEAN_ROUTE",7:"UNKNOWN",8:"INDOOR",9:"SECRET_BASE"}
DIRECTIONS = {1:"south",2:"north",3:"west",4:"east"}
OPPOSITES = {1:2,2:1,3:4,4:3}


def load_rom(path: Path) -> bytes:
    if path.suffix.lower() != ".zip":
        return path.read_bytes()
    with zipfile.ZipFile(path) as archive:
        entries = [x for x in archive.infolist() if not x.is_dir() and x.filename.lower().endswith(".gba")]
        if len(entries) != 1 or entries[0].file_size > 32 * 1024 * 1024:
            raise ValueError("ZIP must contain one GBA ROM, at most 32 MiB")
        return archive.read(entries[0])


class ROM:
    def __init__(self, data: bytes, *, require_bpei: bool = True):
        if len(data) < 0xC0 or (require_bpei and data[0xAC:0xB0] != b"BPEI"):
            raise ValueError("Input is not a BPEI Italian Emerald GBA ROM")
        self.data = data

    def u8(self, offset: int) -> int:
        return self.data[offset]

    def u16(self, offset: int) -> int:
        return struct.unpack_from("<H", self.data, offset)[0]

    def u32(self, offset: int) -> int:
        return struct.unpack_from("<I", self.data, offset)[0]

    def i32(self, offset: int) -> int:
        return struct.unpack_from("<i", self.data, offset)[0]

    def ptr(self, offset: int, *, align: int = 4) -> int:
        value = self.u32(offset) - BASE
        if not (0 <= value < len(self.data) and value % align == 0):
            raise ValueError(f"Invalid GBA ROM pointer at 0x{offset:X}")
        return value


def read_maps(rom: ROM, *, table: int = BPEI_GROUP_TABLE, groups: int = 34) -> list[dict]:
    starts = [rom.ptr(table + 4 * i) for i in range(groups)]
    if starts != sorted(starts) or len(set(starts)) != len(starts):
        raise ValueError("Map group pointer table is not strictly increasing")
    result = []
    for group, start in enumerate(starts):
        end = starts[group+1] if group+1 < groups else table
        if not start < end:
            raise ValueError("Invalid map group bounds")
        for number, at in enumerate(range(start, end, 4)):
            try:
                header = rom.ptr(at)
                layout = rom.ptr(header)
                width, height = rom.u32(layout), rom.u32(layout+4)
                if not (1 <= width <= 160 and 1 <= height <= 160):
                    break
                rom.ptr(layout+8)
                blocks = rom.ptr(layout+12)
                if blocks + 2*width*height > len(rom.data):
                    break
                kind = rom.u8(header+23)
                if kind not in MAP_TYPES:
                    break
            except (ValueError, IndexError, struct.error):
                break
            result.append({"group":group,"number":number,"header":header,"layout":layout,
                           "width":width,"height":height,"map_type":MAP_TYPES[kind],
                           "connections":[]})
    return result


def read_connections(rom: ROM, maps: list[dict]) -> list[dict]:
    by_id = {(m["group"],m["number"]):m for m in maps}
    invalid = []
    for map_ in maps:
        hdr = map_["header"]
        if rom.u32(hdr+12) == 0:
            continue
        try:
            block = rom.ptr(hdr+12)
            count = rom.u32(block)
            if count > 64:
                raise ValueError("Implausible connection count")
            items = rom.ptr(block+4)
            if items + 12*count > len(rom.data):
                raise ValueError("Out-of-range connections")
            for i in range(count):
                at = items+12*i
                direction = rom.u8(at)
                if direction not in DIRECTIONS:
                    continue
                destination = (rom.u8(at+8),rom.u8(at+9))
                offset = rom.i32(at+4)
                if destination not in by_id:
                    invalid.append({"source":[map_["group"],map_["number"]],"dest":destination})
                    continue
                map_["connections"].append({"direction":DIRECTIONS[direction],"code":direction,
                                            "offset":offset,"dest":destination})
        except (ValueError, IndexError, struct.error) as ex:
            invalid.append({"source":[map_["group"],map_["number"]],"error":str(ex)})
    return invalid


def connection_delta(current: dict, target: dict, edge: dict) -> tuple[int,int]:
    """MapConnection offset and dimensions are in 16px metatile units."""
    d, off = edge["code"], edge["offset"]
    dx = off if d in (1,2) else current["width"] if d == 4 else -target["width"]
    dy = off if d in (3,4) else current["height"] if d == 1 else -target["height"]
    return dx,dy


def audit_graph(maps: list[dict]) -> dict:
    by_id = {(m["group"],m["number"]):m for m in maps}
    positions, components, discrepancies, missing_inverse = {}, [], [], []
    with_edges = [k for k,m in by_id.items() if m["connections"]]
    for start in with_edges:
        if start in positions:
            continue
        q = deque([start]); positions[start]=(0,0); component=[]
        while q:
            key=q.popleft(); component.append(key)
            src=by_id[key]; sx,sy=positions[key]
            for edge in src["connections"]:
                target = tuple(edge["dest"])
                dest = by_id[target]
                dx,dy=connection_delta(src,dest,edge)
                expected=(sx+dx,sy+dy)
                reciprocal=any(tuple(x["dest"]) == key and x["code"] == OPPOSITES[edge["code"]]
                               for x in dest["connections"])
                if not reciprocal:
                    missing_inverse.append({"source":key,"dest":target,"direction":edge["direction"]})
                if target not in positions:
                    positions[target]=expected; q.append(target)
                elif positions[target]!=expected:
                    discrepancies.append({"source":key,"dest":target,"placed":positions[target],
                                          "required":expected,"difference_metatiles":
                                          [expected[0]-positions[target][0],expected[1]-positions[target][1]]})
        components.append(component)
    return {"components":sorted([len(x) for x in components],reverse=True),
            "positions":len(positions),"cycle_discrepancies":discrepancies,
            "missing_reciprocals":missing_inverse}


def audit(path: Path, *, table: int = BPEI_GROUP_TABLE, groups: int = 34) -> tuple[list[dict],dict]:
    raw=load_rom(path)
    rom=ROM(raw)
    sha=hashlib.sha1(raw).hexdigest()
    if table == BPEI_GROUP_TABLE and sha != ITALIAN_SHA1:
        raise ValueError("This tool requires the known BPEI ROM fingerprint for default offsets")
    maps=read_maps(rom,table=table,groups=groups)
    invalid=read_connections(rom,maps)
    graph=audit_graph(maps)
    report={"sha1":sha,"code":"BPEI","map_count":len(maps),
            "map_types":dict(sorted(Counter(m["map_type"] for m in maps).items())),
            "planar_connections":sum(len(m["connections"]) for m in maps),
            "invalid_connections":invalid,"graph":graph}
    return maps,report


def main(argv=None) -> int:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--rom",type=Path,required=True)
    p.add_argument("--output",type=Path,required=True,help="Output directory")
    p.add_argument("--group-table",type=lambda s:int(s,0),default=BPEI_GROUP_TABLE)
    p.add_argument("--groups",type=int,default=34)
    args=p.parse_args(argv)
    maps,report=audit(args.rom,table=args.group_table,groups=args.groups)
    args.output.mkdir(parents=True,exist_ok=True)
    (args.output/"map_report.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    with (args.output/"map_inventory.csv").open("w",newline="",encoding="utf-8") as f:
        writer=csv.writer(f)
        writer.writerow(("group","number","map_type","width_metatiles","height_metatiles","header_hex","layout_hex","connection_count"))
        for m in maps:
            writer.writerow((m["group"],m["number"],m["map_type"],m["width"],m["height"],
                             f"0x{m['header']:X}",f"0x{m['layout']:X}",len(m["connections"])))
    print(json.dumps({k:v for k,v in report.items() if k!="graph"},indent=2))
    print("Connection graph:", report["graph"]["components"],
          "discrepancies:",len(report["graph"]["cycle_discrepancies"]))
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
