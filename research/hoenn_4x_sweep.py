#!/usr/bin/env python3
"""ROM-only conservative 480x320 coverage sweep of all 518 Italian Emerald maps.

Requires personal verified BPEI ROM, never writes graphics, ROM data or saves.
Uses standard library only. Includes impassable tile centers; this is an UPPER
BOUND of visual gaps, not reachable camera coordinates or a terrain-fill plan.

For geographic zone attribution, provide --zone-map with the independently
generated 860x423 grayscale G01..G16 PNG. Pillow is needed ONLY for that option.
"""
from __future__ import annotations

import argparse
import csv
import json
from collections import Counter, deque
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from research.viewport import HD_W,HD_H

from rom_audit import ROM, audit_graph, connection_delta, load_rom, read_connections, read_maps

VIEW_W, VIEW_H = HD_W//16, HD_H//16
HALF_W, HALF_H = VIEW_W//2, VIEW_H//2
BORDER = 7                     # original decorative pattern (finite policy)
TYPE_OUTDOOR = {"CITY", "TOWN", "ROUTE", "OCEAN_ROUTE"}
ZONE_NAMES = {
    1: "Nord-ovest roccioso", 2: "Ceneri del nord",
    3: "Deserto settentrionale", 4: "Pendici vulcaniche",
    5: "Foresta pluviale settentrionale", 6: "Foresta pluviale orientale",
    7: "Ovest continentale", 8: "Arcipelago di Bluruvia",
    9: "Sud-ovest terrestre", 10: "Pianure centrali",
    11: "Corridoio centro-sud", 12: "Costa orientale boscosa",
    13: "Mare nord-orientale", 14: "Mare orientale centrale",
    15: "Mare sud-orientale", 16: "Rotte oceaniche meridionali",
}


def place_local(by_id: dict, root: tuple[int, int],
                bbox: tuple[int, int, int, int] | None = None):
    """Map-relative XY in original 16px metatiles, first path wins in cycles."""
    positions = {root: (0, 0)}
    q = deque([root])
    conflicts = 0
    while q:
        key = q.popleft()
        source = by_id[key]
        sx, sy = positions[key]
        for edge in source["connections"]:
            other = tuple(edge["dest"])
            if other not in by_id:
                continue
            dx, dy = connection_delta(source, by_id[other], edge)
            xy = sx + dx, sy + dy
            if bbox is not None:
                x0, y0, x1, y1 = bbox
                target = by_id[other]
                x, y = xy
                if (x + target["width"] + BORDER <= x0 or
                    y + target["height"] + BORDER <= y0 or
                    x - BORDER >= x1 or y - BORDER >= y1):
                    continue
            if other in positions:
                if positions[other] != xy:
                    conflicts += 1
            else:
                positions[other] = xy
                q.append(other)
    return positions, conflicts


def add_rect(mask: bytearray, mw: int, mh: int,
             x: int, y: int, w: int, h: int, value: int) -> None:
    x0, y0 = max(0, x), max(0, y)
    x1, y1 = min(mw, x + w), min(mh, y + h)
    if x0 >= x1 or y0 >= y1:
        return
    for yy in range(y0, y1):
        base = yy * mw
        for xx in range(x0, x1):
            i = base + xx
            if mask[i] < value:
                mask[i] = value


def mask_for_map(by_id: dict, key: tuple[int, int]):
    m = by_id[key]
    w, h = m["width"], m["height"]
    mw, mh = w + 2 * HALF_W, h + 2 * HALF_H
    placed, conflicts = place_local(
        by_id, key, (-HALF_W, -HALF_H, w + HALF_W, h + HALF_H))
    mask = bytearray(mw * mh)
    for dest, (x, y) in placed.items():
        d = by_id[dest]
        add_rect(mask, mw, mh,
                 x + HALF_W - BORDER, y + HALF_H - BORDER,
                 d["width"] + 2 * BORDER, d["height"] + 2 * BORDER, 1)
    for dest, (x, y) in placed.items():
        d = by_id[dest]
        add_rect(mask, mw, mh, x + HALF_W, y + HALF_H,
                 d["width"], d["height"], 2)
    return mask, mw, mh, placed, conflicts


def prefix_for_value(mask: bytearray, w: int, h: int, value: int):
    """Rectangular summed-area table, no NumPy dependency."""
    p = [0] * ((w + 1) * (h + 1))
    stride = w + 1
    for y in range(h):
        row = 0
        for x in range(w):
            row += mask[y * w + x] == value
            p[(y + 1) * stride + x + 1] = p[y * stride + x + 1] + row
    return p


def rectsum(p, w: int, x: int, y: int, dx: int = VIEW_W, dy: int = VIEW_H):
    stride = w + 1
    return (p[(y + dy)*stride + (x + dx)] - p[y*stride + (x + dx)]
            - p[(y + dy)*stride + x] + p[y*stride + x])


def sweep_map(by_id: dict, key: tuple[int, int]) -> dict:
    m = by_id[key]
    width, height = m["width"], m["height"]
    mask, cols, rows, placed, conflicts = mask_for_map(by_id, key)
    black = prefix_for_value(mask, cols, rows, 0)
    border = prefix_for_value(mask, cols, rows, 1)
    count = misses = sum_missing = sum_border = 0
    min_missing, max_missing = VIEW_W*VIEW_H, 0
    center_missing = center_border = -1
    for y in range(height):
        for x in range(width):
            gap = rectsum(black, cols, x, y)
            edge = rectsum(border, cols, x, y)
            count += 1
            misses += gap > 0
            sum_missing += gap
            sum_border += edge
            min_missing = min(min_missing, gap)
            max_missing = max(max_missing, gap)
            if x == width//2 and y == height//2:
                center_missing, center_border = gap, edge
    return {
        "group": key[0], "number": key[1], "map_type": m["map_type"],
        "width": width, "height": height, "camera_centers_checked": count,
        "connected_layouts_in_envelope": len(placed),
        "connection_conflicts": conflicts,
        "center_unresolved_metatiles": center_missing,
        "center_border_metatiles": center_border,
        "min_unresolved": min_missing, "max_unresolved": max_missing,
        "mean_unresolved": round(sum_missing / count, 2),
        "mean_rom_border": round(sum_border / count, 2),
        "centers_with_missing": misses,
        "centers_with_full_coverage": count - misses,
    }


def main_atlas(by_id: dict):
    positions, conflicts = place_local(by_id, (0, 0))
    xs = [x for x, _ in positions.values()]
    ys = [y for _, y in positions.values()]
    lo_x, lo_y = min(xs), min(ys)
    hi_x = max(x + by_id[k]["width"] for k,(x,y) in positions.items())
    hi_y = max(y + by_id[k]["height"] for k,(x,y) in positions.items())
    width, height = hi_x - lo_x + 60, hi_y - lo_y + 40
    provenance = bytearray(width * height)
    envelope = bytearray(width * height)
    for key, (x, y) in positions.items():
        m = by_id[key]
        x += HALF_W-lo_x
        y += HALF_H-lo_y
        add_rect(provenance, width, height, x-BORDER, y-BORDER,
                 m["width"]+BORDER*2, m["height"]+BORDER*2, 1)
        add_rect(envelope, width, height, x-HALF_W, y-HALF_H,
                 m["width"]+2*HALF_W, m["height"]+2*HALF_H, 1)
    for key, (x, y) in positions.items():
        m = by_id[key]
        add_rect(provenance, width, height, x+HALF_W-lo_x, y+HALF_H-lo_y,
                 m["width"], m["height"], 2)
    counts = Counter()
    for p,e in zip(provenance,envelope):
        if e:
            counts[p] += 1
    return {
        "maps": len(positions), "cycle_conflicts": conflicts,
        "tile_canvas": [width,height], "envelope_metatiles": sum(counts.values()),
        "layout_metatiles": counts[2], "rom_border_metatiles": counts[1],
        "unresolved_metatiles": counts[0],
        "unresolved_pct": round(100*counts[0]/sum(counts.values()),2)
    }


def sweep(rom: ROM):
    maps=read_maps(rom)
    invalid=read_connections(rom,maps)
    if invalid or len(maps)!=518:
        raise ValueError("Incorrect BPEI map table or connections")
    by_id={(m["group"],m["number"]):m for m in maps}
    individual=[sweep_map(by_id,k) for k in sorted(by_id)]
    groups={}
    for typ in sorted({r["map_type"] for r in individual}):
        rr=[r for r in individual if r["map_type"]==typ]
        groups[typ]={
          "maps":len(rr),
          "camera_centers":sum(x["camera_centers_checked"] for x in rr),
          "positions_with_missing":sum(x["centers_with_missing"] for x in rr),
          "mean_missing_metatiles":round(
            sum(x["mean_unresolved"]*x["camera_centers_checked"] for x in rr)/
            sum(x["camera_centers_checked"] for x in rr),2)
        }
    result={
      "method":f"{HD_W}x{HD_H}, {VIEW_W}x{VIEW_H} metatiles, every tile-aligned center including inaccessible tiles",
      "interpretation":"CONSERVATIVE UPPER BOUND, NOT camera-reachable or walkable tiles",
      "rom_border_metatiles":BORDER,
      "total_maps":len(individual),
      "camera_centers_checked":sum(r["camera_centers_checked"] for r in individual),
      "map_types":groups,
      "main_geographic_component":main_atlas(by_id),
      "note":"Indoor black may be intentional. No graphical ROM assets are stored."
    }
    return individual,result


def main(argv=None):
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--rom",type=Path,required=True)
    p.add_argument("--output",type=Path,required=True)
    args=p.parse_args(argv)
    import hashlib
    from rom_audit import ITALIAN_SHA1
    data=load_rom(args.rom)
    if hashlib.sha1(data).hexdigest()!=ITALIAN_SHA1:
        raise ValueError("Input not the known Italian Emerald BPEI ROM")
    individual,report=sweep(ROM(data))
    args.output.mkdir(parents=True,exist_ok=True)
    with (args.output/"hoenn_518_map_sweep.csv").open("w",encoding="utf-8",newline="") as handle:
        writer=csv.DictWriter(handle,fieldnames=list(individual[0]))
        writer.writeheader()
        writer.writerows(individual)
    (args.output/"hoenn_4x_sweep_summary.json").write_text(
        json.dumps(report,ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
    print(json.dumps(report,ensure_ascii=False,indent=2))


if __name__=="__main__":
    main()
