#!/usr/bin/env python3
"""Summarize actual mGBA map transitions without inventing visited locations.

Reads sanitized runner logs; does NOT infer playability, HMs, sprites, camera
fidelity, or unexplored locations. Uses repo's 518-map ROM-derived catalog.
"""
import argparse
import csv
import json
import re
from pathlib import Path

HEADLESS = re.compile(r"\bMAP frame=(\d+) group=(\d+) number=(\d+)\b")
SDL = re.compile(r"\bworld-map-change:(\d+):(\d+) frame=(\d+)\b")


def transitions(text):
    for line in text.splitlines():
        a = HEADLESS.search(line)
        if a:
            yield {"frame": int(a[1]), "group": int(a[2]),
                   "number": int(a[3]), "runner": "stock_scout"}
            continue
        a = SDL.search(line)
        if a:
            yield {"frame": int(a[3]), "group": int(a[1]),
                   "number": int(a[2]), "runner": "hd_experimental"}


def summarize(catalog_rows, log):
    rows = {}
    for r in catalog_rows:
        key = (int(r["gruppo"]), int(r["mappa"]))
        if key in rows:
            raise ValueError("duplicate catalog key")
        rows[key] = {
            "group": key[0], "number": key[1], "name": r["nome"],
            "map_type": r["tipologia"], "status": "NOT_VISITED",
            "first_frame": None, "runner": None,
            "camera_verified": False, "hd_pixel_parity_verified": False,
            "hms_verified": False, "bike_verified": False
        }
    if len(rows) != 518:
        raise ValueError(f"catalog has {len(rows)} entries rather than 518")
    unknown = []
    observed = []
    for event in transitions(log):
        key = (event["group"],event["number"])
        if key not in rows:
            unknown.append(event)
            continue
        r = rows[key]
        if r["first_frame"] is None or event["frame"] < r["first_frame"]:
            r["first_frame"] = event["frame"]
            r["runner"] = event["runner"]
        # A detected MapHeader is evidence of a loaded map, but not proof of
        # movement, warp continuity or pixel identity.
        r["status"] = "OBSERVED_IN_EMULATOR"
        observed.append(event)
    return {"total":len(rows), "observed":sum(v["status"]=="OBSERVED_IN_EMULATOR" for v in rows.values()),
            "events":len(observed),"unmatched_events":unknown,
            "rows":list(rows.values()),
            "note":"Observed MapHeader is not an explored/validated map. HMs, camera, pixel fidelity and collisions unverified."}


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--catalog",type=Path,default=Path(__file__).resolve().parents[1]/"data"/"Classificazione_518_mappe.csv")
    p.add_argument("--log",type=Path,required=True)
    p.add_argument("--output",type=Path,required=True)
    a=p.parse_args()
    with a.catalog.open(encoding="utf-8-sig",newline="") as f:
        rows=list(csv.DictReader(f))
    summary=summarize(rows,a.log.read_text(encoding="utf-8",errors="replace"))
    a.output.parent.mkdir(parents=True,exist_ok=True)
    a.output.write_text(json.dumps(summary,ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
    print(f"{summary['observed']}/518 loaded maps observed; {summary['events']} trace events; {len(summary['unmatched_events'])} unknown IDs. No gameplay fidelity claims.")


if __name__=="__main__":main()
