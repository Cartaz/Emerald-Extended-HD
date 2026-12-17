#!/usr/bin/env python3
"""Isolated Windows-local Hoenn jobs. Stock mGBA controls only: no teleport or CI.

The 20 partitions are distinct work units, not 20 verified visits.
A live job requires an authenticated genuine BPEI start. Without one,
it reports BLOCKED_START and does not claim movement or create screenshots.
"""
from __future__ import annotations
import argparse
from concurrent.futures import ThreadPoolExecutor, as_completed
import csv
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import uuid

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
sys.path.insert(0, str(ROOT / "research"))
from research.hoenn_matrix_control import validate_manifest
from research.fieldwork_zone_plan import generate_nav, generate_zone_connections
from research.fieldwork_zone_warp_plan import generate_zone_warp_candidates
from research.run_private_exploration import read_rom
from research.save_recovery import validate_flash
from research.zone_fieldwork_runner import parse_replay
from research.local_zone_stock_replay import read_boot, merge as merge_stock_replay
from intro_to_house import replay as original_house_boot

ROM_SHA1 = "1692db322400c3141c5de2db38469913ceb1f4d4"
ALL_ZONES = tuple(f"Z{i:02d}" for i in range(1, 21))
FIELDS = ("frame", "event", "group", "number", "x", "y", "direction", "attempt", "detail")
STATES = {"PREPARED_NOT_EXECUTED", "BLOCKED_NO_AUTHENTIC_START",
          "BLOCKED_INVALID_SEED", "BLOCKED_START_NOT_CONFIRMED",
          "BLOCKED_ACCESS", "OBSERVED_MOVEMENTS_UNCERTIFIED",
          "EMULATOR_FAILED", "RUNNER_ERROR", "PARITY_FAILURE"}


def zone_ids(manifest: dict, zone: str) -> set[str]:
    items = next(z["maps"] for z in manifest["zones"] if z["id"] == zone)
    return {m["id"] for m in items}


def validated_seed(zone: str, root: Path) -> tuple[Path, Path] | None:
    """Require genuine Flash128 and explicit user-local replay, never an inferred teleport."""
    base = root / "Salvataggi_privati" / "zone-seeds"
    save = base / f"{zone}.sav"
    replay = base / f"{zone}.boot.txt"
    if not save.is_file() or not replay.is_file():
        return None
    # Presence of a boot script is not proof of a genuine journey.
    validate_flash(save.read_bytes())
    events = parse_replay(replay)
    if not events:
        raise ValueError("Invalid empty save boot replay")
    if replay.stat().st_size > 1_000_000:
        raise ValueError("Seed replay too large")
    return save, replay


def read_trace(path: Path, allowed: set[str]) -> dict:
    """Only count adjacent, owned movement after native 16-frame stable START."""
    if not path.is_file():
        return dict(start=None, adjacent_movements=0, other_movements=0,
                    observed_map_ids=[], attempts=0, blocked_attempts=0,
                    transitions=0, movement_frames=[], end_reason="NO_TRACE")
    with path.open(encoding="utf-8-sig", newline="") as fh:
        reader = csv.DictReader(fh)
        if tuple(reader.fieldnames or ()) != FIELDS:
            raise ValueError("Unexpected original-controller trace schema")
        rows = list(reader)
    starts = [r for r in rows if r["event"] == "START"
              and r["detail"] == "verified_original_ram"]
    start = starts[0] if len(starts) == 1 else None
    starts_valid = bool(start and f'{start["group"]}:{start["number"]}' in allowed)
    moves, ambiguous, frames, observed, blocked = 0, 0, [], set(), 0
    last_press = None
    last_frame = -1
    for row in rows:
        frame = int(row["frame"])
        if frame < last_frame:
            raise ValueError("Nonmonotonic controller trace")
        last_frame = frame
        mid = f'{row["group"]}:{row["number"]}'
        if row["event"] == "INPUT_DOWN":
            last_press = row
        elif row["event"] == "BLOCKED":
            blocked += 1
        elif row["event"] == "MOVED" and starts_valid and mid in allowed:
            observed.add(mid)
            if last_press and last_press["group"] == row["group"] and last_press["number"] == row["number"]:
                dx = abs(int(row["x"]) - int(last_press["x"]))
                dy = abs(int(row["y"]) - int(last_press["y"]))
                if dx + dy == 1 and frame >= int(start["frame"]):
                    moves += 1
                    frames.append(frame)
                else:
                    ambiguous += 1
            else:
                ambiguous += 1
    if starts_valid:
        observed.add(f'{start["group"]}:{start["number"]}')
    finished = [r for r in rows if r["event"] == "FINISHED"]
    return dict(
        start=(dict(frame=int(start["frame"]), map_id=f'{start["group"]}:{start["number"]}',
                    x=int(start["x"]), y=int(start["y"])) if starts_valid else None),
        adjacent_movements=moves, other_movements=ambiguous,
        movement_frames=frames[:25], observed_map_ids=sorted(observed),
        attempts=max((int(r["attempt"]) for r in rows), default=0),
        blocked_attempts=blocked,
        transitions=sum(r["event"] == "WARP" for r in rows),
        end_reason=finished[-1]["detail"] if finished else "NO_FINISH",
    )


def isolated_process_env() -> dict[str, str]:
    # No tokens, application secrets, encrypted ROM keys or cloud credentials.
    allowed = {"PATH", "SYSTEMROOT", "WINDIR", "TEMP", "TMP",
               "USERPROFILE", "APPDATA", "LOCALAPPDATA", "HOMEDRIVE", "HOMEPATH"}
    return {k: v for k, v in os.environ.items() if k.upper() in allowed}


def stock_parity_on_first_z01_move(root: Path, output: Path,
                                  boot: Path, trace: Path,
                                  observations: dict) -> dict:
    """Independent original/HD same-frame center check; never claims a perimeter."""
    frames = observations["movement_frames"]
    if not frames or observations["start"] is None:
        raise ValueError("No genuine adjacent movement to verify")
    frame = frames[0]
    with trace.open(encoding="utf-8-sig", newline="") as handle:
        actions = list(csv.DictReader(handle))
    events, metadata = merge_stock_replay(read_boot(boot), actions, frame,
                                          require_movement=True)
    path = output / f"original-joypad-stock-{frame}.txt"
    with path.open("x", encoding="ascii") as f:
        for fno, mask in events:
            f.write(f"{fno} {mask}\n")
    report_path = output / f"independent-stock-parity-{frame}.json"
    command = [
        sys.executable, str(root / "research" / "local_sdl_parity.py"),
        "--frame", str(frame), "--script", str(path),
        "--report", str(report_path),
        "--classic-ui",  # identical GBA framebuffer despite optional HD HUD reflow
    ]
    if observations["start"]["map_id"] == "1:0":
        command.append("--expect-black-periphery")
    env = isolated_process_env()
    run = subprocess.run(command, cwd=root, env=env,
                         capture_output=True, timeout=240, check=False)
    if not report_path.exists():
        return dict(status="NOT_PROVEN", frame=frame, run_exit=run.returncode)
    report = json.loads(report_path.read_text(encoding="utf-8"))
    passed = (run.returncode == 0 and report.get("stock_exit") == 0
              and report.get("hd_exit") == 0 and report.get("same_rgb") is True
              and report.get("center_mismatches") == 0
              and (observations["start"]["map_id"] != "1:0"
                   or report.get("offscreen_nonblack_pixels") == 0))
    return dict(status="PASS_SAME_FRAME_CENTRAL_RGB" if passed else "MISMATCH",
                frame=frame, independent_stock=report.get("stock_exit") == 0,
                hd_emulator=report.get("hd_exit") == 0,
                center_pixels=report.get("center_pixels"),
                center_mismatches=report.get("center_mismatches"),
                indoor_nonblack_periphery=report.get("offscreen_nonblack_pixels")
                  if observations["start"]["map_id"] == "1:0" else None,
                certifies_perimeter=False)


def run_job(zone: str, mode: str, frames: int, root: Path, run_dir: Path,
            manifest: dict, rom: bytes | None, links: bool, warps: bool) -> dict:
    allowed = zone_ids(manifest, zone)
    output = run_dir / zone
    output.mkdir(parents=True, exist_ok=False)
    result = dict(zone=zone, assigned=len(allowed), mode=mode,
                  status="PREPARED_NOT_EXECUTED", original_rom=ROM_SHA1,
                  map_completion_claims=0, perimeter_complete=0,
                  verified_hd_periphery=0, screenshot_pairs=0,
                  adjacent_movements=0, observed_map_ids=[])
    try:
        if mode == "dry-run":
            if len(allowed) < 1:
                raise ValueError("Zone has no assigned maps")
            result["note"] = "Ownership preflight only. No ROM or emulator run."
        else:
            if rom is None:
                raise ValueError("Live mode requires verified user's local ROM")
            seed = validated_seed(zone, root)
            if seed is None and zone != "Z01":
                result["status"] = "BLOCKED_NO_AUTHENTIC_START"
                result["note"] = "No Flash128 and normal-game boot replay for this zone"
            else:
                bin_world = root / "local-build" / "bin" / "SmeraldoHD_Fieldwork.exe"
                if not bin_world.is_file():
                    raise ValueError("Locally compiled Windows world binary missing")
                generate_nav(rom, zone, output / "zone_nav.csv")
                env = isolated_process_env()
                env.update(SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy",
                           SM_ZONE_NAV_FILE=str(output / "zone_nav.csv"),
                           SM_ZONE_AUTONAV_REPORT=str(output / "controller.csv"),
                           SM_ZONE_ACTIVATE_FRAME="13700" if seed is None else "300")
                env.pop("SM_ZONE_VERIFY_ONLY", None)
                env.pop("SM_AUTO_TARGET", None)
                env.pop("SM_ZONE_CONNECTION_FILE", None)
                env.pop("SM_ZONE_WARP_FILE", None)
                if links:
                    generate_zone_connections(rom, zone, output / "zone_links.csv")
                    env["SM_ZONE_CONNECTION_FILE"] = str(output / "zone_links.csv")
                if warps:
                    generate_zone_warp_candidates(rom, zone, output / "zone_warps.csv")
                    env["SM_ZONE_WARP_FILE"] = str(output / "zone_warps.csv")
                if seed is None:
                    replay_file = output / "verified_original_house_boot.txt"
                    events = list(original_house_boot())
                    # Screenshot of genuine stock mGBA at frame 12635 shows the
                    # mother's text box still open. B is the game's normal
                    # close/cancel key; pulses at 12700..13420 close it.
                    # Stock screenshot at 13650 confirms the dialogue is gone.
                    for f in range(12700, 13500, 90):
                        events.extend(((f, 2), (f + 6, 0)))
                    events.sort()
                    replay_file.write_text(
                        "".join(f"{f} {mask}\n" for f, mask in events),
                        encoding="ascii")
                    args = ["--script", str(replay_file)]
                    result["start_source"] = "Z01_ROM_RESET_JOYPAD_WITH_STOCK_VERIFIED_B_DIALOGUE_DISMISS"
                else:
                    save_file, replay_file = seed
                    result["start_source"] = "LOCAL_USER_FLASH128_BOOT_TO_BE_CONFIRMED"
                    args = ["--save", str(save_file), "--script", str(replay_file)]
                    env["SM_ZONE_ACTIVATE_FRAME"] = str(max(300, parse_replay(replay_file)[-1][0]+300))
                command = [str(bin_world), "--rom", str(root / "Pokemon - Versione Smeraldo.gba"),
                           "--frames", str(frames), *args]
                # The viewer reads the original ROM but may not write it.
                cp = subprocess.run(command, cwd=root, env=env,
                                    stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                                    timeout=min(900, max(120, frames // 100)),
                                    check=False)
                observations = read_trace(output / "controller.csv", allowed)
                result.update(observations)
                result["exit_code"] = cp.returncode
                # Only sanitized controller-derived metadata is persisted.
                safe_events = []
                for line in cp.stderr.decode("utf-8", "replace").splitlines():
                    if line.startswith(("ZONE_START ", "ZONE_DONE ", "world-runtime-finished")):
                        safe_events.append(line[:180])
                result["emulator_events"] = safe_events[-15:]
                if cp.returncode:
                    result["status"] = "EMULATOR_FAILED"
                elif not observations["start"]:
                    result["status"] = "BLOCKED_START_NOT_CONFIRMED"
                elif observations["adjacent_movements"] > 0:
                    result["status"] = "OBSERVED_MOVEMENTS_UNCERTIFIED"
                else:
                    result["status"] = "BLOCKED_ACCESS"
                if (zone == "Z01" and seed is None and cp.returncode == 0
                        and observations["adjacent_movements"] > 0):
                    parity = stock_parity_on_first_z01_move(
                        root, output, replay_file, output / "controller.csv",
                        observations)
                    result["independent_stock_parity"] = parity
                    if parity["status"] != "PASS_SAME_FRAME_CENTRAL_RGB":
                        result["status"] = "PARITY_FAILURE"
                result["note"] = ("Original-ROM read-only controller observations. "
                                  "Neither a verified physical perimeter nor an HD "
                                  "offscreen extension is claimed.")
    except (ValueError, OSError, subprocess.SubprocessError) as exc:
        result["status"] = "BLOCKED_INVALID_SEED" if isinstance(exc, ValueError) and "save" in str(exc).lower() else "RUNNER_ERROR"
        result["error_type"] = type(exc).__name__
        result["note"] = "Fail closed: investigate local inputs and controller; no fake visit."
    (output / "result.json").write_text(json.dumps(result, indent=2, ensure_ascii=False)+"\n", encoding="utf-8")
    return result


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--mode", choices=("dry-run", "live"), default="dry-run")
    ap.add_argument("--zones", default=",".join(ALL_ZONES))
    ap.add_argument("--parallel", type=int, choices=(1, 2, 4, 8), default=4)
    ap.add_argument("--frames", type=int, default=20000)
    ap.add_argument("--follow-connections", action="store_true")
    ap.add_argument("--follow-warps", action="store_true")
    ap.add_argument("--output-root", type=Path, default=ROOT / "local-output" / "local-fieldwork")
    args = ap.parse_args()
    if not 1000 <= args.frames <= 120000:
        ap.error("Frames must be between 1000 and 120000")
    zones = args.zones.split(",")
    if not zones or len(set(zones)) != len(zones) or any(z not in ALL_ZONES for z in zones):
        ap.error("Zones must be unique IDs Z01,...,Z20")
    manifest = validate_manifest(ROOT / "docs/fieldwork-zones/manifest.json")
    rom = read_rom(ROOT / "Pokemon - Versione Smeraldo.gba") if args.mode == "live" else None
    run_id = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%SZ") + "-" + uuid.uuid4().hex[:8]
    run_dir = args.output_root / run_id
    run_dir.mkdir(parents=True, exist_ok=False)
    results = []
    with ThreadPoolExecutor(max_workers=args.parallel) as pool:
        future_to_zone = {
            pool.submit(run_job, zone, args.mode, args.frames, ROOT, run_dir,
                        manifest, rom, args.follow_connections, args.follow_warps): zone
            for zone in zones
        }
        for future in as_completed(future_to_zone):
            zone = future_to_zone[future]
            result = future.result()
            results.append(result)
            print(f"{zone}: {result['status']} adjacent={result.get('adjacent_movements',0)} "
                  f"certified={result['perimeter_complete']}", flush=True)
    results.sort(key=lambda x: x["zone"])
    total_maps = sum(x["assigned"] for x in results)
    summary = dict(schema_version=1, run_id=run_id, mode=args.mode,
                   zones=len(results), assigned_maps=total_maps,
                   real_adjacent_movements=sum(x.get("adjacent_movements",0) for x in results),
                   certified_perimeters=0, captured_pairs=0,
                   statuses={s:sum(x["status"]==s for x in results) for s in sorted(STATES)},
                   results=[dict(zone=x["zone"], assigned=x["assigned"], status=x["status"],
                                 actual_adjacent_moves=x.get("adjacent_movements", 0),
                                 verified_perimeters=0) for x in results])
    (run_dir / "summary.json").write_text(json.dumps(summary, indent=2, ensure_ascii=False)+"\n", encoding="utf-8")
    print("SUMMARY", json.dumps({k:v for k,v in summary.items() if k!="results"}, ensure_ascii=False),flush=True)
    return 1 if any(x["status"] in ("RUNNER_ERROR", "EMULATOR_FAILED", "BLOCKED_INVALID_SEED", "PARITY_FAILURE") for x in results) else 0


if __name__ == "__main__":
    raise SystemExit(main())
