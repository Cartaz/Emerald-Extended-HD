#!/usr/bin/env python3
"""Strict numeric-only original Italian BPEI warp access hypotheses.

A static warp is NOT evidence of gameplay access, actual movement, or HD parity.
Exports no commercial assets, ROM bytes, saves or keys.
"""
from __future__ import annotations

import struct
from pathlib import Path

from research.fieldwork_zone_plan import zone_inventory
from research.rom_audit import ROM, read_maps

MAX_EVENTS = 96  # Fail-closed map event sanity guard.


def read_warp_events(rom: ROM, maps: list[dict]) -> list[dict]:
    """Read Game Freak original MapEvents and eight-byte WarpEvent structs."""
    result = []
    for entry in maps:
        group, number = int(entry["group"]), int(entry["number"])
        width, height = int(entry["width"]), int(entry["height"])
        if not (1 <= width <= 160 and 1 <= height <= 160):
            raise ValueError("Untrusted map geometry")
        header = int(entry["header"])
        events_pointer = rom.u32(header + 4)
        if not events_pointer:
            continue
        events = rom.ptr(header + 4)
        if events + 20 > len(rom.data):
            raise ValueError("Original MapEvents header is truncated")
        count = rom.u8(events + 1)
        if count > MAX_EVENTS:
            raise ValueError("Implausible BPEI warp event count")
        if not count:
            continue
        warps = rom.ptr(events + 8)
        if warps + count * 8 > len(rom.data):
            raise ValueError("BPEI warp event list exceeds authenticated ROM")
        for index in range(count):
            at = warps + index * 8
            x, y, elevation, warp_id, dst_number, dst_group = struct.unpack_from(
                "<hhBBBB", rom.data, at)
            if not (0 <= x < width and 0 <= y < height):
                # Non-layout/dynamic positions cannot be a safe navigation goal.
                continue
            if dst_group >= 34 or dst_number >= 112:
                # Dynamic warp destinations: never invent a map target.
                continue
            result.append({
                "group": group, "number": number, "x": x, "y": y,
                "elevation": elevation, "warp_index": index,
                "warp_id": warp_id,
                "dest_group": dst_group, "dest_number": dst_number,
            })
    return result


def warp_approaches(warp: dict, width: int, height: int,
                    free: list[bool]) -> list[tuple[int, int, int]]:
    """Bounded cardinal joypad hypotheses for one REAL ROM MapEvents warp.

    A normal doorway triggers when entering its warp tile. Arrow-warp
    metatiles instead trigger when leaving the tile in a fixed direction
    (as documented in the original pokeemerald engine). A warp on an outer
    layout edge can therefore require pressing OUT from its own coordinate.
    That press is only an unverified hypothesis; original-core map ID changes
    alone prove any resulting transition.
    """
    if (not 1 <= width <= 160 or not 1 <= height <= 160
        or len(free) != width * height):
        raise ValueError("Untrusted source layout")
    x, y = int(warp["x"]), int(warp["y"])
    if not (0 <= x < width and 0 <= y < height):
        raise ValueError("Untrusted warp coordinate")
    choices: list[tuple[int, int, int]] = []
    if free[y * width + x]:
        # Direction enum: SOUTH=1, NORTH=2, WEST=3, EAST=4.
        # Never add speculative outside presses without a genuine warp event
        # at the last physical tile of the original ROM layout.
        if y == height - 1:
            choices.append((x, y, 1))
        if y == 0:
            choices.append((x, y, 2))
        if x == 0:
            choices.append((x, y, 3))
        if x == width - 1:
            choices.append((x, y, 4))
    approaches = ((x, y+1, 2), (x+1, y, 3),
                  (x-1, y, 4), (x, y-1, 1))
    choices.extend((ax, ay, direction) for ax, ay, direction in approaches
                   if 0 <= ax < width and 0 <= ay < height
                   and free[ay * width + ax])
    return choices


def generate_zone_warp_candidates(rom_data: bytes, zone: str,
                                  output: Path) -> dict:
    """Write ROM-static reachable-door hypotheses, NEVER player traces."""
    owned = {(int(m["group"]), int(m["number"])) for m in zone_inventory(zone)}
    rom = ROM(rom_data)
    maps = read_maps(rom)
    if len(maps) != 518:
        raise ValueError("Unexpected original Italian BPEI 518-map inventory")
    by_id = {(int(m["group"]), int(m["number"])): m for m in maps}
    lines = ["group,number,dest_group,dest_number,warp_index,x,y,"
             "approach_x,approach_y,direction,elevation\n"]
    distinct_warps = set()
    for warp in read_warp_events(rom, maps):
        source = (warp["group"], warp["number"])
        destination = (warp["dest_group"], warp["dest_number"])
        if (source not in owned or destination not in owned
            or source == destination or destination not in by_id):
            continue
        entry = by_id[source]
        width, height = entry["width"], entry["height"]
        ptr = rom.ptr(entry["layout"] + 12, align=2)
        free = [((rom.u16(ptr + 2*i) >> 10) & 3) == 0
                for i in range(width * height)]
        approaches = warp_approaches(warp, width, height, free)
        if not approaches:
            continue
        distinct_warps.add((source, warp["warp_index"]))
        for ax, ay, d in approaches:
            lines.append(f'{source[0]},{source[1]},'
                         f'{destination[0]},{destination[1]},'
                         f'{warp["warp_index"]},{warp["x"]},{warp["y"]},'
                         f'{ax},{ay},{d},{warp["elevation"]}\n')
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text("".join(lines), encoding="ascii")
    return {"zone": zone, "warp_events_with_approach": len(distinct_warps),
            "static_approach_candidates": len(lines)-1,
            "status": "ROM_STATIC_ONLY_NOT_YET_WARPED",
            "note": "This file is not a movement log, screenshot or verified warp."}
