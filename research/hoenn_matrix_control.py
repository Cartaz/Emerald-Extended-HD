#!/usr/bin/env python3
"""Parse and validate one-chat / one-file launch requests for 20 isolated jobs.

A GitHub connector can update fieldwork-control/launch.json to launch a full
matrix without needing a workflow-dispatch API or opening twenty chats.
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import re

from research.fieldwork_zone_plan import MANIFEST

ALLOWED_PARALLELISM = (4, 8, 12, 20)
ALLOWED_MODES = ("dry-run", "live")
ALLOWED_FRAMES = (1000, 300000)
EXPECTED_ZONES = [f"Z{i:02d}" for i in range(1, 21)]
ALLOWED_FIELDS = {"schema_version", "request_id", "mode", "max_parallel", "frame_budget"}


def validate_manifest(path: Path = MANIFEST) -> dict:
    data = json.loads(path.read_text(encoding="utf-8"))
    zones = data.get("zones", [])
    if [z.get("id") for z in zones] != EXPECTED_ZONES:
        raise ValueError("Exactly twenty ordered zones are required")
    maps = [m for z in zones for m in z["maps"]]
    keys = [m["id"] for m in maps]
    if not (len(keys) == len(set(keys)) == data.get("map_count") == 518):
        raise ValueError("Every BPEI map must belong to one zone exactly")
    for z in zones:
        if z["map_count"] != len(z["maps"]):
            raise ValueError("Incorrect per-zone map count")
    return data


def validate_request(payload: dict) -> dict:
    if not isinstance(payload, dict) or set(payload) != ALLOWED_FIELDS:
        raise ValueError("Unexpected launch request fields")
    if type(payload["schema_version"]) is not int or payload["schema_version"] != 1:
        raise ValueError("Unsupported request schema")
    request_id = payload["request_id"]
    if not isinstance(request_id, str) or not re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9_-]{2,63}", request_id):
        raise ValueError("Request ID must be an opaque safe identifier")
    mode = payload["mode"]
    if mode not in ALLOWED_MODES:
        raise ValueError("Mode must be dry-run or live")
    parallel = payload["max_parallel"]
    if type(parallel) is not int or parallel not in ALLOWED_PARALLELISM:
        raise ValueError("Parallel must be exactly 4, 8, 12 or 20")
    frames = payload["frame_budget"]
    if type(frames) is not int or not ALLOWED_FRAMES[0] <= frames <= ALLOWED_FRAMES[1]:
        raise ValueError("Frame budget out of safe range")
    if mode == "live" and frames < 25000:
        raise ValueError("Live mode must permit the historical Z01 replay")
    return payload


def select_request(source: str, file: Path, *, mode: str = "",
                   parallel: str = "", frames: str = "") -> dict:
    validate_manifest()
    if source == "push":
        return validate_request(json.loads(file.read_text(encoding="utf-8")))
    if source != "workflow_dispatch":
        raise ValueError("Unsupported event source")
    if not (mode and parallel and frames):
        raise ValueError("Workflow dispatch requires explicit parameters")
    candidate = {
        "schema_version": 1,
        "request_id": "ui-dispatch",
        "mode": mode,
        "max_parallel": int(parallel),
        "frame_budget": int(frames)
    }
    return validate_request(candidate)


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--source", required=True)
    p.add_argument("--request", type=Path,
                   default=Path("fieldwork-control/launch.json"))
    p.add_argument("--mode", default="")
    p.add_argument("--parallel", default="")
    p.add_argument("--frames", default="")
    p.add_argument("--github-output", type=Path, required=True)
    args = p.parse_args()
    selected = select_request(args.source, args.request, mode=args.mode,
                              parallel=args.parallel, frames=args.frames)
    output = (
        f"mode={selected['mode']}\n"
        f"parallel={selected['max_parallel']}\n"
        f"frames={selected['frame_budget']}\n"
        f"request_id={selected['request_id']}\n"
    )
    with args.github_output.open("a", encoding="utf-8") as f:
        f.write(output)
    print("Validated 20-zone launch request:",
          json.dumps({k: selected[k] for k in
                      ("request_id", "mode", "max_parallel", "frame_budget")}))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
