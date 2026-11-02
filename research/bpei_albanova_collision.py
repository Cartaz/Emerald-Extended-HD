#!/usr/bin/env python3
"""Audit original BPEI ROM layout collision bits at unobserved fieldwork cells.

This is ROM-STATIC evidence only: no dynamic object/NPC collision, scripts,
doors, elevation mechanics, running game or path-reachability is validated.
The ROM is decrypted entirely in process memory from the Actions secret,
never written to disk. The output has no ROM graphics or private save.
"""
from __future__ import annotations

import argparse
import collections
import json
from pathlib import Path

if __package__ in (None, ""):
    import sys
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from research.rom_audit import ROM, read_maps

# pret/pokeemerald/include/global.fieldmap.h:
# Bits 0-9 metatile id; 10-11 collision; 12-15 elevation.
METATILE_ID_MASK = 0x03FF
COLLISION_MASK = 0x0C00
ELEVATION_MASK = 0xF000

def static_flags(block: int) -> dict[str, int]:
    if not 0 <= block <= 65535:
        raise ValueError("map block must be uint16")
    return {
        "metatile_id": block & METATILE_ID_MASK,
        "collision": (block & COLLISION_MASK) >> 10,
        "elevation": (block & ELEVATION_MASK) >> 12,
    }

def examine_map(rom: ROM, map_info: dict, candidates: list[list[int]]) -> dict:
    width, height = map_info["width"], map_info["height"]
    ptr = rom.ptr(map_info["layout"] + 12, align=2)
    examined, counts = [], collections.Counter()
    previous = set()
    for point in candidates:
        if (not isinstance(point, list) or len(point) != 2
            or any(type(x) is not int for x in point)):
            raise ValueError("invalid candidate coordinate")
        x, y = point
        if (x, y) in previous or not (0 <= x < width and 0 <= y < height):
            raise ValueError(f"duplicate or out-of-range coordinate: {point}")
        previous.add((x, y))
        flags = static_flags(rom.u16(ptr + 2 * (y * width + x)))
        counts[flags["collision"]] += 1
        examined.append({
            "x": x, "y": y,
            **flags,
            "status": "STATIC_ONLY_UNVERIFIED_IN_GAME",
        })
    return {"map_id": f"{map_info['group']}:{map_info['number']}",
            "candidates": examined,
            "collision_flag_counts": {str(i): counts[i] for i in range(4)},
            "candidate_count": len(examined),
            "complete": False}

def analyze(rom_bytes: bytes, frontier: dict) -> dict:
    rom = ROM(rom_bytes)
    original_maps = {
        (m["group"], m["number"]): m for m in read_maps(rom)
    }
    if len(original_maps) != 518:
        raise ValueError("BPEI inventory must contain 518 maps")
    findings = []
    for m in frontier["maps"]:
        group, number = map(int, m["map_id"].split(":"))
        info = original_maps[group, number]
        if m["width_metatiles"] != info["width"] or m["height_metatiles"] != info["height"]:
            raise ValueError("map dimensions do not match validated BPEI")
        result = examine_map(rom, info, m["candidate_tiles"])
        if len(result["candidates"]) != len(m["candidate_tiles"]):
            raise ValueError("candidate mismatch")
        findings.append(result)
    return {
        "method": "ROM_STATIC_original_BPEI_layout_collision_bits",
        "rom_sha1": "1692db322400c3141c5de2db38469913ceb1f4d4",
        "sources": [
            "pret/pokeemerald/include/global.fieldmap.h",
            "pret/pokeemerald/src/fieldmap.c",
            "osservazioni sul campo/albanova/frontiera_coordinate_2026_11_02.json",
        ],
        "map_count": len(findings),
        "candidate_count": sum(f["candidate_count"] for f in findings),
        "status": "STATIC_ONLY",
        "rules": "collision=0 is not proof of reachable movement; nonzero cannot rule out dynamic gameplay interactions; compare with stock runtime",
        "stock_runtime_steps_new": 0,
        "independent_mgba_parity": "NOT_DONE",
        "maps": findings,
    }

def main() -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--encrypted", type=Path, required=True)
    p.add_argument("--frontier", type=Path, required=True)
    p.add_argument("--output", type=Path, required=True)
    a = p.parse_args()
    frontier = json.loads(a.frontier.read_text(encoding="utf-8"))
    from research.secure_mgba_boot import verified_rom  # cryptography only needed in a private ROM run
    raw = verified_rom(a.encrypted)
    report = analyze(raw, frontier)
    a.output.parent.mkdir(parents=True, exist_ok=True)
    a.output.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n",
                        encoding="utf-8")
    print(f"Original BPEI static collision audit: {report['map_count']} maps, "
          f"{report['candidate_count']} cells. Runtime movement NOT tested.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
