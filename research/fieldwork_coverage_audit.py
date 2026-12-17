#!/usr/bin/env python3
"""Audit perimeter-only screenshot pairs and full historical movement traces.

Checks archived evidence, NOT game mechanics, real collision boundaries,
independent mGBA parity or completion. Frontier = possible test, not walkable.
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from research.viewport import ARCHIVED_HD_SIZES,native_box


def load_inventory(path: Path) -> dict[tuple[int, int], tuple[int, int]]:
    with path.open(encoding="utf-8-sig", newline="") as f:
        rows = list(csv.DictReader(f))
    index = {}
    for row in rows:
        key = int(row["group"]), int(row["number"])
        if key in index:
            raise ValueError(f"duplicate map in ROM inventory: {key}")
        index[key] = int(row["width_metatiles"]), int(row["height_metatiles"])
    return index


def audit(root: Path, inventory: dict, *, pixel_check: bool = False) -> dict:
    if pixel_check:
        from PIL import Image
    result = {"method": "archival_evidence_only", "maps": [],
              "totals": {"maps": 0, "steps": 0, "unique_tiles": 0, "pairs_checked": 0},
              "complete_maps": 0, "independent_stock_pixel_comparison": "NOT_DONE",
              "errors": []}
    for log in sorted(root.rglob("tracciato.csv")):
        folder = log.parent
        ident = folder.name.split("-")
        if len(ident) != 2 or any(not x.isdecimal() for x in ident):
            result["errors"].append(f"Unexpected map folder: {folder}")
            continue
        group, number = map(int, ident)
        if (group, number) not in inventory:
            result["errors"].append(f"Not found in ROM inventory: {group}:{number}")
            continue
        width, height = inventory[group, number]
        with log.open(encoding="utf-8-sig", newline="") as f:
            rows = list(csv.DictReader(f))
        visited, last_in_session, seen_global = set(), {}, set()
        map_errors = []
        screenshot_steps = None
        runtime_frontier_evidence = False
        permitted_frontiers = set()
        manifest_path = folder / "manifest.json"
        if manifest_path.is_file():
            with manifest_path.open(encoding="utf-8") as fh:
                manifest = json.load(fh)
            permitted_frontiers = {tuple(pt) for pt in manifest.get("frontier_candidates", [])}
            if "screenshot_global_steps" in manifest:
                selected = manifest["screenshot_global_steps"]
                if not isinstance(selected, list) or any(type(n) is not int or n <= 0 for n in selected) or len(selected) != len(set(selected)):
                    map_errors.append("invalid screenshot_global_steps allowlist")
                    screenshot_steps = set()
                else:
                    screenshot_steps = set(selected)
            elif {"mapid", "trace_steps", "perimeter_screenshot_pairs"} <= manifest.keys():
                # The current authenticated zone observer records EVERY actual
                # movement but only PNGs at ROM-static exterior-frontier tiles.
                # It does not emit the legacy screenshot_global_steps allowlist.
                # Recognize this schema ONLY in the zone-specific evidence
                # namespace, and derive the exact PNG allowlist from paired
                # trace hashes. Never silently downgrade legacy traces.
                runtime_frontier_evidence = True
                zone_folder = folder.parent
                is_direct = (zone_folder.name.startswith("zone-Z")
                             and len(zone_folder.name) == len("zone-Z01")
                             and zone_folder.name[6:].isdigit()
                             and 1 <= int(zone_folder.name[6:]) <= 20)
                is_run_scoped = (
                    zone_folder.name.startswith("run-")
                    and zone_folder.name[4:].isdigit()
                    and 0 < int(zone_folder.name[4:]) < 10**13
                    and zone_folder.parent.name == "runs"
                    and zone_folder.parent.parent.name.startswith("zone-Z")
                    and len(zone_folder.parent.parent.name) == len("zone-Z01")
                    and zone_folder.parent.parent.name[6:].isdigit()
                    and 1 <= int(zone_folder.parent.parent.name[6:]) <= 20
                )
                if not (is_direct or is_run_scoped):
                    map_errors.append("runtime zone evidence outside zone-owned directory")
                if (manifest.get("mapid") != f"{group}:{number}" or
                    manifest.get("trace_steps") != len(rows) or
                    manifest.get("complete") is not False or
                    manifest.get("status") != "IN_PROGRESS"):
                    map_errors.append("runtime zone manifest does not match verified trace")
                screenshot_steps = set()
                coords_with_images = set()
                for row in rows:
                    lo = row.get("sha256_originale", "")
                    hi = row.get("sha256_hd", "")
                    if bool(lo) != bool(hi):
                        map_errors.append("runtime trace has unpaired PNG hashes")
                    if lo or hi:
                        try:
                            step = int(row["global_step"])
                            pos = (int(row["x"]), int(row["y"]))
                            if pos in coords_with_images:
                                map_errors.append("duplicate runtime frontier screenshot position")
                            coords_with_images.add(pos)
                            screenshot_steps.add(step)
                        except (KeyError, TypeError, ValueError):
                            map_errors.append("invalid runtime screenshot trace row")
                if (type(manifest.get("perimeter_screenshot_pairs")) is not int or
                    len(screenshot_steps) != manifest.get("perimeter_screenshot_pairs") or
                    len(coords_with_images) != len(screenshot_steps)):
                    map_errors.append("runtime frontier screenshot count mismatch")
                if any(row.get("source") != "actual_original_BPEI_mGBA_EWRAM_movement"
                       for row in rows):
                    map_errors.append("runtime zone trace has unverified provenance")
        for row_index, row in enumerate(rows, 1):
            try:
                n = int(row["global_step"])
                x, y = int(row["x"]), int(row["y"])
                frame = int(row["frame"])
                session = row["session"]
                local_step = int(row["step"])
                if int(row["group"]) != group or int(row["number"]) != number:
                    raise ValueError("map identity mismatch")
                if not (0 <= x < width and 0 <= y < height):
                    raise ValueError(f"position ({x},{y}) outside {width}x{height}")
                if row["kind"] != "position_change":
                    raise ValueError("non-movement record in step trace")
                if n in seen_global:
                    raise ValueError(f"duplicate global_step={n}")
                seen_global.add(n)
                if session in last_in_session:
                    prev_local, px, py, prev_frame = last_in_session[session]
                    if local_step != prev_local + 1:
                        raise ValueError("nonsequential session step")
                    if abs(px - x) + abs(py - y) != 1:
                        raise ValueError("non-adjacent position change in same session")
                    if frame <= prev_frame:
                        raise ValueError("frame did not advance")
                last_in_session[session] = (local_step, x, y, frame)
                visited.add((x, y))
                if screenshot_steps is not None:
                    if n not in screenshot_steps:
                        continue  # Keep all movement metadata; no interior PNG required.
                    if (x not in (0, width - 1) and y not in (0, height - 1)
                        and not (group == 1 and number in (0, 1, 2, 3, 4) and y == 2)
                        and (x,y) not in permitted_frontiers
                        and not runtime_frontier_evidence):
                        raise ValueError("retained screenshot not at ROM border or northern accessible wall inset")
                stem = f"step_{n:05d}.png"
                original = folder / "originale" / stem
                hd = folder / "hd" / stem
                for kind, path in (("originale", original), ("hd", hd)):
                    if not path.is_file():
                        raise ValueError(f"missing {kind} image: {stem}")
                    expected = row["sha256_" + kind]
                    if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
                        raise ValueError(f"SHA-256 mismatch {kind}: {stem}")
                if pixel_check:
                    with Image.open(original) as lo, Image.open(hd) as hi:
                        if lo.size != (240, 160) or hi.size not in ARCHIVED_HD_SIZES:
                            raise ValueError(f"unexpected screenshot dimensions: {stem}")
                        if lo.convert("RGBA").tobytes() != hi.crop(native_box(hi.size)).convert("RGBA").tobytes():
                            raise ValueError(f"HD center differs from original: {stem}")
                result["totals"]["pairs_checked"] += 1
            except (KeyError, ValueError, OSError) as exc:
                map_errors.append(f"row {row_index}: {exc}")
        if seen_global != set(range(1, len(rows) + 1)):
            map_errors.append("noncontiguous global_step sequence")
        if screenshot_steps is not None:
            if not screenshot_steps.issubset(seen_global):
                map_errors.append("screenshot allowlist references missing trace steps")
            for kind in ("originale", "hd"):
                actual = {p.name for p in (folder / kind).glob("step_*.png")}
                expected = {f"step_{n:05d}.png" for n in screenshot_steps}
                if actual != expected:
                    map_errors.append(f"unexpected/missing {kind} PNG vs screenshot allowlist: {sorted(actual ^ expected)}")
        outer = sorted((x, y) for x, y in visited
                       if x in (0, width - 1) or y in (0, height - 1))
        frontier = set()
        for x, y in visited:
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < width and 0 <= ny < height and (nx, ny) not in visited:
                    frontier.add((nx, ny))
        record = {"id": f"{group}:{number}", "area": folder.parent.name,
                  "dimensions": [width, height], "steps": len(rows),
                  "unique_tiles": len(visited),
                  "retained_screenshot_pairs": len(screenshot_steps) if screenshot_steps is not None else len(rows),
                  "screenshot_policy": ("authentic_rom_static_frontier_not_physically_certified"
                                        if runtime_frontier_evidence else
                                        "perimeter_only" if screenshot_steps is not None
                                        else "legacy_all_steps"),
                  "outer_rectangle_observed": len(outer),
                  "outer_rectangle_total": 2 * (width + height) - 4,
                  "neighbor_probe_candidates": len(frontier),
                  "probe_coordinates": [list(p) for p in sorted(frontier)],
                  "status": "IN_PROGRESS", "physical_perimeter_complete": False,
                  "errors": map_errors}
        result["maps"].append(record)
        result["errors"].extend(f"{group}:{number}: {e}" for e in map_errors)
        result["totals"]["steps"] += len(rows)
        result["totals"]["unique_tiles"] += len(visited)
    result["totals"]["maps"] = len(result["maps"])
    return result


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__)
    repo = Path(__file__).resolve().parent.parent
    p.add_argument("--root", type=Path, default=repo / "osservazioni sul campo")
    p.add_argument("--inventory", type=Path,
                   default=repo / "data/Inventario_518_mappe_ROM_italiana.csv")
    p.add_argument("--pixel-check", action="store_true",
                   help="check dimensions and same-instant central crop with Pillow")
    p.add_argument("--output", type=Path)
    args = p.parse_args()
    report = audit(args.root, load_inventory(args.inventory),
                   pixel_check=args.pixel_check)
    document = json.dumps(report, ensure_ascii=False, indent=2) + "\n"
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(document, encoding="utf-8")
    else:
        print(document)
    return int(bool(report["errors"]))


if __name__ == "__main__":
    raise SystemExit(main())
