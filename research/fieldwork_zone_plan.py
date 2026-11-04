#!/usr/bin/env python3
"""Generate an ephemeral collision-derived outer-frontier plan for a BPEI zone.

The bitmaps are ROM-static navigation hints. They never imply player reachability
or completion and do not contain image pixels or the original ROM bytes.
"""
from __future__ import annotations

import json
from collections import deque
from pathlib import Path
from research.rom_audit import ROM, read_maps

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "docs/fieldwork-zones/manifest.json"


def zone_inventory(zone_id: str, manifest_path: Path = MANIFEST) -> list[dict]:
    if not (isinstance(zone_id, str) and len(zone_id) == 3
            and zone_id.startswith("Z") and zone_id[1:].isdigit()
            and 1 <= int(zone_id[1:]) <= 20):
        raise ValueError("Zone must be Z01..Z20")
    document = json.loads(manifest_path.read_text(encoding="utf-8"))
    if document.get("map_count") != 518 or len(document.get("zones", [])) != 20:
        raise ValueError("Unexpected BPEI 518-map manifest")
    matching = [z for z in document["zones"] if z["id"] == zone_id]
    if len(matching) != 1 or matching[0]["map_count"] != len(matching[0]["maps"]):
        raise ValueError("Invalid zone ownership")
    ids = [item["id"] for item in matching[0]["maps"]]
    if len(ids) != len(set(ids)):
        raise ValueError("Duplicate zone map")
    return matching[0]["maps"]


def outside_frontier(free: list[bool], width: int, height: int) -> list[bool]:
    """Only outer perimeter / ROM-solid components connected to the layout edge."""
    if not (1 <= width <= 160 and 1 <= height <= 160 and len(free) == width * height):
        raise ValueError("Invalid layout dimensions")
    exterior = bytearray(len(free))
    queue = deque()
    for y in range(height):
        for x in range(width):
            i = y * width + x
            if not free[i] and (x == 0 or y == 0 or x == width-1 or y == height-1):
                exterior[i] = 1
                queue.append(i)
    while queue:
        at = queue.popleft()
        x, y = at % width, at // width
        for nx, ny in ((x-1, y), (x+1, y), (x, y-1), (x, y+1)):
            if 0 <= nx < width and 0 <= ny < height:
                ni = ny * width + nx
                if not free[ni] and not exterior[ni]:
                    exterior[ni] = 1
                    queue.append(ni)
    goals = [False] * len(free)
    for y in range(height):
        for x in range(width):
            i = y * width + x
            if not free[i]:
                continue
            if x in (0, width-1) or y in (0, height-1):
                goals[i] = True
            else:
                goals[i] = any(exterior[ny * width + nx]
                               for nx, ny in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)))
    return goals


def generate_nav(rom_data: bytes, zone_id: str, output: Path) -> dict:
    assignments = zone_inventory(zone_id)
    rom = ROM(rom_data)
    headers = {(m["group"], m["number"]): m for m in read_maps(rom)}
    if len(headers) != 518:
        raise ValueError("Unexpected ROM map inventory")
    lines = ["group,number,width,height,free_bits,frontier_bits\n"]
    summary = []
    for item in assignments:
        group, number = int(item["group"]), int(item["number"])
        if item["id"] != f"{group}:{number}":
            raise ValueError("Invalid map ID")
        m = headers[group, number]
        width, height = m["width"], m["height"]
        ptr = rom.ptr(m["layout"] + 12, align=2)
        free = [((rom.u16(ptr + 2*i) >> 10) & 3) == 0
                for i in range(width * height)]
        goals = outside_frontier(free, width, height)
        lines.append(f"{group},{number},{width},{height},"
                     + "".join("1" if c else "0" for c in free)
                     + "," + "".join("1" if c else "0" for c in goals) + "\n")
        summary.append({"map_id": item["id"], "width": width, "height": height,
                        "static_frontier_candidates": sum(goals)})
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text("".join(lines), encoding="ascii")
    return {"zone": zone_id, "maps": summary, "status": "STATIC_ONLY",
            "note": "Reachability and screenshot provenance require actual mGBA movement."}
