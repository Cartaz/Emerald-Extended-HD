#!/usr/bin/env python3
"""Read-only original BPEI Fly-menu D-pad variation study.

Only one verified existing LEFT-button hold length changes. Each candidate
uses authentic normal buttons in stock mGBA from the same sealed 128 KiB save.
No fake map transitions, completion claims, ROM/save output, or cheats.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import tempfile

from research.secure_fly_menu_probe import (
    REPLAY, authentic_original_image, sanitize_runtime_map_changes
)
from research.zone_fieldwork_runner import (
    BIN_DIR, ROM_FILE, ROM_SHA1, SHARED_SAVE, parse_replay, safe_subprocess
)

# Baseline is FIRST to detect original replay divergence before probing variants.
LEFT_HOLDS = (100, 25, 40, 55, 70, 85, 115, 130, 150, 180)
LEFT_START = 11050
BASELINE_RELEASE = 11150
REPLAY_END = 12308
MAP_SNAPSHOT_FRAME = 12280
FINAL_FRAME = 16000


def make_replay_variant(original: list[tuple[int,int]], left_hold: int) -> list[tuple[int,int]]:
    """Change only a release event in an authentic normal-button Fly replay."""
    if (type(left_hold) is not int or left_hold not in LEFT_HOLDS
        or (LEFT_START, 32) not in original
        or (BASELINE_RELEASE, 0) not in original
        or (12300, 1) not in original or (REPLAY_END, 0) not in original):
        raise ValueError("Unverified Fly replay or left-button timing")
    source = [(f, mask) for f, mask in original if f <= REPLAY_END]
    if (source != sorted(source)
        or len({f for f, _ in source}) != len(source)
        or any(LEFT_START < f < 11650 and f != BASELINE_RELEASE
               for f, _ in source)):
        raise ValueError("Original directional replay interval is not isolated")
    events = [
        (LEFT_START + left_hold, 0) if (f, mask)==(BASELINE_RELEASE, 0)
        else (f,mask) for f,mask in source
    ]
    events.sort()
    if (len({f for f,_ in events}) != len(events)
        or not (LEFT_START < LEFT_START + left_hold < 11650)):
        raise ValueError("Fly replay variation overlaps another original input")
    return events


def landing_after_fly(changes: list[dict]) -> str | None:
    """Only an mGBA-observed map ID AFTER the original A input may qualify."""
    matches = [row["mapid"] for row in changes
               if row["frame"] > 12300 and row["frame"] <= FINAL_FRAME]
    return matches[0] if matches else None


def probe(output: Path) -> dict:
    from research.private_fieldwork_transport import decrypt_save
    from research.secure_mgba_boot import verified_rom

    if os.environ.get("GITHUB_ACTIONS") != "true":
        raise RuntimeError("BPEI access probes must run in authorized private Actions")
    if not (ROM_FILE.is_file() and SHARED_SAVE.is_file()
            and REPLAY.is_file() and (BIN_DIR/"mgba_sdl_world").is_file()):
        raise RuntimeError("Authenticated original ROM/save or mGBA runner absent")
    source = parse_replay(REPLAY)
    variants = [make_replay_variant(source, hold) for hold in LEFT_HOLDS]
    raw = verified_rom(ROM_FILE)
    if hashlib.sha1(raw).hexdigest() != ROM_SHA1:
        raise RuntimeError("BPEI ROM fingerprint mismatch")
    with tempfile.TemporaryDirectory(prefix="private_original_fly_variants_") as location:
        temp = Path(location)
        save = temp / "original_flash.sav"
        decrypt_save(save, sealed_path=SHARED_SAVE)
        if save.stat().st_size != 131072:
            raise RuntimeError("Noncanonical private original Flash128 length")
        env = {name: os.environ[name] for name in ("PATH","HOME","LANG","LC_ALL")
               if name in os.environ}
        env.update({"SDL_VIDEODRIVER": "dummy", "LD_LIBRARY_PATH":str(BIN_DIR)})
        evidence = []
        output.mkdir(parents=True, exist_ok=True)
        for hold, events in zip(LEFT_HOLDS, variants):
            script = temp / "original_joypad_variant.txt"
            script.write_text("".join(f"{frame} {mask}\n" for frame,mask in events),
                              encoding="ascii")
            prefix = temp / f"original_left_{hold:03d}"
            result = safe_subprocess(
                [str(BIN_DIR/"mgba_sdl_world"),
                 "--save",str(save),"--frames",str(FINAL_FRAME),
                 "--script",str(script),
                 "--snapshot",str(prefix),
                 "--snapshot-frame",str(MAP_SNAPSHOT_FRAME)],
                raw,env,timeout=260
            )
            if result.returncode:
                raise RuntimeError("Original stock mGBA joypad-only candidate rejected")
            rgba = Path(f"{prefix}_{MAP_SNAPSHOT_FRAME:06d}.rgba")
            if not rgba.is_file():
                raise RuntimeError("Missing true original Fly cursor image")
            image = authentic_original_image(rgba.read_bytes())
            rgba.unlink()
            png = output/f"fly_original_left_{hold:03d}.png"
            image.save(png,optimize=True)
            changes = sanitize_runtime_map_changes(result.stderr,FINAL_FRAME)
            landing = landing_after_fly(changes)
            if hold == 100 and landing != "0:9":
                raise RuntimeError("Original replay baseline did not land in known Albanova")
            evidence.append({
                "left_hold_frames":hold,
                "map_choice_original_frame": MAP_SNAPSHOT_FRAME,
                "original_frame_png":png.name,
                "original_frame_sha256":hashlib.sha256(png.read_bytes()).hexdigest(),
                "observed_original_map_changes":changes,
                "observed_landing_mapid":landing,
                "status": ("ORIGINAL_RUNTIME_MAP_CHANGE" if landing else
                           "NO_CONFIRMED_MAP_CHANGE"),
                "perimeter_claim":False,
            })
        del raw
        observed = sorted({e["observed_landing_mapid"] for e in evidence
                           if e["observed_landing_mapid"] is not None})
        report = {
            "status":"ORIGINAL_FLY_VARIANT_SURVEY_NOT_PERIMETER_FIELDWORK",
            "rom_sha1":ROM_SHA1,
            "original_core":"mGBA 0.10.5",
            "baseline_replay":REPLAY.name,
            "baseline_replay_sha256":hashlib.sha256(REPLAY.read_bytes()).hexdigest(),
            "vary_only_joypad_release_frame": BASELINE_RELEASE,
            "variants":evidence,
            "original_runtime_landing_mapids":observed,
            "new_mapids_relative_to_albanova":[s for s in observed if s!="0:9"],
            "map_completion_claims":0,
            "perimeter_screenshot_pairs":0,
            "note":"Only original normal-button Fly candidates; no new area is certified.",
        }
        (output/"result.json").write_text(
            json.dumps(report,ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
        return report


def main()->int:
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out",type=Path,required=True)
    a=parser.parse_args()
    try:
        report=probe(a.out)
        print("ORIGINAL_FLY_VARIANTS",
              json.dumps({"status":report["status"],
                          "candidates":len(report["variants"]),
                          "distinct_original_landings":report["original_runtime_landing_mapids"],
                          "certified_maps":0}))
        return 0
    except Exception as exc:
        print("ORIGINAL_FLY_VARIANTS",
              json.dumps({"status":"REJECTED_UNVERIFIED",
                          "error_type":type(exc).__name__}))
        return 1


if __name__=="__main__":
    raise SystemExit(main())
