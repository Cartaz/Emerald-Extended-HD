#!/usr/bin/env python3
"""Fail-closed request parser for one authenticated original Hoenn zone job."""
from __future__ import annotations

import argparse
import json
import re
from pathlib import Path

ALLOWED = {"schema_version", "request_id", "mode", "zone", "frame_budget",
           "follow_connections", "follow_warps"}
REQUIRED = ALLOWED - {"follow_warps"}
ZONE = re.compile(r"Z(?:0[1-9]|1[0-9]|20)\Z")
REQUEST = re.compile(r"[A-Za-z0-9][A-Za-z0-9._-]{3,79}\Z")
FRAMES = {25000, 65000, 120000}


def validate_request(request: dict) -> dict:
    if (not isinstance(request, dict) or
        not REQUIRED <= set(request) <= ALLOWED):
        raise ValueError("Single-zone request schema mismatch")
    if type(request["schema_version"]) is not int or request["schema_version"] != 1:
        raise ValueError("Unsupported single-zone request version")
    if not isinstance(request["request_id"], str) or not REQUEST.fullmatch(request["request_id"]):
        raise ValueError("Invalid one-zone request identity")
    if not isinstance(request["zone"], str) or not ZONE.fullmatch(request["zone"]):
        raise ValueError("Invalid owned one-zone ID")
    if request["mode"] not in ("dry-run", "live") or type(request["mode"]) is not str:
        raise ValueError("Only dry-run or authenticated live game allowed")
    if type(request["frame_budget"]) is not int or request["frame_budget"] not in FRAMES:
        raise ValueError("Frame budget not in allowlist")
    if type(request["follow_connections"]) is not bool:
        raise ValueError("Connection navigation requires an explicit boolean")
    if type(request.get("follow_warps", False)) is not bool:
        raise ValueError("Warp exploration requires an explicit boolean")
    return {**request, "follow_warps": request.get("follow_warps", False)}


def request_from_event(event: str, control: Path, **dispatch: str) -> dict:
    if event == "push":
        return validate_request(json.loads(control.read_text(encoding="utf-8")))
    if event != "workflow_dispatch":
        raise ValueError("Untrusted event type")
    enable = dispatch["follow_connections"]
    if enable not in ("true", "false"):
        raise ValueError("Invalid explicit connection mode")
    warp_flag = dispatch.get("follow_warps", "") or "false"
    if warp_flag not in ("true", "false"):
        raise ValueError("Invalid opt-in warp mode")
    if not dispatch["frame_budget"].isdigit():
        raise ValueError("Invalid frame count")
    return validate_request({
        "schema_version": 1,
        "request_id": "manual-zone-" + dispatch["zone"] + "-" + dispatch["mode"],
        "zone": dispatch["zone"], "mode": dispatch["mode"],
        "frame_budget": int(dispatch["frame_budget"]),
        "follow_connections": enable == "true",
        "follow_warps": warp_flag == "true",
    })


def main() -> None:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--event", required=True)
    p.add_argument("--request", type=Path, required=True)
    p.add_argument("--mode", default="")
    p.add_argument("--zone", default="")
    p.add_argument("--frames", default="")
    p.add_argument("--follow-connections", default="")
    p.add_argument("--follow-warps", default="")
    p.add_argument("--github-output", type=Path, required=True)
    a = p.parse_args()
    req = request_from_event(
        a.event, a.request, zone=a.zone, mode=a.mode,
        frame_budget=a.frames, follow_connections=a.follow_connections,
        follow_warps=a.follow_warps)
    with a.github_output.open("a", encoding="utf-8") as out:
        for key, value in (
            ("zone", req["zone"]),
            ("mode", req["mode"]),
            ("frames", str(req["frame_budget"])),
            ("follow_connections", str(req["follow_connections"]).lower()),
            ("follow_warps", str(req["follow_warps"]).lower()),
            ("request_id", req["request_id"]),
        ):
            print(f"{key}={value}", file=out)
    print("Authenticated BPEI single-zone request validated; no game claim yet")


if __name__ == "__main__":
    main()
