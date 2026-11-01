#!/usr/bin/env python3
"""Validate the committed metadata only (without a commercial ROM)."""
import csv
import json
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def csv_rows(name):
    with (ROOT / "data" / name).open("r", newline="", encoding="utf-8-sig") as f:
        return list(csv.DictReader(f))


def validate():
    all_maps = csv_rows("Classificazione_518_mappe.csv")
    indoor = csv_rows("Interni_307_decisioni.csv")
    exceptions = csv_rows("Eccezioni_12_interni.csv")
    inventory = csv_rows("Inventario_518_mappe_ROM_italiana.csv")
    assert len(all_maps) == len(inventory) == 518
    assert len(indoor) == 307
    assert len(exceptions) == 12
    ids = [(int(r["gruppo"]), int(r["mappa"])) for r in all_maps]
    assert len(ids) == len(set(ids))
    assert sorted(ids) == sorted((int(r["group"]),int(r["number"])) for r in inventory)
    types = Counter(r["tipologia"] for r in all_maps)
    assert types == {
        "CITY":9, "TOWN":7, "ROUTE":41, "OCEAN_ROUTE":11,
        "UNDERGROUND":105, "UNDERWATER":14, "INDOOR":307, "SECRET_BASE":24
    }
    assert sum(r["bordo_rom_nero"] == "si" for r in indoor) == 295
    assert sum(r["bordo_rom_nero"] == "no" for r in indoor) == 12
    assert sum(r["azione"] == "NON_ESTENDERE" for r in indoor) == 302
    assert sum(r["azione"] == "VALUTARE_ESTENSIONE" for r in indoor) == 5
    assert { (r["gruppo"],r["mappa"]) for r in exceptions } == {
        (r["gruppo"],r["mappa"]) for r in indoor
        if r["bordo_rom_nero"] == "no"
    }
    summary=json.loads((ROOT/"docs"/"AUDIT_SUMMARY.json").read_text(encoding="utf-8"))
    assert summary["map_count"] == len(all_maps)
    assert summary["indoor"]["total"] == len(indoor)
    print(f"Validated {len(all_maps)} map records, {len(indoor)} indoor, {len(exceptions)} exceptions")


if __name__=="__main__":
    validate()
