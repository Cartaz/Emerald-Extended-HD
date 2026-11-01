#!/usr/bin/env python3
"""Deterministic controller replay from game boot to Littleroot Town.
User-owned Italian ROM needed when executing; input file contains no game data.
"""
from __future__ import annotations
import argparse
from pathlib import Path

def events() -> list[tuple[int, int]]:
    result = []
    for frame in range(1, 5700, 42):
        result.extend(((frame, 1), (frame + 5, 0)))  # A, release
    result.extend((
        (6800, 16),  # Walk RIGHT toward the moving truck's door
        (7090, 0),
        (7200, 128), # DOWN: exit/move near entrance (mother dialogue starts)
        (7640, 0),
    ))
    return result

def main() -> None:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--output", type=Path, required=True)
    args = p.parse_args()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text("".join(f"{frame} {buttons}\n" for frame, buttons in events()), encoding="utf-8")
    print(f"Controller events: {len(events())} -> {args.output}")

if __name__ == "__main__":
    main()
