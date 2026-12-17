#!/usr/bin/env python3
"""Fail-closed importer for ORIGINAL private GitHub Actions zone evidence.

Imports only actual same-frame perimeter PNG pairs and their signed-off trace
hashes into a NEW, zone-owned directory, with no overwrites. No ROM, plaintext
save, key, arbitrary ZIP content or historical bulk screenshot restoration.
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from research.viewport import ARCHIVED_HD_SIZES,native_box
import re
import shutil

from research.fieldwork_zone_plan import zone_inventory

STEP = re.compile(r"step_(\d{5})\.png\Z")
HEX = re.compile(r"[a-f0-9]{64}\Z")


def audit_and_install(source: Path, repo: Path, zone: str, run_id: int, *,
                      run_scoped: bool = False) -> dict:
    from PIL import Image

    inventory = zone_inventory(zone)
    allowed = {f'{m["group"]}-{m["number"]}': m["id"] for m in inventory}
    if not (type(run_id) is int and 0 < run_id < 10**13
            and type(run_scoped) is bool and source.is_dir() and repo.is_dir()):
        raise ValueError("Invalid private source artifact")
    actual_files = {p.relative_to(source).as_posix() for p in source.rglob("*") if p.is_file()}
    if any(p.is_symlink() for p in source.rglob("*")):
        raise ValueError("Symbolic links are forbidden in zone evidence")
    if "result.json" not in actual_files:
        raise ValueError("Missing canonical zone report")
    result = json.loads((source / "result.json").read_text())
    if (result.get("zone") != zone or result.get("map_count") != len(inventory)
        or result.get("map_completion_claims") != 0
        or result.get("status") not in ("IN_PROGRESS", "NO_CONFIRMED_MOVEMENT",
                                       "BLOCKED_START_OR_NO_ACCESS")):
        raise ValueError("Untrusted zone identity, status or completion claims")
    if result.get("rom_code") != "BPEI":
        raise ValueError("Original Italian ROM not authenticated")
    # A sample PASS is NOT an exhaustive stock or HD verification.
    stock = result.get("stock_independent_parity") or {}
    if result.get("retained_perimeter_pairs", 0) and stock.get("status") != "PASS":
        raise ValueError("Screenshot evidence lacks passing independent stock samples")

    actual_maps = result.get("maps", [])
    if (not isinstance(actual_maps, list) or len(actual_maps) != len(inventory) or
        {m.get("mapid") for m in actual_maps} != set(allowed.values()) or
        len({m.get("mapid") for m in actual_maps}) != len(inventory)):
        raise ValueError("Zone artifact must enumerate every distinct owned map")
    # A new authenticated visit to the SAME physical map must be archived
    # under its own run, not overwrite or merge earlier evidence/traces.
    dest_root = repo / "osservazioni sul campo" / f"zone-{zone}"
    if run_scoped:
        dest_root = dest_root / "runs" / f"run-{run_id}"
    copied = {}
    total_moves = total_pairs = observed_maps = 0
    for item in result.get("maps", []):
        key = item.get("mapid")
        if not isinstance(key, str):
            raise ValueError("Missing source map ID")
        map_dir = key.replace(":", "-")
        if allowed.get(map_dir) != key or item.get("complete") is not False:
            raise ValueError("Non-owned or falsely complete source map")
        step_count = item.get("trace_steps", 0)
        if not isinstance(step_count, int) or step_count < 0:
            raise ValueError("Invalid trace count")
        if step_count == 0:
            continue
        observed_maps += 1
        prefix = source / "maps" / map_dir
        trace = prefix / "tracciato.csv"
        manifest = prefix / "manifest.json"
        if not trace.is_file() or not manifest.is_file():
            raise ValueError("Missing original map trace or manifest")
        rm = json.loads(manifest.read_text())
        if rm.get("mapid") != key or rm.get("complete") is not False:
            raise ValueError("Untrusted map manifest identity")
        with trace.open(newline="", encoding="utf-8") as f:
            rows = list(csv.DictReader(f))
        if len(rows) != step_count or rm.get("trace_steps") != step_count:
            raise ValueError("Incomplete original trace")
        seen = set()
        expected_png = {}
        for index, row in enumerate(rows, 1):
            if (int(row["global_step"]) != index or
                (int(row["group"]), int(row["number"])) !=
                tuple(map(int, key.split(":"))) or
                row["source"] != "actual_original_BPEI_mGBA_EWRAM_movement" or
                row["kind"] != "position_change"):
                raise ValueError("Trace contains non-original or non-owned movement")
            x, y = int(row["x"]), int(row["y"])
            if x < 0 or y < 0:
                raise ValueError("Invalid traced coordinate")
            orig_hash, hd_hash = row["sha256_originale"], row["sha256_hd"]
            if bool(orig_hash) != bool(hd_hash):
                raise ValueError("Partial screenshot hash pairing")
            if not orig_hash:
                continue
            if (x, y) in seen:
                raise ValueError("Duplicate perimeter screenshot coordinate")
            seen.add((x, y))
            for mode, sha, dimensions in (
                ("originale", orig_hash, (240, 160)),
                ("hd", hd_hash, ARCHIVED_HD_SIZES)
            ):
                if not HEX.fullmatch(sha):
                    raise ValueError("Invalid screenshot hash")
                name = f"step_{index:05d}.png"
                path = prefix / mode / name
                if not path.is_file():
                    raise ValueError("Missing original screenshot pair")
                data = path.read_bytes()
                if hashlib.sha256(data).hexdigest() != sha:
                    raise ValueError("Original PNG SHA-256 differs from trace")
                im = Image.open(io.BytesIO(data))
                if im.format != "PNG" or (im.size not in dimensions if mode=="hd" else im.size != dimensions):
                    raise ValueError("Invalid lossless original PNG dimensions")
                im.load()
                expected_png[(mode, name)] = im.convert("RGBA")
            if (expected_png[("hd", name)].crop(native_box(expected_png[("hd", name)].size)).tobytes()
                != expected_png[("originale", name)].tobytes()):
                raise ValueError("Pixel-perfect original viewport mismatch")
        real_png = {p.relative_to(prefix).as_posix()
                    for p in prefix.rglob("*.png") if p.is_file()}
        expected = {f"{mode}/{name}" for mode, name in expected_png}
        if real_png != expected or len(expected) != 2 * len(seen):
            raise ValueError("Extraneous, missing or duplicated screenshot")
        if rm.get("perimeter_screenshot_pairs") != len(seen):
            raise ValueError("Invalid map screenshot count")
        total_moves += step_count
        total_pairs += len(seen)
        for p in [trace, manifest, *sorted(prefix.rglob("*.png"))]:
            relative = p.relative_to(source).as_posix()
            dest = dest_root / relative.removeprefix("maps/")
            if dest.exists():
                raise ValueError("Original fieldwork evidence would be overwritten")
            copied[dest] = p

    if (not copied or total_moves != result.get("actual_movements") or
        total_pairs != result.get("retained_perimeter_pairs") or
        observed_maps != result.get("observed_maps")):
        raise ValueError("Aggregate counts do not match original evidence")
    expected_files = {"result.json"} | {
        p.relative_to(source).as_posix() for p in copied.values()
    }
    if actual_files != expected_files:
        raise ValueError("Unknown or unverified files in private zone artifact")
    dest_report = (repo / "docs" / "fieldwork-results" / zone /
                   f"run-{run_id}.json")
    if dest_report.exists():
        raise ValueError("Previous zone report already exists; never replace it")
    # Only now that the *whole* input was validated, write files.
    for dest, src in copied.items():
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(src, dest)
    dest_report.parent.mkdir(parents=True, exist_ok=True)
    dest_report.write_text(json.dumps(result, indent=2, ensure_ascii=False) + "\n")
    return {"zone": zone, "run_id": run_id, "visited_maps": observed_maps,
            "movement_rows": total_moves, "perimeter_pairs": total_pairs,
            "files_written": len(copied) + 1, "run_scoped": run_scoped,
            "status": "EVIDENCE_IMPORTED_NOT_CERTIFIED"}


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--source", type=Path, required=True)
    p.add_argument("--repo", type=Path, required=True)
    p.add_argument("--zone", required=True)
    p.add_argument("--run-id", type=int, required=True)
    p.add_argument("--run-scoped", action="store_true",
                   help="archive all map traces and PNGs in zone-Zxx/runs/run-ID")
    a = p.parse_args()
    print(json.dumps(audit_and_install(
        a.source, a.repo, a.zone, a.run_id, run_scoped=a.run_scoped),
                     ensure_ascii=False))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
