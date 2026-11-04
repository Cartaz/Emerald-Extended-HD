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



def connection_exit_candidates(source: dict, dest: dict, code: int,
                               offset: int, src_free: list[bool],
                               dst_free: list[bool]) -> list[tuple[int, int]]:
    """ROM-static boundary hypotheses, never evidence of a real transition.

    Coordinates obey the ORIGINAL MapConnection direction and offset rules,
    but dynamic scripts/NPCs, surf requirements and camera restrictions still
    require original mGBA gameplay. Require a free cell on BOTH sides.
    """
    sw, sh = source["width"], source["height"]
    tw, th = dest["width"], dest["height"]
    if (not 1 <= sw <= 160 or not 1 <= sh <= 160
        or not 1 <= tw <= 160 or not 1 <= th <= 160
        or len(src_free) != sw * sh or len(dst_free) != tw * th
        or type(offset) is not int or not -160 <= offset <= 160
        or code not in (1, 2, 3, 4)):
        raise ValueError("Invalid source/destination/offset connection geometry")
    candidates = []
    if code in (1, 2):  # south, north: offset shifts destination X
        sy = sh - 1 if code == 1 else 0
        ty = 0 if code == 1 else th - 1
        for x in range(max(0, offset), min(sw, offset + tw)):
            if src_free[sy * sw + x] and dst_free[ty * tw + x - offset]:
                candidates.append((x, sy))
    else:  # west, east: offset shifts destination Y
        sx = 0 if code == 3 else sw - 1
        tx = tw - 1 if code == 3 else 0
        for y in range(max(0, offset), min(sh, offset + th)):
            if src_free[y * sw + sx] and dst_free[(y - offset) * tw + tx]:
                candidates.append((sx, y))
    return candidates


def generate_zone_connections(rom_data: bytes, zone_id: str, output: Path) -> dict:
    """ROM-owned same-zone connection exit hints; no ROM byte leak."""
    from research.rom_audit import read_connections

    owned = {(int(m["group"]), int(m["number"])) for m in zone_inventory(zone_id)}
    rom = ROM(rom_data)
    maps = read_maps(rom)
    if len(maps) != 518:
        raise ValueError("Unexpected ROM map inventory")
    invalid = read_connections(rom, maps)
    if invalid:
        raise ValueError("BPEI connection graph has unverified map pointers")
    by_id = {(m["group"], m["number"]): m for m in maps}
    free = {}
    def static_free(key: tuple[int, int]) -> list[bool]:
        if key not in free:
            m = by_id[key]
            ptr = rom.ptr(m["layout"] + 12, align=2)
            free[key] = [((rom.u16(ptr + 2*i) >> 10) & 3) == 0
                         for i in range(m["width"] * m["height"])]
        return free[key]

    rows = ["group,number,dest_group,dest_number,direction,x,y\n"]
    counts = {}
    for source_id in sorted(owned):
        src = by_id[source_id]
        for edge in src["connections"]:
            dest_id = tuple(edge["dest"])
            if dest_id not in owned or dest_id == source_id:
                continue
            dest = by_id[dest_id]
            positions = connection_exit_candidates(
                src, dest, edge["code"], edge["offset"],
                static_free(source_id), static_free(dest_id)
            )
            counts[f"{source_id[0]}:{source_id[1]}->{dest_id[0]}:{dest_id[1]}"] = len(positions)
            for x, y in positions:
                rows.append(f"{source_id[0]},{source_id[1]},"
                            f"{dest_id[0]},{dest_id[1]},"
                            f"{edge['code']},{x},{y}\n")
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text("".join(rows), encoding="ascii")
    return {"zone": zone_id, "connection_exit_candidates": len(rows) - 1,
            "directed_links": len(counts), "nonempty_links": sum(n > 0 for n in counts.values()),
            "status": "ROM_STATIC_ONLY_NOT_YET_TRAVERSED"}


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
