#!/usr/bin/env python3
"""Read-only preflight for Gen III Flash saves and GBASTATE snapshots.

No save data or ROM is changed, and no private payload is logged.
"""
import argparse
import gzip
import json
import struct
import zipfile
from collections import Counter
from pathlib import Path

SECTOR_BYTES = 4096
SECTION_BYTES = 3968
MAGIC = 0x08012025
MAX_INPUT = 2 * 1024 * 1024


def sector_checksum(data):
    if len(data) != SECTION_BYTES:
        raise ValueError("expected 3968 bytes")
    total = sum(struct.unpack("<992I", data)) & 0xFFFFFFFF
    return ((total & 0xFFFF) + (total >> 16)) & 0xFFFF


def inspect_sav(data):
    out = {"kind": "gba_flash_save", "length": len(data),
           "canonical_flash128": len(data) == 131072, "sectors": [],
           "complete_latest_generation": False}
    valid = []
    for index in range(min(len(data), 131072) // SECTOR_BYTES):
        sector = data[index * SECTOR_BYTES:(index + 1) * SECTOR_BYTES]
        section_id, checksum, signature, counter = struct.unpack_from(
            "<HHII", sector, 0xFF4)
        ok = (signature == MAGIC and section_id < 14
              and sector_checksum(sector[:SECTION_BYTES]) == checksum)
        out["sectors"].append({
            "slot": index,
            "section_id": section_id if signature == MAGIC else None,
            "counter": counter if signature == MAGIC else None,
            "signature_valid": signature == MAGIC, "checksum_valid": ok})
        if ok:
            valid.append((counter, section_id))
    generations = sorted({c for c, _ in valid}, reverse=True)
    for c in generations:
        if {sid for ctr, sid in valid if ctr == c} == set(range(14)):
            out["complete_latest_generation"] = (c == generations[0])
            out["complete_generation_counter"] = c
            break
    out["valid_sector_count"] = len(valid)
    out["counter_distribution"] = {
        str(k): v for k, v in sorted(Counter(c for c, _ in valid).items())}
    out["warnings"] = []
    if len(data) != 131072:
        out["warnings"].append("noncanonical_flash128; do_not_modify_original")
    if not out["complete_latest_generation"]:
        out["warnings"].append("latest_generation_incomplete_or_missing")
    return out


def inspect_state(data):
    out = {"kind": "emulator_snapshot", "length": len(data),
           "recognized_header": False}
    if data.startswith(b"GBASTATE") and len(data) >= 28:
        out.update({"recognized_header": True, "signature": "GBASTATE",
                    "header_version": int.from_bytes(data[8:12], "big"),
                    "game_code": data[24:28].decode("ascii", "replace"),
                    "compatible_with_mgba": "unverified"})
    else:
        out["warning"] = "unrecognized_state_header"
    return out


def inspect_path(path):
    path = Path(path)
    if path.stat().st_size > MAX_INPUT:
        raise ValueError("input size exceeds sanity limit")
    if zipfile.is_zipfile(path):
        with zipfile.ZipFile(path) as z:
            files = [i for i in z.infolist() if not i.is_dir()]
            if len(files) != 1 or files[0].file_size > MAX_INPUT:
                raise ValueError("ZIP must have exactly one small file")
            with z.open(files[0]) as f:
                data = f.read(MAX_INPUT + 1)
        wrapper = "zip"
    elif path.suffix == ".gz":
        with gzip.open(path) as f:
            data = f.read(MAX_INPUT + 1)
        wrapper = "gzip"
    else:
        data = path.read_bytes()
        wrapper = "raw"
    if len(data) > MAX_INPUT:
        raise ValueError("uncompressed input exceeds sanity limit")
    result = inspect_state(data) if data.startswith(b"GBASTATE") else inspect_sav(data)
    result["container"] = wrapper
    result["name"] = path.name
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("files", nargs="+")
    args = parser.parse_args()
    for name in args.files:
        try:
            print(json.dumps(inspect_path(name), ensure_ascii=False))
        except (OSError, ValueError, zipfile.BadZipFile, EOFError) as exc:
            print(json.dumps({"name": Path(name).name, "error": str(exc)}))


if __name__ == "__main__":
    main()
