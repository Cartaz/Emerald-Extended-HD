#!/usr/bin/env python3
"""Isolated authenticated BPEI run for one of 20 Hoenn zones.

Only actual read-only original-game movements are evidence. ROM and saves
remain in memory / private runner temp. No auto push or completion claims.
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import zlib

from research.fieldwork_zone_plan import generate_nav, generate_zone_connections, zone_inventory
from research.fieldwork_zone_warp_plan import generate_zone_warp_candidates

ROOT = Path(__file__).resolve().parents[1]
ROM_FILE = ROOT / "encrypted-data/emerald_bpei_romzip_v1.aesgcm"
SHARED_SAVE = ROOT / "fieldwork-inbox/secure-session/transported_save.enc.b64"
BIN_DIR = ROOT / "fieldwork-bin"
from research.viewport import HD_W,HD_H,HD_SIZE,CENTER
MAX_FRAMES = 300000
ROM_SHA1 = "1692db322400c3141c5de2db38469913ceb1f4d4"
TRACE_FIELDS = [
    "global_step", "session", "step", "frame", "group", "number", "x", "y",
    "kind", "source", "independently_stock_compared", "sha256_originale", "sha256_hd"
]


def starting_script(zone: str) -> Path | None:
    specific = ROOT / "research/replays/zones" / (zone + ".txt")
    if specific.is_file():
        return specific
    if zone == "Z01":
        legacy = ROOT / "research/replays/2026-11-02_albanova_ci_perimeter.txt"
        if legacy.is_file():
            return legacy
    return None


def parse_replay(path: Path | None) -> list[tuple[int, int]]:
    if not path:
        return []
    events = []
    for line in path.read_text(encoding="ascii").splitlines():
        if not line.strip():
            continue
        bits = line.split()
        if len(bits) != 2:
            raise ValueError("Invalid joypad replay line")
        frame, mask = map(int, bits)
        if frame < 1 or not (0 <= mask <= 1023):
            raise ValueError("Joypad replay out of range")
        events.append((frame, mask))
    if events != sorted(events) or len({f for f, _ in events}) != len(events):
        raise ValueError("Joypad script must be frame-ordered, no duplicates")
    return events


def preserve_stock_seed(save: Path, temp: Path) -> Path:
    """Snapshot the authenticated initial save before live gameplay can mutate it.

    Both files live only in the private runner's temporary directory.
    The independent stock replay MUST start from the same pre-input save.
    """
    if save.stat().st_size != 131072:
        raise ValueError("Private Flash128 save length invalid")
    stock_seed = temp / "stock_initial.sav"
    if stock_seed == save:
        raise ValueError("Stock seed must not alias the primary save")
    shutil.copyfile(save, stock_seed)
    stock_seed.chmod(0o600)
    return stock_seed


def validate_sealed_zone_seed(sealed: Path, zone: str) -> None:
    """Never treat arbitrary encrypted bytes as an authenticated zone start."""
    provenance = sealed.with_name("seed_provenance.json")
    if not provenance.is_file():
        raise ValueError("Zone-specific seed has no native-gameplay provenance")
    proof = json.loads(provenance.read_text(encoding="utf-8"))
    if (proof.get("zone") != zone or proof.get("game_code") != "BPEI"
        or proof.get("rom_sha1") != ROM_SHA1
        or proof.get("status") != "AUTHENTIC_SAVED_GAME_REPLAY_AND_REBOOT_VERIFIED"
        or proof.get("sealed_save_sha256") != hashlib.sha256(sealed.read_bytes()).hexdigest()):
        raise ValueError("Zone-specific sealed save provenance mismatch")


def read_rows(path: Path) -> list[dict]:
    if not path.is_file():
        return []
    with path.open(encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f))


def safe_subprocess(argv: list[str], rom: bytes, environment: dict[str, str],
                    timeout: int) -> subprocess.CompletedProcess:
    result = subprocess.run(
        argv, input=rom, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
        env=environment, cwd=ROOT, timeout=timeout, check=False)
    return result


def private_environment(temp: Path) -> dict[str, str]:
    allow = ("PATH", "HOME", "LANG", "LC_ALL", "TZ", "XDG_CONFIG_HOME")
    env = {k: os.environ[k] for k in allow if k in os.environ}
    env.update({
        "SDL_VIDEODRIVER": "dummy",
        "LD_LIBRARY_PATH": str(BIN_DIR),
        "LD_PRELOAD": str(BIN_DIR / "libfieldwork_zone_observer.so"),
        "SM_ZONE_NAV_FILE": str(temp / "zone_nav.csv"),
        "SM_ZONE_AUTONAV_REPORT": str(temp / "zone_autonav.csv"),
        "SM_ZONE_ACTIVATE_FRAME": os.environ["SM_ZONE_ACTIVATE_FRAME"],
        "SM_CAPTURE_DIR": str(temp / "captures"),
    })
    return env


def write_trace(path: Path, rows: list[dict]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=TRACE_FIELDS, lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)


def load_nav(path: Path) -> dict[tuple[int, int], dict]:
    result = {}
    with path.open(encoding="ascii", newline="") as f:
        for r in csv.DictReader(f):
            key = int(r["group"]), int(r["number"])
            if key in result:
                raise ValueError("Repeated navigation map")
            width, height = int(r["width"]), int(r["height"])
            free, goal = r["free_bits"], r["frontier_bits"]
            if len(free) != width * height or len(goal) != width * height:
                raise ValueError("Invalid numerical navigation bitmaps")
            result[key] = {"width": width, "height": height, "goal": goal}
    return result


def image_evidence(capture: dict, raw_dir: Path, folder: Path,
                   nth: int) -> tuple[str, str, int]:
    """Write an authentic same-frame pair, verifying source dimensions."""
    from PIL import Image

    name = capture.get("rgba_z_file", "")
    if not re.fullmatch(r"step_\d{5,}_frame_\d{6,}(?:\.rgba\.z)?", name):
        raise ValueError("Untrusted screenshot capture name")
    if not name.endswith(".rgba.z"):
        name += ".rgba.z"
    raw = zlib.decompress((raw_dir / name).read_bytes())
    if len(raw) != HD_W * HD_H * 4:
        raise ValueError("Invalid captured RGBA frame byte count")
    hd = Image.frombytes("RGBA", HD_SIZE, raw)
    original = hd.crop((CENTER[0],CENTER[1],CENTER[0]+240,CENTER[1]+160))
    if original.size != (240, 160):
        raise ValueError("Original crop dimensions mismatch")
    hashes = []
    stem = f"step_{nth:05d}.png"
    for kind, image in (("originale", original), ("hd", hd)):
        target = folder / kind / stem
        target.parent.mkdir(parents=True, exist_ok=True)
        image.save(target, optimize=True)
        hashes.append(hashlib.sha256(target.read_bytes()).hexdigest())
    # CRC used by independent stock scout on its original 240x160 pixels.
    crc = zlib.crc32(original.convert("RGB").tobytes()) & 0xffffffff
    return hashes[0], hashes[1], crc


def collect(out: Path, temp: Path, zone: str, zone_maps: list[dict],
            plan: dict, returncode: int, log: list[str]) -> tuple[dict, list[tuple[int, int]]]:
    """Validate movement ownership/adjacency and archive only admissible frames."""
    allowed = {(int(m["group"]), int(m["number"])) for m in zone_maps}
    nav = load_nav(temp / "zone_nav.csv")
    observed = read_rows(temp / "captures/captured_steps.csv")
    actions = read_rows(temp / "zone_autonav.csv")
    started = [x for x in actions if x.get("event") == "START"]
    finished = [x for x in actions if x.get("event") == "FINISHED"]
    by_map = {key: [] for key in allowed}
    samples = []
    for r in observed:
        group, number = int(r["group"]), int(r["number"])
        x, y = int(r["x"]), int(r["y"])
        key = group, number
        if key not in allowed:
            raise ValueError("Observer emitted a non-owned map")
        width, height = nav[key]["width"], nav[key]["height"]
        if not (0 <= x < width and 0 <= y < height):
            raise ValueError("Observer position outside ROM layout")
        if abs(int(r["previous_x"]) - x) + abs(int(r["previous_y"]) - y) != 1:
            raise ValueError("Observer movement did not cross one real tile")
        by_map[key].append(r)
    map_results = []
    for item in zone_maps:
        g, n = int(item["group"]), int(item["number"])
        key = g, n
        captured = by_map[key]
        output_dir = out / "maps" / f"{g}-{n}"
        visited = set()
        seen_photos = set()
        trace = []
        previous = None
        section = 0
        local_step = 0
        for r in captured:
            x, y, frame = int(r["x"]), int(r["y"]), int(r["frame"])
            if previous is None or frame <= previous[2] or abs(x-previous[0]) + abs(y-previous[1]) != 1:
                section += 1
                local_step = 0
            local_step += 1
            nth = len(trace) + 1
            original_hash = hd_hash = ""
            if r["event"] == "CAPTURE_ERROR":
                raise ValueError("Observer failed to capture a frontier frame")
            name = r.get("rgba_z_file", "")
            if name:
                if nav[key]["goal"][y * nav[key]["width"] + x] != "1":
                    raise ValueError("Interior/non-frontier frame rejected")
                if (x, y) in seen_photos:
                    raise ValueError("Duplicate screenshot for one frontier coordinate")
                seen_photos.add((x, y))
                original_hash, hd_hash, crc = image_evidence(
                    r, temp / "captures", output_dir, nth)
                samples.append((frame, crc))
            visited.add((x, y))
            trace.append({
                "global_step": str(nth), "session": f"{zone}-run-{section}",
                "step": str(local_step), "frame": str(frame),
                "group": str(g), "number": str(n),
                "x": str(x), "y": str(y), "kind": "position_change",
                "source": "actual_original_BPEI_mGBA_EWRAM_movement",
                "independently_stock_compared": "False",
                "sha256_originale": original_hash, "sha256_hd": hd_hash
            })
            previous = x, y, frame
        if captured:
            write_trace(output_dir / "tracciato.csv", trace)
        map_status = "IN_PROGRESS" if captured else "NOT_VISITED"
        report = {
            "mapid": f"{g}:{n}", "name": item["name"],
            "status": map_status, "complete": False,
            "trace_steps": len(trace), "unique_visited_tiles": len(visited),
            "perimeter_screenshot_pairs": len(seen_photos),
            "contour_edges_verified": sum(
                a.get("event") == "CONTOUR_EDGE_VERIFIED"
                and int(a["group"]) == g and int(a["number"]) == n
                for a in actions),
            "frontier_static_candidates": sum(c == "1" for c in nav[key]["goal"]),
            "independent_stock_parity": "NOT_DONE",
            "physical_perimeter_exhaustive": False,
            "notes": "Original-game ROM-static frontier + actual movement; inaccessible tiles and warps remain unproven."
        }
        if captured:
            (output_dir / "manifest.json").write_text(
                json.dumps(report, indent=2, ensure_ascii=False) + "\n",
                encoding="utf-8")
        map_results.append(report)
    reason = finished[-1]["detail"] if finished else "missing_autopilot_finish"
    report = {
        "schema_version": 1, "zone": zone, "rom_code": "BPEI",
        "rom_sha1": ROM_SHA1, "method": "live_joypad_mGBA_0.10.5",
        "map_count": len(zone_maps), "map_completion_claims": 0,
        "emulator_exit": returncode, "controller_termination": reason,
        "actual_movements": len(observed),
        "retained_perimeter_pairs": len(samples),
        "observed_maps": sum(m["trace_steps"] > 0 for m in map_results),
        "controller_started": bool(started),
        "controller_blocked_joypad_edges": sum(r.get("event") == "BLOCKED" for r in actions),
        "controller_contour_edges_verified": sum(
            r.get("event") == "CONTOUR_EDGE_VERIFIED" for r in actions),
        "controller_contour_follow_steps": sum(
            r.get("event") == "CONTOUR_FOLLOW" for r in actions),
        "controller_contour_known_route_steps": sum(
            r.get("event") == "CONTOUR_KNOWN_ROUTE" for r in actions),
        "controller_contour_static_route_steps": sum(
            r.get("event") == "CONTOUR_STATIC_ROUTE" for r in actions),
        "controller_warps": sum(r.get("event") == "WARP" for r in actions),
        "controller_links_verified": sum(r.get("event") == "LINK_VERIFIED" for r in actions),
        "controller_links_blocked": sum(r.get("event") == "LINK_BLOCKED" for r in actions),
        "controller_warp_events_verified": sum(r.get("event") == "WARP_VERIFIED" for r in actions),
        "controller_real_backtracks": sum(r.get("event") == "BACKTRACK_VERIFIED" for r in actions),
        "controller_warp_attempts_not_confirmed": sum(
            r.get("event") == "WARP_NOT_CONFIRMED" for r in actions),
        "controller_transition_pending": sum(
            r.get("event") == "LINK_TRANSITION_PENDING" for r in actions),
        "controller_unowned_positions": sum(
            r.get("event") == "UNOWNED_OR_UNTRUSTED_POSITION" for r in actions),
        # Only numeric map/tile and allowlisted controller event types can enter
        # the report; original logs, stdin ROM and saves remain private.
        "controller_transition_tail": [
            {"frame": int(r["frame"]), "event": r["event"],
             "map": f'{r["group"]}:{r["number"]}',
             "x": int(r["x"]), "y": int(r["y"]),
             "direction": int(r["direction"])}
            for r in actions if r.get("event") in (
                "LINK_TRANSITION_PENDING", "LINK_VERIFIED",
                "LINK_UNEXPECTED", "LINK_BLOCKED", "WARP", "FINISHED",
                "UNOWNED_OR_UNTRUSTED_POSITION", "OWNED_ZONE_RESUMED",
                "WARP_VERIFIED", "WARP_UNEXPECTED", "WARP_NOT_CONFIRMED",
                "WARP_TRANSITION_PENDING", "BACKTRACK_VERIFIED")
        ][-32:],
        "verified_zone_connections": [
            {"frame": int(r["frame"]), "from": f'{r["group"]}:{r["number"]}',
             "to": r["detail"].removeprefix("destination=")}
            for r in actions if r.get("event") == "LINK_VERIFIED"
        ],
        "stock_independent_parity": "NOT_DONE",
        "sanitized_log": log,
        "maps": map_results,
        "status": ("IN_PROGRESS" if observed else
                   "BLOCKED_START_OR_NO_ACCESS" if not started else
                   "NO_CONFIRMED_MOVEMENT"),
        "note": "Contour edges require original-core cardinal displacements. Static goals, blocked edges and exhaustion are never proof of perimeter completeness."
    }
    return report, samples


def independent_stock(raw: bytes, save: Path, temp: Path,
                      boot: list[tuple[int, int]],
                      samples: list[tuple[int, int]]) -> dict:
    """Independent stock libmGBA process, deterministic original joypad inputs."""
    if not samples:
        return {"status": "UNAVAILABLE_NO_FRAME_SAMPLES", "sampled_frames": 0}
    actions = read_rows(temp / "zone_autonav.csv")
    start = next((r for r in actions if r["event"] == "START"), None)
    if not start:
        return {"status": "UNAVAILABLE_NO_AUTOPILOT_START", "sampled_frames": 0}
    activation = int(start["frame"])
    events = [(frame, mask) for frame, mask in boot if frame <= activation]
    events.append((activation+1, 0))
    for r in actions:
        if r["event"] not in ("INPUT_DOWN", "INPUT_UP"):
            continue
        frame = int(r["frame"])
        if frame > activation:
            mask = int(r["detail"].split("mask=")[-1])
            events.append((frame, mask))
    events.sort()
    script_events = []
    for event in events:
        if script_events and script_events[-1][0] == event[0]:
            if script_events[-1][1] != event[1]:
                return {"status": "REPLAY_INPUT_CONFLICT", "frame": event[0]}
            continue
        script_events.append(event)
    # Every retained frontier pair must be compared against an independent
    # stock process. A 12-frame sample is diagnostic, never an audit.
    unique = sorted(set(samples))
    input_file = temp / "stock_inputs.txt"
    frame_file = temp / "stock_frames.txt"
    input_file.write_text(
        "".join(f"{frame} {mask}\n" for frame, mask in script_events), encoding="ascii")
    frame_file.write_text(
        "".join(f"{frame}\n" for frame, _ in unique), encoding="ascii")
    allowed_env = {k: os.environ[k] for k in ("PATH", "HOME", "LANG", "LC_ALL")
                   if k in os.environ}
    allowed_env["LD_LIBRARY_PATH"] = str(BIN_DIR)
    process = safe_subprocess(
        [str(BIN_DIR / "mgba_local_scout"), "--save", str(save),
         "--script", str(input_file), "--frames", str(unique[-1][0]),
         "--sample-list", str(frame_file)],
        raw, allowed_env, timeout=480
    )
    if process.returncode != 0:
        return {"status": "STOCK_EXECUTION_FAILED", "returncode": process.returncode}
    stock = {}
    for line in process.stdout.decode("utf-8", "replace").splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[0] == "STOCK_RGB_CRC":
            stock[int(parts[1])] = int(parts[2], 16)
    matching = sum(stock.get(frame) == crc for frame, crc in unique)
    return {
        "status": "PASS" if matching == len(unique) else "MISMATCH",
        "method": "separate_unmodified_mGBA_process_joypad_replay",
        "sampled_frames": len(unique), "matching_frames": matching,
        "mismatched_frames": [f for f, crc in unique if stock.get(f) != crc],
        "note": "Sample parity is NOT exhaustive zone verification."
    }


def stock_parity_passed(parity: dict) -> bool:
    """Only a completed, independently matching replay clears the QA gate."""
    return parity.get("status") == "PASS" and parity.get("sampled_frames", 0) > 0 and parity.get("matching_frames", -1) == parity.get("sampled_frames")


def run_live(zone: str, frames: int, output: Path, items: list[dict], *,
             follow_connections: bool = False, follow_warps: bool = False) -> dict:
    from research.private_fieldwork_transport import decrypt_save
    from research.secure_mgba_boot import verified_rom

    if os.environ.get("GITHUB_ACTIONS") != "true":
        raise RuntimeError("Private encrypted zone runs require GitHub Actions")
    if not ROM_FILE.is_file():
        raise RuntimeError("Authenticated encrypted ROM envelope absent")
    per_zone_save = ROOT / "fieldwork-inbox/zone-seeds" / zone / "transported_save.enc.b64"
    has_zone_seed = per_zone_save.is_file()
    if has_zone_seed:
        validate_sealed_zone_seed(per_zone_save, zone)
    # A zone-local native Save already begins in the destination. Replaying
    # the travel instructions for the shared save would move it elsewhere.
    script = None if has_zone_seed else starting_script(zone)
    boot = parse_replay(script)
    activation = max(300, (boot[-1][0] + 300) if boot else 300)
    if frames < activation + 600:
        raise ValueError("Frame budget cannot reach zone activation / access preflight")
    bin_world = BIN_DIR / "mgba_sdl_fieldwork"  # autopilot build
    bin_scout = BIN_DIR / "mgba_local_scout"
    bin_hook = BIN_DIR / "libfieldwork_zone_observer.so"
    if not all(f.is_file() for f in (bin_world, bin_scout, bin_hook)):
        raise RuntimeError("Missing compiled pinned mGBA/zone binaries")
    with tempfile.TemporaryDirectory(prefix="bpei_zone_private_") as private_dir:
        temp = Path(private_dir)
        save = temp / "research.sav"
        (temp / "captures").mkdir()
        seed = per_zone_save if has_zone_seed else SHARED_SAVE
        if not seed.is_file():
            raise RuntimeError("No authenticated global or zone-specific sealed save")
        decrypt_save(save, sealed_path=seed)
        stock_initial_save = preserve_stock_seed(save, temp)
        raw = verified_rom(ROM_FILE)
        if hashlib.sha1(raw).hexdigest() != ROM_SHA1:
            raise RuntimeError("Wrong authenticated Italian ROM")
        plan = generate_nav(raw, zone, temp / "zone_nav.csv")
        connection_plan = None
        warp_plan = None
        if follow_connections:
            connection_plan = generate_zone_connections(
                raw, zone, temp / "zone_links.csv")
            warp_plan = generate_zone_warp_candidates(
                raw, zone, temp / "zone_warps.csv")
        elif follow_warps:
            warp_plan = generate_zone_warp_candidates(
                raw, zone, temp / "zone_warps.csv")
        os.environ["SM_ZONE_ACTIVATE_FRAME"] = str(activation)
        env = private_environment(temp)
        if connection_plan is not None:
            env["SM_ZONE_CONNECTION_FILE"] = str(temp / "zone_links.csv")
        if follow_warps and warp_plan is not None:
            env["SM_ZONE_WARP_FILE"] = str(temp / "zone_warps.csv")
        argv = [str(bin_world), "--save", str(save), "--frames", str(frames)]
        if script:
            argv.extend(["--script", str(script)])
        process = safe_subprocess(argv, raw, env, timeout=900)
        safe = [line for line in process.stderr.decode("utf-8", "replace").splitlines()
                if line.startswith(("ZONE_START ", "ZONE_DONE ", "world-map-change:",
                                    "world-runtime-finished", "Private Flash128"))]
        report, samples = collect(output, temp, zone, items, plan,
                                  process.returncode, safe[-80:])
        if process.returncode == 0:
            parity = independent_stock(raw, stock_initial_save, temp, boot, samples)
        else:
            parity = {"status": "NOT_RUN_EMULATOR_FAILED", "sampled_frames": 0}
        report["stock_independent_parity"] = parity
        report["same_zone_link_exploration"] = follow_connections
        report["same_zone_warp_exploration"] = follow_warps
        if connection_plan is not None:
            report["connection_plan"] = connection_plan
        if warp_plan is not None:
            # The controller does NOT use these hints to press buttons yet.
            # Numeric access hypotheses only; never evidence of a visited map.
            report["static_warp_candidate_plan"] = warp_plan
        report["starting_seed"] = ("ZONE_AUTHENTICATED_SEALED"
                                  if seed != SHARED_SAVE else "SHARED_AUTHENTICATED_SEALED")
        del raw
        if process.returncode != 0:
            report["status"] = "EMULATOR_FAILED"
        elif not stock_parity_passed(parity):
            # Fail closed: missing samples, absent autopilot start, and future
            # unknown replay outcomes cannot certify authentic stock parity.
            report["status"] = "PARITY_FAILURE"
        return report


def run_zone(zone: str, mode: str, frames: int, output: Path, *,
             follow_connections: bool = False, follow_warps: bool = False) -> dict:
    items = zone_inventory(zone)
    if mode not in ("dry-run", "live"):
        raise ValueError("Unknown run mode")
    if not 1000 <= frames <= MAX_FRAMES:
        raise ValueError("Frame budget out of range")
    output.mkdir(parents=True, exist_ok=True)
    if mode == "dry-run":
        return {
            "schema_version": 1, "zone": zone,
            "map_count": len(items), "map_completion_claims": 0,
            "mode": "dry-run", "status": "PREPARED_NOT_EXECUTED",
            "actual_movements": 0, "retained_perimeter_pairs": 0,
            "maps": [{"mapid": item["id"], "status": "NOT_VISITED", "complete": False}
                     for item in items],
            "note": "No ROM opened, no mGBA booted, no visit or screenshot claimed."
        }
    return run_live(zone, frames, output, items,
                    follow_connections=follow_connections, follow_warps=follow_warps)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--zone", required=True)
    parser.add_argument("--mode", choices=("dry-run", "live"), default="dry-run")
    parser.add_argument("--frames", type=int, default=65000)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--follow-connections", action="store_true",
                        help="opt-in original-ROM same-zone cardinal links; joypad only")
    parser.add_argument("--follow-warps", action="store_true",
                        help="opt-in original BPEI door/stair warp joypad attempts")
    args = parser.parse_args()
    try:
        summary = run_zone(args.zone, args.mode, args.frames, args.output,
                           follow_connections=args.follow_connections,
                           follow_warps=args.follow_warps)
        code = 1 if summary["status"] in ("PARITY_FAILURE", "EMULATOR_FAILED") else 0
    except Exception as exc:
        # Never include payload, secret, private stdout/stderr or full traceback.
        summary = {
            "schema_version": 1, "zone": args.zone,
            "status": "ERROR", "mode": args.mode,
            "map_completion_claims": 0, "error_type": type(exc).__name__,
            "missing_module": exc.name if isinstance(exc, ModuleNotFoundError) else None,
            "error_category": "PRIVATE_RUN_FAILED_SAFE_CLOSED",
            "note": "Inspect versioned tools/preflight; never disclose or bypass secrets."
        }
        code = 1
    args.output.mkdir(parents=True, exist_ok=True)
    (args.output / "result.json").write_text(
        json.dumps(summary, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print("ZONE_RESULT", json.dumps({
        "zone": args.zone, "status": summary["status"],
        "moves": summary.get("actual_movements", 0),
        "pairs": summary.get("retained_perimeter_pairs", 0),
        "links_verified": summary.get("controller_links_verified", 0),
        "warps_verified": summary.get("controller_warp_events_verified", 0),
        "transitions_pending": summary.get("controller_transition_pending", 0),
        "stock": (summary.get("stock_independent_parity") or {}).get("status", "NOT_RUN"),
        "error": summary.get("error_type"),
        "missing_module": summary.get("missing_module")
    }))
    return code


if __name__ == "__main__":
    raise SystemExit(main())
