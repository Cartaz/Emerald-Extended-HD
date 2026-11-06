#!/usr/bin/env python3
"""Local-first, read-only 518-map BPEI audit: ROM-static and archived evidence.

No simulated visits, no ROM/save mutations, no offscreen correctness claims.
Generated outputs contain map metadata, counters and links only (no ROM pixels).
"""
from __future__ import annotations

import argparse
from collections import defaultdict
import csv
import hashlib
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from research.fieldwork_coverage_audit import audit, load_inventory
ROM_SHA1 = "1692db322400c3141c5de2db38469913ceb1f4d4"
PARITY = (
    (7000, "0:9", True),
    (10700, "1:0", False),
    (12177, "1:0", False),
)
FIELDS = (
    "zone", "map_id", "name", "category", "width", "height",
    "static_metatiles", "static_mismatches", "archived_logs",
    "archived_steps", "archived_distinct_tiles", "archived_pairs",
    "observed_outer_rectangle_tiles", "total_outer_rectangle_tiles",
    "independent_stock_center_frames", "physical_perimeter_verified",
    "hd_offscreen_verified", "status",
)


def catalog(root: Path) -> tuple[list[dict], dict]:
    manifest = json.loads((root / "docs/fieldwork-zones/manifest.json").read_text(encoding="utf-8"))
    if manifest.get("map_count") != 518 or len(manifest.get("zones", [])) != 20:
        raise ValueError("Expected original 20-zone/518-map manifest")
    classification = {}
    with (root / "data/Classificazione_518_mappe.csv").open(encoding="utf-8-sig", newline="") as fh:
        for item in csv.DictReader(fh):
            key = f"{int(item['gruppo'])}:{int(item['mappa'])}"
            if key in classification:
                raise ValueError(f"Duplicate classification ID {key}")
            classification[key] = item
    assigned, zones = [], {}
    for zone in manifest["zones"]:
        zid = zone["id"]
        if zid in zones or zone["map_count"] != len(zone["maps"]):
            raise ValueError(f"Duplicate/malformed zone {zid}")
        zones[zid] = zone
        for item in zone["maps"]:
            if item["id"] != f"{item['group']}:{item['number']}":
                raise ValueError("Malformed map id")
            assigned.append((item["id"], zid, item))
    ids = [x[0] for x in assigned]
    if len(ids) != 518 or len(set(ids)) != 518 or set(ids) != set(classification):
        raise ValueError("518 map classification and manifest disagree")
    return assigned, classification


def verified_local_samples(root: Path) -> dict[str, list[int]]:
    samples = defaultdict(list)
    for frame, mid, expected_ext in PARITY:
        path = root / "_migration" / f"windows-hd-stock-parity-frame-{frame:06d}.json"
        if not path.is_file():
            continue
        result = json.loads(path.read_text(encoding="utf-8"))
        if (result.get("frame") == frame
                and result.get("same_rgb") is True
                and result.get("center_mismatches") == 0
                and result.get("stock_exit") == 0
                and result.get("hd_exit") == 0
                and result.get("extension_active") is expected_ext):
            samples[mid].append(frame)
    return samples


def build_report(root: Path, evidence: dict, reference: dict,
                 native: dict) -> dict:
    assigned, classification = catalog(root)
    if (reference.get("maps") != 518 or reference.get("connections") != 134
            or reference.get("metatile_mismatches") != 0
            or reference.get("invalid_connection_copy_regions") != 0):
        raise ValueError("Original-fieldmap 518 reference audit did not pass")
    if (native.get("maps") != 518 or native.get("identical") != 518
            or native.get("mismatches") or native.get("errors")):
        raise ValueError("Independent native/Python 518 static render audit did not pass")
    if evidence.get("errors") or evidence.get("complete_maps") != 0:
        raise ValueError("Archive has invalid metadata or unsupported completion claim")
    records = defaultdict(list)
    for item in evidence["maps"]:
        records[item["id"]].append(item)
    if not set(records).issubset({id_ for id_, _, _ in assigned}):
        raise ValueError("Archive contains unassigned map")
    # Distinct observed positions are deduplicated across all archived sessions.
    observed = defaultdict(set)
    for path in (root / "osservazioni sul campo").rglob("tracciato.csv"):
        mapid = path.parent.name.replace("-", ":")
        if mapid not in classification:
            raise ValueError(f"Unexpected archive path: {path}")
        with path.open(encoding="utf-8-sig", newline="") as fh:
            for item in csv.DictReader(fh):
                observed[mapid].add((int(item["x"]), int(item["y"])))
    samples = verified_local_samples(root)
    rows = []
    for mid, zid, assignment in assigned:
        meta = classification[mid]
        w, h = int(meta["larghezza_metatile"]), int(meta["altezza_metatile"])
        if (w != int(assignment.get("width", w))
                or h != int(assignment.get("height", h))):
            raise ValueError(f"Map size mismatch {mid}")
        observed_set = observed.get(mid, set())
        outer = sum(x in (0, w - 1) or y in (0, h - 1) for x, y in observed_set)
        logs = records[mid]
        rows.append({
            "zone": zid, "map_id": mid, "name": assignment.get("name", meta["nome"]),
            "category": meta["tipologia"], "width": w, "height": h,
            "static_metatiles": "PASS", "static_mismatches": 0,
            "archived_logs": len(logs),
            "archived_steps": sum(m["steps"] for m in logs),
            "archived_distinct_tiles": len(observed_set),
            "archived_pairs": sum(m["retained_screenshot_pairs"] for m in logs),
            "observed_outer_rectangle_tiles": outer,
            "total_outer_rectangle_tiles": 2 * (w + h) - 4 if w > 1 and h > 1 else None,
            "independent_stock_center_frames": samples[mid],
            "physical_perimeter_verified": False, "hd_offscreen_verified": False,
            "status": "IN_PROGRESS" if logs else "STATIC_ONLY",
        })
    if sum(r["archived_steps"] for r in rows) != evidence["totals"]["steps"]:
        raise ValueError("Archive trace totals inconsistent")
    if sum(r["archived_pairs"] for r in rows) != evidence["totals"]["pairs_checked"]:
        raise ValueError("Archive image totals inconsistent")
    if sum(r["archived_logs"] for r in rows) != evidence["totals"]["maps"]:
        raise ValueError("Archive log count inconsistent")
    zones = []
    for zid in sorted({r["zone"] for r in rows}):
        members = [r for r in rows if r["zone"] == zid]
        zones.append(dict(zone=zid, assigned=len(members),
                          with_archives=sum(r["archived_logs"] > 0 for r in members),
                          static_only=sum(r["status"] == "STATIC_ONLY" for r in members),
                          archived_steps=sum(r["archived_steps"] for r in members),
                          archived_pairs=sum(r["archived_pairs"] for r in members),
                          fully_verified=0))
    summary = {
        "game_code": "BPEI", "rom_sha1": ROM_SHA1,
        "level_1_geometry_static": "PASS",
        "level_2_native_python_static": "PASS",
        "level_3_archive_integrity": "PASS",
        "level_4_independent_stock_perimeter": "NOT_COMPLETE",
        "level_5_hd_offscreen_authenticity": "NOT_COMPLETE",
        "maps_assigned": len(rows), "zones": len(zones),
        "maps_static_geometry_pass": len(rows),
        "maps_static_native_pass": len(rows),
        "maps_with_archived_movement_logs": sum(r["archived_logs"] > 0 for r in rows),
        "maps_with_no_archived_movement_logs": sum(r["archived_logs"] == 0 for r in rows),
        "archived_log_folders": evidence["totals"]["maps"],
        "archived_steps": evidence["totals"]["steps"],
        "archived_screenshot_pairs_checked": evidence["totals"]["pairs_checked"],
        "distinct_tiles_across_archived_maps": sum(r["archived_distinct_tiles"] for r in rows),
        "locally_stock_compared_sample_maps": sum(bool(v) for v in samples.values()),
        "certified_complete_maps": 0,
        "certified_complete_zones": 0,
        "explanation": "All ROM map data/static renderers checked. Archived images checked against their own crop and file hashes; gameplay access, all physical frontiers and HD offscreen fidelity are not certified.",
    }
    return dict(summary=summary, zones=zones, maps=rows)


HTML = r"""<!doctype html><html lang="it"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Hoenn · Audit 518 mappe</title>
<style>
:root{color-scheme:dark;font-family:system-ui,sans-serif;background:#141414;color:#ececec}
body{margin:0 auto;max-width:1400px;padding:24px}
h1{font-size:clamp(24px,4vw,40px);margin:0 0 8px}p{color:#bbb;line-height:1.5}
em{color:#ff8d3a;font-style:normal;font-weight:700}
.metrics{display:grid;grid-template-columns:repeat(auto-fit,minmax(190px,1fr));gap:12px;margin:25px 0}
.metric{border:1px solid #343434;border-radius:14px;background:#1e1e1e;padding:18px}
.metric strong{font-size:28px;color:#ff8d3a;display:block}.metric span{font-size:13px;color:#aaa}
.filters{display:flex;gap:10px;flex-wrap:wrap;margin:20px 0}
input,select{border:1px solid #444;border-radius:9px;color:#eee;background:#252525;padding:12px;font:inherit}
input{min-width:230px;flex:1}select{flex:0 1 185px}
.table-wrap{overflow:auto;border:1px solid #363636;border-radius:13px}
table{border-collapse:collapse;width:100%;white-space:nowrap}
th,td{padding:11px 12px;text-align:left;border-bottom:1px solid #333;font-size:13px}
th{background:#282828;position:sticky;top:0}tr:hover{background:#242424}
.status{color:#ff9b54}.static{color:#999}.sub{font-size:12px;color:#aaa}
footer{margin-top:20px;color:#aaa;font-size:13px}
</style></head><body><h1>Hoenn · controllo 518 mappe</h1>
<p><em>Attenzione:</em> tutte le 518 mappe hanno superato le verifiche <b>statiche</b>.
Nessun perimetro è stato certificato come interamente esplorato nel gioco originale.</p>
<div class="metrics" id="metrics"></div>
<div class="filters"><input type="search" id="query" placeholder="Cerca mappa, ID o nome...">
<select id="zone"><option value="">Tutte le 20 zone</option></select>
<select id="state"><option value="">Tutti gli stati</option>
<option value="IN_PROGRESS">Con archivio di movimenti</option>
<option value="STATIC_ONLY">Solo controllo statico</option></select></div>
<p id="found" class="sub"></p><div class="table-wrap"><table>
<thead><tr><th>Zona</th><th>Mappa</th><th>Nome tecnico</th><th>Tipo</th><th>Statico</th><th>Tracce</th><th>Celle</th><th>Coppie</th><th>Stock (frame)</th><th>Stato</th></tr></thead>
<tbody id="table"></tbody></table></div>
<footer>Registro locale dai metadati della ROM italiana BPEI e dai tracciati conservati.
I frame stock misurano il solo centro originale 240×160, non certificano il perimetro o i pixel HD esterni.</footer>
<script>
const data=__PAYLOAD__;
const summary=data.summary, rows=data.maps;
const el=id=>document.getElementById(id);
const metrics=[['518 / 518','Mappe verificate staticamente'],
[summary.maps_with_archived_movement_logs,'Mappe con tracciati archiviati'],
[summary.archived_screenshot_pairs_checked,'Coppie archiviate controllate'],
[summary.certified_complete_maps,'Mappe con perimetro certificato']];
el('metrics').innerHTML=metrics.map(([v,t])=>'<div class="metric"><strong>'+v+'</strong><span>'+t+'</span></div>').join('');
for(const id of [...new Set(rows.map(m=>m.zone))].sort()){
let opt=document.createElement('option'); opt.value=id; opt.textContent=id;
el('zone').append(opt);}
function update(){
const q=el('query').value.trim().toLowerCase(), z=el('zone').value,s=el('state').value;
let filtered=rows.filter(m=>(!z||m.zone===z)&&(!s||m.status===s)&&
(!q||[m.zone,m.map_id,m.name,m.category].some(t=>String(t).toLowerCase().includes(q))));
el('found').textContent=filtered.length+' mappe mostrate su '+rows.length;
el('table').replaceChildren(...filtered.map(m=>{
let tr=document.createElement('tr');
let cols=[m.zone,m.map_id,m.name,m.category,'PASS',m.archived_steps,
m.archived_distinct_tiles,m.archived_pairs,m.independent_stock_center_frames.join(', ')||'—',
m.status==='IN_PROGRESS'?'IN CORSO':'SOLO STATICO'];
for(const [i,v] of cols.entries()){let td=document.createElement('td');td.textContent=v;
if(i===9)td.className=m.status==='IN_PROGRESS'?'status':'static';tr.append(td);}return tr;}));
}
for(const id of ['query','zone','state'])el(id).addEventListener('input',update);
update();
</script></body></html>
"""


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=ROOT / "local-output/hoenn_518_2026_11_06")
    parser.add_argument("--pixel-check", action="store_true", help="Pillow check original/HD archived crop for all captures")
    args = parser.parse_args()
    rom = ROOT / "Pokemon - Versione Smeraldo.gba"
    with rom.open("rb") as f:
        fingerprint = hashlib.file_digest(f, "sha1").hexdigest()
    if fingerprint != ROM_SHA1:
        raise SystemExit("REFUSED: BPEI dump SHA1 mismatch")
    refpath = args.out / "fieldmap_reference_summary.json"
    nativepath = args.out / "native_parity_518.json"
    if not refpath.exists() or not nativepath.exists():
        raise SystemExit("Run the original fieldmap and native render 518-map audits first")
    reference = json.loads(refpath.read_text(encoding="utf-8"))
    native = json.loads(nativepath.read_text(encoding="utf-8"))
    evidence = audit(ROOT / "osservazioni sul campo",
                     load_inventory(ROOT / "data/Inventario_518_mappe_ROM_italiana.csv"),
                     pixel_check=args.pixel_check)
    report = build_report(ROOT, evidence, reference, native)
    args.out.mkdir(parents=True, exist_ok=True)
    (args.out / "hoenn_518_control.json").write_text(json.dumps(report, ensure_ascii=False, indent=2)+"\n",encoding="utf-8")
    with (args.out / "hoenn_518_control.csv").open("w",encoding="utf-8-sig",newline="") as f:
        writer=csv.DictWriter(f,fieldnames=FIELDS)
        writer.writeheader()
        for row in report["maps"]:
            copy={key:row[key] for key in FIELDS}
            copy["independent_stock_center_frames"]=";".join(map(str,copy["independent_stock_center_frames"]))
            writer.writerow(copy)
    (args.out / "hoenn_518_dashboard.html").write_text(
        HTML.replace("__PAYLOAD__",json.dumps(report,ensure_ascii=False).replace("</","<\\/"))+"\n",
        encoding="utf-8")
    print(json.dumps(report["summary"],ensure_ascii=False,indent=2))
    return 0


if __name__=="__main__":
    raise SystemExit(main())
