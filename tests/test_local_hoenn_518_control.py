"""ROM-free tests for the conservative 518-map local status ledger."""
from __future__ import annotations
import csv
import json
from pathlib import Path
import sys
import tempfile
import unittest

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT))
from research.local_hoenn_518_control import build_report,verified_local_samples


class HoennLocalLedgerTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory(prefix="hoenn-ledger-test-")
        self.root=Path(self.temp.name)
        (self.root/"docs/fieldwork-zones").mkdir(parents=True)
        (self.root/"data").mkdir()
        (self.root/"osservazioni sul campo").mkdir()
        (self.root/"_migration").mkdir()
        zones=[]
        for zone in range(20):
            entries=[]
            for n in range(zone*26,min((zone+1)*26,518)):
                entries.append({"group":0,"number":n,"id":f"0:{n}",
                                "name":f"FixtureMap{n}","width":2,"height":2})
            zones.append({"id":f"Z{zone+1:02d}","map_count":len(entries),"maps":entries})
        (self.root/"docs/fieldwork-zones/manifest.json").write_text(
            json.dumps({"map_count":518,"zones":zones}),encoding="utf-8")
        with (self.root/"data/Classificazione_518_mappe.csv").open(
                "w",encoding="utf-8",newline="") as f:
            writer=csv.DictWriter(f,fieldnames=[
                "gruppo","mappa","nome","tipologia","larghezza_metatile","altezza_metatile"])
            writer.writeheader()
            for n in range(518):
                writer.writerow({"gruppo":0,"mappa":n,"nome":f"FixtureMap{n}",
                                 "tipologia":"ROUTE","larghezza_metatile":2,
                                 "altezza_metatile":2})
        self.ref={"maps":518,"connections":134,"metatile_mismatches":0,
                  "invalid_connection_copy_regions":0}
        self.native={"maps":518,"identical":518,"mismatches":[],"errors":[]}

    def tearDown(self):
        self.temp.cleanup()

    def evidence(self,maps=()):
        return {"maps":list(maps),"totals":{
            "maps":len(maps),
            "steps":sum(m["steps"] for m in maps),
            "pairs_checked":sum(m["retained_screenshot_pairs"] for m in maps)},
            "complete_maps":0,"errors":[]}

    def test_empty_archives_do_not_become_visited(self):
        result=build_report(self.root,self.evidence(),self.ref,self.native)
        summary=result["summary"]
        self.assertEqual(summary["maps_assigned"],518)
        self.assertEqual(summary["maps_with_archived_movement_logs"],0)
        self.assertEqual(summary["maps_with_no_archived_movement_logs"],518)
        self.assertEqual(summary["locally_stock_compared_sample_maps"],0)
        self.assertEqual(summary["certified_complete_maps"],0)
        self.assertEqual(len(result["zones"]),20)
        self.assertTrue(all(r["status"]=="STATIC_ONLY" for r in result["maps"]))

    def test_archive_movement_is_not_certified_perimeter(self):
        folder=self.root/"osservazioni sul campo/albanova/0-0"
        folder.mkdir(parents=True)
        (folder/"tracciato.csv").write_text("x,y\n0,0\n0,1\n",encoding="utf-8")
        archive=self.evidence([{"id":"0:0","steps":2,"retained_screenshot_pairs":0}])
        result=build_report(self.root,archive,self.ref,self.native)
        first=next(m for m in result["maps"] if m["map_id"]=="0:0")
        self.assertEqual(first["status"],"IN_PROGRESS")
        self.assertEqual(first["archived_distinct_tiles"],2)
        self.assertEqual(first["archived_steps"],2)
        self.assertFalse(first["physical_perimeter_verified"])
        self.assertEqual(result["summary"]["certified_complete_maps"],0)
        self.assertEqual(result["summary"]["maps_with_archived_movement_logs"],1)

    def test_stock_samples_require_verified_real_frame(self):
        folder=self.root/"_migration"
        good={"frame":7000,"same_rgb":True,"center_mismatches":0,
              "stock_exit":0,"hd_exit":0,"extension_active":True}
        (folder/"windows-hd-stock-parity-frame-007000.json").write_text(
            json.dumps(good),encoding="utf-8")
        bad={**good,"frame":10700,"extension_active":True}
        (folder/"windows-hd-stock-parity-frame-010700.json").write_text(
            json.dumps(bad),encoding="utf-8")
        self.assertEqual(dict(verified_local_samples(self.root)),{"0:9":[7000]})
        report=build_report(self.root,self.evidence(),self.ref,self.native)
        self.assertEqual(report["summary"]["locally_stock_compared_sample_maps"],1)
        self.assertEqual(report["summary"]["certified_complete_maps"],0)

    def test_native_mismatch_blocks_global_pass(self):
        bad={**self.native,"identical":517}
        with self.assertRaises(ValueError):
            build_report(self.root,self.evidence(),self.ref,bad)


if __name__=="__main__":
    unittest.main()
