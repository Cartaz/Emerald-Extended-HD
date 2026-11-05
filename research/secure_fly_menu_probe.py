#!/usr/bin/env python3
"""Private, read-only stock mGBA screenshots of the EXISTING Fly replay menu.

Never claims a new city/perimeter, edits SaveBlock1, exports a state, or writes
decrypted ROM/save to Git. Pixels are original BPEI frames from the owner's ROM.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import tempfile

from research.zone_fieldwork_runner import (
    BIN_DIR, ROM_FILE, ROOT, ROM_SHA1, SHARED_SAVE, parse_replay, safe_subprocess
)

REPLAY = ROOT / "research/replays/2026-11-02_albanova_ci_perimeter.txt"
FRAMES = (8600, 9400, 9900, 10300, 10800, 11400, 11900)
MAP_LINE = re.compile(
    r"^world-map-change:(\d{1,2}):(\d{1,3}) frame=(\d{1,6}) type=(\d{1,2})$"
)
W, H, EXTENDED_W, EXTENDED_H = 240, 160, 960, 640


def validate_frames(frames: tuple[int, ...]) -> None:
    if (not isinstance(frames, tuple) or not 1 <= len(frames) <= 12
        or any(type(frame) is not int or not 8000 <= frame <= 12000
               for frame in frames)
        or tuple(sorted(set(frames))) != frames):
        raise ValueError("Invalid bounded original menu snapshot frames")


def authentic_original_image(raw: bytes):
    """Crop the unchanged 240x160 original viewport from one 960x640 frame."""
    from PIL import Image

    if len(raw) != EXTENDED_W * EXTENDED_H * 4:
        raise ValueError("Invalid original mGBA RGBA buffer length")
    extended = Image.frombytes("RGBA", (EXTENDED_W, EXTENDED_H), raw)
    original = extended.crop((360, 240, 600, 400))
    if original.size != (W, H):
        raise ValueError("Original GBA viewport crop was not 240x160")
    return original


def sanitize_runtime_map_changes(stderr: bytes, max_frame: int) -> list[dict]:
    result = []
    for line in stderr.decode("utf-8", "replace").splitlines():
        match = MAP_LINE.fullmatch(line.strip())
        if not match:
            continue
        group, number, frame, map_type = map(int, match.groups())
        if (0 <= group < 34 and 0 <= number < 112
            and 0 < frame <= max_frame and 0 <= map_type <= 9):
            result.append({"frame": frame, "mapid": f"{group}:{number}"})
    return result


def capture(output: Path) -> dict:
    from research.private_fieldwork_transport import decrypt_save
    from research.secure_mgba_boot import verified_rom

    validate_frames(FRAMES)
    if os.environ.get("GITHUB_ACTIONS") != "true":
        raise RuntimeError("Only authorized private GitHub Actions may run the original ROM")
    if not ROM_FILE.is_file() or not SHARED_SAVE.is_file() or not REPLAY.is_file():
        raise RuntimeError("Missing authorized original encrypted source/replay")
    if not (BIN_DIR / "mgba_sdl_world").is_file():
        raise RuntimeError("Pinned original mGBA worker not compiled")
    original_replay = parse_replay(REPLAY)
    if not original_replay or original_replay[0][0] > FRAMES[0]:
        raise RuntimeError("Original verified gameplay replay absent")
    raw = verified_rom(ROM_FILE)
    if hashlib.sha1(raw).hexdigest() != ROM_SHA1:
        raise RuntimeError("Original BPEI SHA-1 mismatch")
    with tempfile.TemporaryDirectory(prefix="private_bpei_fly_menu_") as folder:
        temp = Path(folder)
        source_save = temp / "private_flash.sav"
        decrypt_save(source_save, sealed_path=SHARED_SAVE)
        if source_save.stat().st_size != 131072:
            raise ValueError("Original Flash128 save is not canonical")
        env = {k: os.environ[k] for k in ("PATH", "HOME", "LANG", "LC_ALL")
               if k in os.environ}
        env["SDL_VIDEODRIVER"] = "dummy"
        env["LD_LIBRARY_PATH"] = str(BIN_DIR)
        screenshots = []
        for frame in FRAMES:
            prefix = temp / f"original_{frame}"
            args = [
                str(BIN_DIR / "mgba_sdl_world"), "--save", str(source_save),
                "--frames", str(frame),
                "--script", str(REPLAY),
                "--snapshot", str(prefix), "--snapshot-frame", str(frame)
            ]
            process = safe_subprocess(args, raw, env, timeout=240)
            if process.returncode:
                raise RuntimeError("Pinned original mGBA snapshot execution rejected")
            rgba = Path(f"{prefix}_{frame:06d}.rgba")
            if not rgba.is_file():
                raise RuntimeError("No authentic mGBA RGBA frame produced")
            image = authentic_original_image(rgba.read_bytes())
            # No full-render buffers or transient plaintext ROM/save leave temp.
            rgba.unlink()
            output.mkdir(parents=True, exist_ok=True)
            image_path = output / f"original_frame_{frame:05d}.png"
            image.save(image_path, optimize=True)
            screenshots.append({
                "frame": frame,
                "screenshot": image_path.name,
                "original_dimensions": [W, H],
                "sha256": hashlib.sha256(image_path.read_bytes()).hexdigest(),
                "observed_map_changes": sanitize_runtime_map_changes(process.stderr, frame),
            })
        del raw
        report = {
            "status": "ORIGINAL_BPEI_MENU_SNAPSHOTS_ONLY",
            "original_core": "mGBA 0.10.5",
            "rom_sha1": ROM_SHA1,
            "original_replay": REPLAY.relative_to(ROOT).as_posix(),
            "original_replay_sha256": hashlib.sha256(REPLAY.read_bytes()).hexdigest(),
            "screenshots": screenshots,
            "map_completion_claims": 0,
            "perimeter_screenshot_pairs": 0,
            "note": "Diagnostic original menu frames; not evidence of new maps or perimeters.",
        }
        (output / "result.json").write_text(
            json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        return report


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", required=True, type=Path)
    args = parser.parse_args()
    try:
        result = capture(args.out)
        print("ORIGINAL_FLY_DIAGNOSTIC",
              json.dumps({"status": result["status"],
                          "original_frames": len(result["screenshots"]),
                          "certified_maps": 0}))
        return 0
    except Exception as exc:
        # Never print private subprocess stdout/stderr, ROM/save bytes or secret.
        print("ORIGINAL_FLY_DIAGNOSTIC",
              json.dumps({"status": "FAILED_CLOSED", "error_type": type(exc).__name__}))
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
