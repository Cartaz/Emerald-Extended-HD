#!/usr/bin/env python3
"""Create a sealed per-zone Flash128 seed ONLY from actual BPEI gameplay.

A ROM-static map header, arbitrary savestate or changed RAM never qualifies.
The input replay must use regular joypad buttons to reach the assigned zone
AND perform the ordinary in-game Save command. Two independent boots and
Gen III Flash section generations gate the encrypted output.
No plaintext ROM/save is published, logged or committed.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import tempfile

from research.fieldwork_zone_plan import generate_nav, zone_inventory
from research.save_preflight import inspect_sav
from research.zone_fieldwork_runner import (
    BIN_DIR, ROM_FILE, ROOT, ROM_SHA1, SHARED_SAVE,
    parse_replay, read_rows, safe_subprocess, starting_script
)


def validate_native_save_transition(original: bytes, candidate: bytes) -> dict:
    """Require native Flash128 Save action: valid, newer, complete generation."""
    if len(original) != 131072 or len(candidate) != 131072:
        raise ValueError("Noncanonical Flash128 save length")
    before = inspect_sav(original)
    after = inspect_sav(candidate)
    if not before["complete_latest_generation"] or not after["complete_latest_generation"]:
        raise ValueError("Native Save has no valid latest Gen III sector generation")
    old = before["complete_generation_counter"]
    new = after["complete_generation_counter"]
    if new <= old or candidate == original:
        raise ValueError("Native in-game Save has not advanced the Flash generation")
    return {"source_generation": old, "verified_generation": new}


def probe_start(actions: Path, zone: str) -> tuple[int, int, int, int]:
    """Validate START and read-only FINISHED from one original-core run."""
    rows = read_rows(actions)
    starts = [r for r in rows if r.get("event") == "START"]
    done = [r for r in rows if r.get("event") == "FINISHED"]
    if len(starts) != 1 or len(done) != 1 or done[0]["detail"] != "verified_start_only":
        raise ValueError("No genuine stable zone start was observed")
    start = starts[0]
    g, n, x, y = (int(start[k]) for k in ("group", "number", "x", "y"))
    allowed = {(int(m["group"]), int(m["number"])) for m in zone_inventory(zone)}
    if (g, n) not in allowed or x < 0 or y < 0:
        raise ValueError("Observed game position is outside the target zone")
    if any(r["event"] in ("INPUT_DOWN", "MOVED", "WARP") for r in rows):
        raise ValueError("Passive start verification unexpectedly moved the character")
    return g, n, x, y


def make_probe_env(temp: Path, trace: Path, activation: int) -> dict[str, str]:
    env = {k: os.environ[k] for k in ("PATH", "HOME", "LANG", "LC_ALL")
           if k in os.environ}
    env.update({
        "SDL_VIDEODRIVER": "dummy",
        "LD_LIBRARY_PATH": str(BIN_DIR),
        "SM_ZONE_NAV_FILE": str(temp / "nav.csv"),
        "SM_ZONE_AUTONAV_REPORT": str(trace),
        "SM_ZONE_ACTIVATE_FRAME": str(activation),
        "SM_ZONE_VERIFY_ONLY": "1",
    })
    return env


def secure_probe(raw: bytes, save: Path, temp: Path, zone: str, label: str, *,
                 frames: int, activation: int, script: Path | None = None,
                 export: Path | None = None) -> tuple[int, int, int, int]:
    report = temp / f"{label}_events.csv"
    args = [str(BIN_DIR / "mgba_sdl_fieldwork"), "--save", str(save), "--frames", str(frames)]
    if script:
        args += ["--script", str(script)]
    if export:
        args += ["--export-save", str(export)]
    process = safe_subprocess(args, raw, make_probe_env(temp, report, activation), timeout=900)
    if process.returncode != 0:
        raise RuntimeError("Original mGBA passive seed probe failed closed")
    return probe_start(report, zone)


def authenticate(zone: str, output: Path, max_frames: int) -> dict:
    # Keep ROM-free validators importable without private crypto packages.
    from research.private_fieldwork_transport import decrypt_save, encrypt_save
    from research.secure_mgba_boot import verified_rom
    if os.environ.get("GITHUB_ACTIONS") != "true":
        raise RuntimeError("Private BPEI seed provisioning requires authorized GitHub Actions")
    if max_frames < 1000 or max_frames > 300000:
        raise ValueError("Frame count outside allowed bound")
    zone_inventory(zone)
    script = starting_script(zone)
    if script is None:
        raise ValueError("Authentic joypad replay to this zone has not been provided")
    boot = parse_replay(script)
    if not boot:
        raise ValueError("Empty unproven joypad replay")
    activation = max(300, boot[-1][0] + 300)
    if activation + 80 > max_frames:
        raise ValueError("Insufficient frame budget for authentic seed proof")
    if not ROM_FILE.is_file() or not SHARED_SAVE.is_file():
        raise RuntimeError("Missing authorized encrypted input")
    if not (BIN_DIR / "mgba_sdl_fieldwork").is_file():
        raise RuntimeError("Pinned original mGBA worker not compiled")
    with tempfile.TemporaryDirectory(prefix="bpei_seed_verify_") as tmp:
        temp = Path(tmp)
        source = temp / "source.sav"
        candidate = temp / "candidate.sav"
        decrypt_save(source, sealed_path=SHARED_SAVE)
        original = source.read_bytes()
        raw = verified_rom(ROM_FILE)
        if hashlib.sha1(raw).hexdigest() != ROM_SHA1:
            raise RuntimeError("Authenticated BPEI SHA-1 mismatch")
        generate_nav(raw, zone, temp / "nav.csv")
        first = secure_probe(raw, source, temp, zone, "replay", frames=max_frames,
                             activation=activation, script=script, export=candidate)
        proof = validate_native_save_transition(original, candidate.read_bytes())
        # The exported Flash bytes can be a valid earlier save in spite of
        # a transient live position. A FRESH boot must resume in the SAME map
        # and coordinate without any replay, savestate or memory modification.
        fresh = secure_probe(raw, candidate, temp, zone, "fresh", frames=550, activation=300)
        if fresh != first:
            raise ValueError("Fresh stock boot does not reproduce the saved zone coordinate")
        del raw
        output.mkdir(parents=True, exist_ok=True)
        sealed = output / "transported_save.enc.b64"
        encrypt_save(ROOT / "fieldwork-inbox/secure-session/receiver_public.b64",
                     candidate, sealed)
        report = {
            "zone": zone,
            "status": "AUTHENTIC_SAVED_GAME_REPLAY_AND_REBOOT_VERIFIED",
            "game_code": "BPEI",
            "rom_sha1": ROM_SHA1,
            "source_replay": script.relative_to(ROOT).as_posix(),
            "source_replay_sha256": hashlib.sha256(script.read_bytes()).hexdigest(),
            "same_saved_map_and_coordinate": list(first),
            "original_core": "mGBA 0.10.5",
            "save_generation": proof,
            "sealed_save_sha256": hashlib.sha256(sealed.read_bytes()).hexdigest(),
            "claim": "The sealed Flash128 is authentic gameplay state, not map completion.",
        }
        (output / "seed_provenance.json").write_text(
            json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        return report


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--zone", required=True, choices=[f"Z{i:02d}" for i in range(1, 21)])
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--frames", type=int, default=65000)
    a = parser.parse_args()
    try:
        report = authenticate(a.zone, a.output, a.frames)
        print("AUTHENTIC_ZONE_SEED", json.dumps({
            "zone": a.zone, "status": report["status"],
            "coordinates": report["same_saved_map_and_coordinate"],
        }))
        return 0
    except Exception as exc:
        # No traceback, no raw bytes, paths to temp saves, or secrets in Actions logs.
        print("AUTHENTIC_ZONE_SEED", json.dumps({
            "zone": a.zone, "status": "REJECTED_UNVERIFIED",
            "error_type": type(exc).__name__,
        }))
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
