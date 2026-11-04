#!/usr/bin/env python3
"""Collate the twenty independently uploaded fieldwork artifacts.

A prepared/blocked/partial job NEVER becomes a certified map or zone.
No game ROM, save, secrets or screenshot payloads are copied into summary.
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path
from research.hoenn_matrix_control import EXPECTED_ZONES, validate_manifest


def summarize(root: Path) -> tuple[dict, str]:
    catalog = validate_manifest()
    expected = {z["id"]: z["map_count"] for z in catalog["zones"]}
    reports, errors = [], []
    for zone in EXPECTED_ZONES:
        path = root / f"hoenn-zone-{zone}" / "result.json"
        if not path.is_file():
            errors.append(f"{zone}: missing artifact result.json")
            reports.append({"zone": zone, "status": "JOB_OR_ARTIFACT_MISSING",
                            "map_count": expected[zone], "actual_movements": 0,
                            "retained_perimeter_pairs": 0})
            continue
        try:
            result = json.loads(path.read_text(encoding="utf-8"))
            if result.get("zone") != zone:
                raise ValueError("zone identity does not match artifact namespace")
            if result.get("status") != "ERROR" and result.get("map_count") != expected[zone]:
                raise ValueError("incorrect assigned map count")
            if result.get("map_completion_claims", 0) != 0:
                raise ValueError("unverified completion claims prohibited")
            actual = result.get("maps", [])
            if result.get("status") != "ERROR":
                expected_ids = set(z["id"] for z in next(
                    z["maps"] for z in catalog["zones"] if z["id"] == zone))
                actual_ids = [m["mapid"] for m in actual]
                if len(actual_ids) != len(set(actual_ids)) or set(actual_ids) != expected_ids:
                    raise ValueError("result does not enumerate precisely the assigned maps")
            reports.append(result)
        except (ValueError, TypeError, KeyError) as exc:
            errors.append(f"{zone}: invalid or forged artifact ({type(exc).__name__})")
            reports.append({"zone": zone, "status": "INVALID_RESULT",
                            "map_count": expected[zone], "actual_movements": 0,
                            "retained_perimeter_pairs": 0})
    counts = {
        "zone_count": len(reports),
        "map_count_assigned": sum(expected.values()),
        "certified_maps": 0,
        "actual_movements": sum(int(r.get("actual_movements", 0)) for r in reports),
        "retained_perimeter_pairs": sum(int(r.get("retained_perimeter_pairs", 0)) for r in reports),
        "prepared_only_zones": sum(r["status"] == "PREPARED_NOT_EXECUTED" for r in reports),
        "partial_traversal_zones": sum(r["status"] == "IN_PROGRESS" for r in reports),
        "blocked_or_unvisited_zones": sum(r["status"] in (
            "BLOCKED_START_OR_NO_ACCESS", "NO_CONFIRMED_MOVEMENT") for r in reports),
        "errored_zones": sum(r["status"] in (
            "ERROR", "EMULATOR_FAILED", "PARITY_FAILURE", "INVALID_RESULT",
            "JOB_OR_ARTIFACT_MISSING") for r in reports),
    }
    summary = {
        "schema_version": 1,
        "status": "INVALID_MISSING_RESULTS" if errors else
                  "PREPARED_ONLY" if counts["prepared_only_zones"] == 20 else
                  "PARTIAL_RECONNAISSANCE_NOT_CERTIFIED",
        "totals": counts, "errors": errors,
        "zones": [{
            "zone": r["zone"],
            "status": r["status"],
            "map_count": r.get("map_count"),
            "actual_movements": r.get("actual_movements", 0),
            "retained_perimeter_pairs": r.get("retained_perimeter_pairs", 0),
            "stock_independent_parity": (
                (r.get("stock_independent_parity") or {}).get("status", "NOT_RUN"))
        } for r in reports],
        "note": "All 518 ROM map IDs are assigned; zero new maps are certified from these jobs."
    }
    md = [
        "# Hoenn fieldwork — parallel run summary",
        "",
        f"**Status:** {summary['status']}. **Map assignments:** 518/518. "
        "**Maps certified by this workflow:** 0.",
        "",
        f"Real movement records: **{counts['actual_movements']}**; "
        f"authentic perimeter screenshot pairs: **{counts['retained_perimeter_pairs']}**.",
        "",
        "| Zone | Status | ROM maps | Real steps | Perimeter pairs | Independent stock |",
        "|---|---|---:|---:|---:|---|"
    ]
    for z in summary["zones"]:
        md.append(
            f"| {z['zone']} | {z['status']} | {z['map_count']} | "
            f"{z['actual_movements']} | {z['retained_perimeter_pairs']} | "
            f"{z['stock_independent_parity']} |"
        )
    if errors:
        md.extend(["", "## Errors", ""] + [f"- {e}" for e in errors])
    md.extend(["", "A completed job means its process finished, NOT that the"
               "physical map perimeter or HD visuals were fully verified.",
               "Do not merge zone evidence to main without independent review.",
               ""])
    return summary, "\n".join(md)


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--root", type=Path, required=True)
    p.add_argument("--out", type=Path, required=True)
    p.add_argument("--github-summary", type=Path)
    args = p.parse_args()
    result, markdown = summarize(args.root)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(result, indent=2, ensure_ascii=False) + "\n",
                        encoding="utf-8")
    if args.github_summary:
        with args.github_summary.open("a", encoding="utf-8") as f:
            f.write(markdown + "\n")
    print(json.dumps({"status": result["status"], "totals": result["totals"]}))
    return 1 if result["errors"] else 0


if __name__ == "__main__":
    raise SystemExit(main())
