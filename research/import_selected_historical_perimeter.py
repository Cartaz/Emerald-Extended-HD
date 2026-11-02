#!/usr/bin/env python3
"""Import pre-existing (not newly generated) authentic Albanova perimeter screenshots.

Only 21 paired PNGs are retained from an already completed 88-move playthrough.
Full trace for those 88 movements is preserved, with reindexed global_step IDs.
Never consider geometric ROM-border photos proof of physical perimeter completion.
"""
from __future__ import annotations
import base64
import csv
import hashlib
import io
import json
from pathlib import Path
from zipfile import ZipFile
from PIL import Image

PARTS=Path("fieldwork-inbox/historical-88-selected")
BASE=Path("osservazioni sul campo/albanova")
ZIP_SHA256="69990c595758fbcd298410798547d3bbe193d1f271dd3ee269d02cca753312e2"
FIELDS=("global_step","session","step","frame","group","number","x","y","kind",
        "source","independently_stock_compared","sha256_originale","sha256_hd")
DIMENSIONS={"0-9":(20,20),"1-0":(11,9)}

def loadrows(path):
    if not path.exists():return []
    with path.open(encoding="utf-8",newline="") as f:return list(csv.DictReader(f))

def write_rows(path,rows):
    path.parent.mkdir(parents=True,exist_ok=True)
    with path.open("w",encoding="utf-8",newline="") as f:
        writer=csv.DictWriter(f,fieldnames=FIELDS,lineterminator="\n")
        writer.writeheader();writer.writerows(rows)

def run():
    parts=sorted(PARTS.glob("part_*.b64"))
    if len(parts)!=6:raise ValueError("Six authenticated archive chunks required")
    raw=base64.b64decode("".join(p.read_text().strip() for p in parts),validate=True)
    if hashlib.sha256(raw).hexdigest()!=ZIP_SHA256:raise ValueError("Archive integrity mismatch")
    summary={"source":"historical authentic mGBA 0.10.5 evidence, NOT a newly executed runtime session",
             "independent_stock_parity":"NOT_DONE","complete_maps":0,"maps":[]}
    with ZipFile(io.BytesIO(raw)) as archive:
        data=json.loads(archive.read("manifest.json"))
        if sorted(data["maps"])!=sorted(DIMENSIONS):raise ValueError("Map set mismatch")
        for mid,(w,h) in DIMENSIONS.items():
            folder=BASE/mid
            rows=loadrows(folder/"tracciato.csv")
            manifest=json.loads((folder/"manifest.json").read_text(encoding="utf-8"))
            old=len(rows)
            kept=set(manifest["screenshot_global_steps"])
            known={(int(r["x"]),int(r["y"])) for r in rows if int(r["global_step"]) in kept}
            newrows=data["maps"][mid]["new_rows"]
            image_indices=set(data["maps"][mid]["image_steps"])
            if mid=="1-0" and (len(newrows)!=87 or len(image_indices)!=21):
                raise ValueError("Unexpected archived interior coverage")
            if mid=="0-9" and (len(newrows)!=1 or image_indices):
                raise ValueError("Unexpected archived outdoor coverage")
            if any(r["session"]=="H-Brendan-House-real-traversal" for r in rows):
                raise ValueError("Previously imported historical session already exists")
            moved=0;photos=0
            for src in newrows:
                number=int(src["global_step"])
                x,y=int(src["x"]),int(src["y"])
                if not (0<=x<w and 0<=y<h and src["kind"]=="position_change"):
                    raise ValueError("Invalid authentic trace entry")
                newnum=old+1
                current=dict(src)
                current["global_step"]=str(newnum)
                current["sha256_originale"]=""
                current["sha256_hd"]=""
                if number in image_indices and (x,y) not in known:
                    if not (x in (0,w-1) or y in (0,h-1)):
                        raise ValueError("Image is not on outer ROM layout")
                    files={}
                    for kind in ("originale","hd"):
                        b=archive.read(f"{mid}/{kind}/step_{number:05d}.png")
                        if hashlib.sha256(b).hexdigest()!=src["sha256_"+kind]:
                            raise ValueError(f"Authenticity SHA mismatch {mid}/{number}/{kind}")
                        files[kind]=b
                    with Image.open(io.BytesIO(files["originale"])) as lo, Image.open(io.BytesIO(files["hd"])) as hi:
                        if lo.size!=(240,160) or hi.size!=(960,640):
                            raise ValueError("Screenshot shape mismatch")
                        if lo.convert("RGBA").tobytes()!=hi.crop((360,240,600,400)).convert("RGBA").tobytes():
                            raise ValueError("HD center != authentic mGBA original")
                    for kind in ("originale","hd"):
                        filename=folder/kind/f"step_{newnum:05d}.png"
                        filename.parent.mkdir(parents=True,exist_ok=True)
                        if filename.exists():raise ValueError("Refusing screenshot overwrite")
                        filename.write_bytes(files[kind])
                        current["sha256_"+kind]=src["sha256_"+kind]
                    kept.add(newnum);known.add((x,y));photos+=1
                rows.append(current)
                moved+=1;old+=1
            write_rows(folder/"tracciato.csv",rows)
            manifest["step_count"]=len(rows)
            manifest["retained_screenshot_pairs"]=len(kept)
            manifest["screenshot_global_steps"]=sorted(kept)
            manifest["complete"]=False
            manifest["sessions"]=list(dict.fromkeys([*manifest.get("sessions",[]),
                                                      "H-Brendan-House-real-traversal"]))
            manifest["independent_stock_cross_process_parity"]="NOT_DONE"
            manifest["screenshot_policy"]="ROM_LAYOUT_OUTER_BORDER_UNIQUE_COORDINATES"
            manifest["status_note"]="Imported authentic prior gameplay trace and only original/HD border PNG pairs; physical perimeter remains incomplete."
            (folder/"manifest.json").write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
            (folder/"README.md").write_text(
                f"# Albanova {mid} — fieldwork archive status\n\n"
                f"Total verified movement records: **{len(rows)}**. Authentic perimeter screenshot pairs: **{len(kept)}**. "
                f"The imported historical session added **{moved} movements** and **{photos} images pairs** "
                "from an existing private BPEI mGBA capture archive. This import is not a fresh game run. "
                "**Map IN_PROGRESS**, independent stock parity not done.\n",encoding="utf-8")
            summary["maps"].append({"map_id":mid,"historic_movements_imported":moved,
                                    "authentic_new_border_pairs":photos,"total_moves":len(rows),
                                    "total_pairs":len(kept)})
    root=BASE.parent
    all_rows=list(root.rglob("tracciato.csv"))
    totals={"moves":sum(len(loadrows(p)) for p in all_rows),
            "pairs":sum(len(json.loads((p.parent/"manifest.json").read_text())["screenshot_global_steps"]) for p in all_rows)}
    summary["totals"]=totals
    (root/"README.md").write_text(
        f"# Osservazioni sul campo — bordi del rendering\n\n**{totals['moves']} movimenti confermati nei tracciati, "
        f"{totals['pairs']} coppie fotografiche originale/HD limitate a posizioni geometriche di bordo, "
        "nessun perimetro completamente certificato**.\n\n"
        "Gli screenshot delle altre posizioni non sono richiesti. "
        "Il tracciato mantiene ogni passo; il manifest di ogni mappa contiene i \`screenshot_global_steps\` conservati. "
        "Le foto di bordi geometrici non dimostrano che tutti i limiti fisicamente accessibili siano stati esplorati; "
        "servono collisioni, warp e confronto indipendente stock mGBA.\n\n"
        "[Audit perimetri](../../docs/QA_FIELD_PERIMETER_CLEANUP_2026_11_02.md).\n",encoding="utf-8")
    report=Path("docs/QA_HISTORIC_88_PERIMETER_IMPORT_2026_11_02.json")
    report.write_text(json.dumps(summary,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
    print("Historical perimeter import:",json.dumps(summary,ensure_ascii=False))

if __name__=="__main__":
    run()
