#!/usr/bin/env python3
"""Original BPEI ObjectEventTemplate inventory, read-only and local-only.

Extracts ROM event definitions (positions, graphics ID, movement, hide flag).
An event template is NOT a spawned/visible NPC: game switches, scripts and
live ObjectEvents determine visibility and movement. No sprites are rendered.
Layouts and all pointers are verified against the authentic Italian ROM.
Reference: pret/pokeemerald/include/global.fieldmap.h, ObjectEventTemplate.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import struct
from pathlib import Path

from rom_audit import ROM, read_maps, load_rom, ITALIAN_SHA1

TEMPLATE_BYTES = 24
EVENTS_COUNT_MAX = 128


def extract_map_objects(rom: ROM, mapinfo: dict) -> dict:
    header = mapinfo["header"]
    event_ptr_raw = rom.u32(header + 4)
    details = {"map": f"{mapinfo['group']}:{mapinfo['number']}",
               "width": mapinfo["width"], "height": mapinfo["height"],
               "map_type": mapinfo["map_type"], "objects": []}
    if event_ptr_raw == 0:
        return details
    events = rom.ptr(header + 4)
    if len(rom.data) - events < 20:
        raise ValueError("MapEvents too close to end of ROM")
    count = rom.u8(events)
    if count > EVENTS_COUNT_MAX:
        raise ValueError("Implausible ObjectEventTemplate count")
    details["template_count"] = count
    if not count:
        return details
    first = rom.ptr(events + 4)
    if first + TEMPLATE_BYTES * count > len(rom.data):
        raise ValueError("ObjectEventTemplates extend beyond ROM")
    ids = set()
    for index in range(count):
        at = first + TEMPLATE_BYTES * index
        local = rom.u8(at)
        graphics = rom.u8(at + 1)
        kind = rom.u8(at + 2)
        x, y = struct.unpack_from("<hh", rom.data, at + 4)
        elevation = rom.u8(at + 8)
        movement = rom.u8(at + 9)
        movement_range = rom.u8(at + 10)
        flag_id = rom.u16(at + 0x14)
        if local in ids:
            raise ValueError(f"Duplicate localId {local}")
        ids.add(local)
        details["objects"].append({
            "local_id": local, "graphics_id": graphics,
            "kind": kind, "x": x, "y": y, "elevation": elevation,
            "movement_type": movement,
            "movement_range_x": movement_range & 15,
            "movement_range_y": movement_range >> 4,
            "flag_id": flag_id,
            "within_layout": 0 <= x < mapinfo["width"] and 0 <= y < mapinfo["height"],
            "visibility": "UNKNOWN_UNTIL_EMULATOR_RUNTIME",
            "source": "MapHeader.events.ObjectEventTemplate",
        })
    return details


def audit(rom_bytes: bytes, *, require_known_bpei: bool = True) -> dict:
    if require_known_bpei and hashlib.sha1(rom_bytes).hexdigest() != ITALIAN_SHA1:
        raise ValueError("Not the authenticated Italian BPEI ROM")
    rom = ROM(rom_bytes)
    maps = read_maps(rom)
    if require_known_bpei and len(maps) != 518:
        raise ValueError("Map inventory unexpected")
    records, errors = [], []
    for m in maps:
        try:
            records.append(extract_map_objects(rom, m))
        except (ValueError, IndexError, struct.error) as ex:
            errors.append({"map": f"{m['group']}:{m['number']}",
                           "error_type": type(ex).__name__})
    return {
        "schema": 1, "rom_sha1": hashlib.sha1(rom_bytes).hexdigest(),
        "map_count": len(maps),
        "maps_with_template_data": sum(len(x["objects"]) > 0 for x in records),
        "object_templates": sum(len(x["objects"]) for x in records),
        "errors": errors,
        "visibility_verified": 0,
        "runtime_spawned_verified": 0,
        "offscreen_npcs_rendered": 0,
        "interpretation": (
            "ROM definition only; flag, spawn, real position, animation, sprite,"
            " palette and engine culling MUST be read from original runtime."
        ),
        "maps": records,
    }


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--rom", type=Path, required=True)
    ap.add_argument("--output", type=Path)
    a = ap.parse_args()
    result = audit(load_rom(a.rom))
    if a.output:
        a.output.parent.mkdir(parents=True, exist_ok=True)
        if a.output.exists():
            raise FileExistsError("Refusing to overwrite earlier ROM object inventory")
        with a.output.open("x", encoding="utf-8") as file:
            json.dump(result, file, ensure_ascii=False, indent=2)
    print(json.dumps({
        **{k:v for k,v in result.items() if k!="maps"},
        "albanova": next((x for x in result["maps"] if x["map"]=="0:9"), None),
        "percorso101": next((x for x in result["maps"] if x["map"]=="0:16"), None)
    }, ensure_ascii=False))
    return int(bool(result["errors"]))


if __name__ == "__main__":
    raise SystemExit(main())
