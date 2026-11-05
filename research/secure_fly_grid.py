#!/usr/bin/env python3
"""Original-only Hoenn Fly destinations by genuine BPEI region-map joypad.

The upstream city grid is an input HYPOTHESIS, never a forced map warp.
Stock mGBA confirms each observed map ID after the vanilla A button. ROM,
Flash, keys and raw framebuffers stay inside authorized private Actions.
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

# Authenticated BPEI screenshot frame 10800: original Fly cursor "PARCO LOTTA".
ORIGINAL_CURSOR = (22, 12)
# Vanilla pret/pokeemerald region_map_sections.json pinned revision
# 731ad5bfd6e6f265508d0efcca0ba42f9dcf5881. Original in-game coordinates
# remain hypotheses until the resulting mGBA map change is actually observed.
TOWN_TARGETS = (
    ("LittlerootTown", 4, 11, "Z01"),  # mandatory original-game calibration
    ("OldaleTown", 4, 9, "Z01"),
    ("PetalburgCity", 1, 9, "Z02"),
    ("RustboroCity", 0, 5, "Z03"),
    ("DewfordTown", 2, 14, "Z04"),
    ("SlateportCity", 8, 10, "Z05"),
    ("MauvilleCity", 8, 6, "Z06"),
    ("VerdanturfTown", 4, 6, "Z06"),
    ("FallarborTown", 3, 0, "Z07"),
    ("LavaridgeTown", 5, 3, "Z08"),
    ("FortreeCity", 12, 0, "Z09"),
    ("LilycoveCity", 18, 3, "Z11"),
    ("MossdeepCity", 24, 5, "Z12"),
    ("SootopolisCity", 21, 7, "Z13"),
    ("EverGrandeCity", 27, 8, "Z15"),
    ("PacifidlogTown", 17, 10, "Z16"),
)
# Vanilla input masks in mgba_sdl_world.c: 64 UP, 128 DOWN, 32 LEFT, 16 RIGHT.
GRID_ORIGIN_FRAME = 11050
PULSE_PERIOD = 12
PULSE_DOWN_FRAMES = 1
A_BUTTON_FRAME = 12300
A_RELEASE_FRAME = 12308
CHOICE_SNAPSHOT_FRAME = 12280
RUN_END_FRAME = 16000
MENU_OPEN_END_FRAME = 10360


def city_coordinates(name: str) -> tuple[int,int,str]:
    matching = [(x,y,zone) for n,x,y,zone in TOWN_TARGETS if n==name]
    if len(matching)!=1:
        raise ValueError("Unknown original Hoenn city target")
    return matching[0]


def grid_route(x: int, y: int, origin: tuple[int,int]=ORIGINAL_CURSOR)->list[int]:
    """One ordinary direction mask per step; no pixels or memory map edits."""
    if (type(x) is not int or type(y) is not int
        or not 0<=x<=27 or not 0<=y<=15 or origin!=ORIGINAL_CURSOR):
        raise ValueError("Invalid original region-map grid target")
    ox,oy=origin
    return ([32]*max(ox-x,0)+[16]*max(x-ox,0)
            +[64]*max(oy-y,0)+[128]*max(y-oy,0))


def build_grid_replay(source: list[tuple[int,int]], name: str)->list[tuple[int,int]]:
    x,y,_=city_coordinates(name)
    if (not source or source!=sorted(source)
        or len({fr for fr,_ in source})!=len(source)
        or (10350,1) not in source or (MENU_OPEN_END_FRAME,0) not in source
        or (GRID_ORIGIN_FRAME,32) not in source
        or (A_BUTTON_FRAME,1) not in source
        or (A_RELEASE_FRAME,0) not in source):
        raise ValueError("Missing exact original verified BPEI Fly replay")
    prefix=[(fr,mask) for fr,mask in source if fr<=MENU_OPEN_END_FRAME]
    if prefix[-1]!=(MENU_OPEN_END_FRAME,0):
        raise ValueError("Original Fly-menu opening is not stable")
    path=grid_route(x,y)
    events=prefix.copy()
    for index,mask in enumerate(path):
        frame=GRID_ORIGIN_FRAME+PULSE_PERIOD*index
        events.extend(((frame,mask),(frame+PULSE_DOWN_FRAMES,0)))
    if events[-1][0]>=CHOICE_SNAPSHOT_FRAME:
        raise ValueError("Too many grid steps before original selection frame")
    events.extend(((A_BUTTON_FRAME,1),(A_RELEASE_FRAME,0)))
    if events!=sorted(events) or len({fr for fr,_ in events})!=len(events):
        raise ValueError("Generated original joypad events are invalid")
    return events


def first_real_landing(changes: list[dict])->str|None:
    """A source-independent observed original mGBA map change after Fly A."""
    observed=[r["mapid"] for r in changes
              if A_BUTTON_FRAME<r["frame"]<=RUN_END_FRAME]
    return observed[0] if observed else None


def run_grid(output:Path)->dict:
    from research.private_fieldwork_transport import decrypt_save
    from research.secure_mgba_boot import verified_rom

    if os.environ.get("GITHUB_ACTIONS")!="true":
        raise RuntimeError("Original BPEI Fly tests only in authorized private Actions")
    if not all(p.is_file() for p in (ROM_FILE,SHARED_SAVE,REPLAY,BIN_DIR/"mgba_sdl_world")):
        raise RuntimeError("Original encrypted ROM/save/replay/pinned emulator unavailable")
    source=parse_replay(REPLAY)
    plans=[(name,zone,build_grid_replay(source,name))
           for name,_,_,zone in TOWN_TARGETS]
    raw=verified_rom(ROM_FILE)
    if hashlib.sha1(raw).hexdigest()!=ROM_SHA1:
        raise RuntimeError("Untrusted BPEI original ROM identity")
    with tempfile.TemporaryDirectory(prefix="auth_original_bpei_city_grid_") as work:
        root=Path(work)
        save=root/"original_private_flash.sav"
        decrypt_save(save,sealed_path=SHARED_SAVE)
        if save.stat().st_size!=131072:
            raise RuntimeError("Invalid original sealed Flash128")
        env={k:os.environ[k] for k in ("PATH","HOME","LANG","LC_ALL") if k in os.environ}
        env.update({"SDL_VIDEODRIVER":"dummy","LD_LIBRARY_PATH":str(BIN_DIR)})
        output.mkdir(parents=True,exist_ok=True)
        observations=[]
        for name,zone,events in plans:
            replay=root/"original_dpad_replay.txt"
            replay.write_text("".join(f"{fr} {mask}\n" for fr,mask in events),encoding="ascii")
            prefix=root/("fly_grid_"+name)
            result=safe_subprocess(
                [str(BIN_DIR/"mgba_sdl_world"),"--save",str(save),
                 "--frames",str(RUN_END_FRAME),"--script",str(replay),
                 "--snapshot",str(prefix),
                 "--snapshot-frame",str(CHOICE_SNAPSHOT_FRAME)],
                raw,env,timeout=260)
            if result.returncode:
                raise RuntimeError("Pinned original BPEI grid input execution failed")
            frame=Path(f"{prefix}_{CHOICE_SNAPSHOT_FRAME:06d}.rgba")
            if not frame.is_file():
                raise RuntimeError("Original Fly map-choice frame missing")
            original=authentic_original_image(frame.read_bytes())
            frame.unlink()
            screenshot=output/f"fly_grid_{name}.png"
            original.save(screenshot,optimize=True)
            map_changes=sanitize_runtime_map_changes(result.stderr,RUN_END_FRAME)
            landing=first_real_landing(map_changes)
            # The first verified original action MUST reproduce the earlier
            # original Albanova landing, otherwise STOP without claims.
            if name=="LittlerootTown" and landing!="0:9":
                report={
                    "status":"GRID_CALIBRATION_REJECTED",
                    "source_city":name,
                    "expected_original_map":"0:9",
                    "observed_original_map":landing,
                    "map_completion_claims":0,
                    "perimeter_screenshot_pairs":0,
                    "screenshot":screenshot.name,
                    "screenshot_sha256":hashlib.sha256(screenshot.read_bytes()).hexdigest(),
                }
                (output/"result.json").write_text(
                    json.dumps(report,ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
                raise RuntimeError("Original BPEI grid baseline did not reach Albanova")
            observations.append({
                "target_name":name,"target_zone_hypothesis":zone,
                "grid":list(city_coordinates(name)[:2]),
                "normal_joypad_press_count":sum(1 for fr,mask in events
                                               if fr>=GRID_ORIGIN_FRAME and mask not in (0,1)),
                "replay_input_sha256":hashlib.sha256(replay.read_bytes()).hexdigest(),
                "menu_frame":CHOICE_SNAPSHOT_FRAME,
                "menu_original_png":screenshot.name,
                "menu_original_sha256":hashlib.sha256(screenshot.read_bytes()).hexdigest(),
                "actual_original_map_changes":map_changes,
                "actual_landing_mapid":landing,
                "status":("OBSERVED_ORIGINAL_MAP_CHANGE" if landing
                          else "NO_CONFIRMED_ORIGINAL_LANDING"),
            })
        del raw
        report={
            "status":"ORIGINAL_BPEI_FLY_GRID_PROBES_NOT_PERIMETER_FIELDWORK",
            "rom_sha1":ROM_SHA1,
            "pinned_original_mgba":"0.10.5",
            "original_replay_sha256":hashlib.sha256(REPLAY.read_bytes()).hexdigest(),
            "original_ui_selection_source":"observed PARCO LOTTA at frame 10800",
            "map_section_source_revision":"731ad5bfd6e6f265508d0efcca0ba42f9dcf5881",
            "observations":observations,
            "distinct_observed_original_landings":sorted({x["actual_landing_mapid"]
                                                          for x in observations
                                                          if x["actual_landing_mapid"]}),
            "map_completion_claims":0,"perimeter_screenshot_pairs":0,
            "note":"Each map ID is observed by original BPEI mGBA, not claimed from a static map section.",
        }
        (output/"result.json").write_text(
            json.dumps(report,ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
        return report


def main()->int:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--out",required=True,type=Path)
    a=p.parse_args()
    try:
        info=run_grid(a.out)
        print("BPEI_ORIGINAL_FLY_GRID",
              json.dumps({"status":info["status"],
                          "probes":len(info["observations"]),
                          "original_landings":info["distinct_observed_original_landings"],
                          "certified_perimeter_maps":0}))
        return 0
    except Exception as exc:
        print("BPEI_ORIGINAL_FLY_GRID",json.dumps({
            "status":"REJECTED_UNVERIFIED","error_type":type(exc).__name__}))
        return 1


if __name__=="__main__":
    raise SystemExit(main())
