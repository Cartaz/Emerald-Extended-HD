"""ROM-free validation of genuine evidence importer and strict fail-closed gates."""
from __future__ import annotations
import csv
import hashlib
import json
from pathlib import Path
import struct
import tempfile
import unittest

from PIL import Image

from research.import_zone_artifact import audit_and_install
from research.fieldwork_coverage_audit import audit
from research.fieldwork_zone_plan import zone_inventory


class ZoneEvidenceImportTests(unittest.TestCase):
    def setup_fixture(self, root: Path, dimensions=(960,640)):
        src = root / "src"
        dst = root / "repo"
        d = src / "maps" / "26-31"
        (d / "originale").mkdir(parents=True)
        (d / "hd").mkdir(parents=True)
        dst.mkdir()
        filename = "step_00001.png"
        orig = Image.new("RGBA", (240, 160), (42, 61, 83, 255))
        hd = Image.new("RGBA", dimensions, (0, 0, 0, 255))
        hd.paste(orig, ((dimensions[0]-240)//2,(dimensions[1]-160)//2))
        orig.save(d / "originale" / filename)
        hd.save(d / "hd" / filename)
        def digest(p):
            return hashlib.sha256(p.read_bytes()).hexdigest()
        trace = {
            "global_step": "1", "session": "Z19-synthetic", "step": "1",
            "frame": "315", "group": "26", "number": "31",
            "x": "4", "y": "8", "kind": "position_change",
            "source": "actual_original_BPEI_mGBA_EWRAM_movement",
            "independently_stock_compared": "False",
            "sha256_originale": digest(d / "originale" / filename),
            "sha256_hd": digest(d / "hd" / filename),
        }
        with (d / "tracciato.csv").open("w", newline="") as f:
            writer = csv.DictWriter(f, fieldnames=list(trace))
            writer.writeheader()
            writer.writerow(trace)
        (d / "manifest.json").write_text(json.dumps({
            "mapid": "26:31", "complete": False, "trace_steps": 1,
            "perimeter_screenshot_pairs": 1,
        }))
        maps = [{"mapid": x["id"], "complete": False, "trace_steps":
                 1 if x["id"] == "26:31" else 0}
                for x in zone_inventory("Z19")]
        (src / "result.json").write_text(json.dumps({
            "zone": "Z19", "status": "IN_PROGRESS", "rom_code": "BPEI",
            "map_completion_claims": 0, "map_count": len(maps),
            "maps": maps, "actual_movements": 1, "observed_maps": 1,
            "retained_perimeter_pairs": 1,
            "stock_independent_parity": {"status": "PASS"},
        }))
        return src, dst

    def test_current_and_historical_viewports_share_exact_native_gate(self):
        for dimensions in ((480,320),(960,640)):
            with self.subTest(dimensions=dimensions), tempfile.TemporaryDirectory() as tmp:
                src,dst=self.setup_fixture(Path(tmp),dimensions)
                manifest=src/"maps/26-31/manifest.json"
                data=json.loads(manifest.read_text());data["status"]="IN_PROGRESS"
                manifest.write_text(json.dumps(data))
                report=audit_and_install(src,dst,"Z19",123)
                self.assertEqual(report["perimeter_pairs"],1)
                checked=audit(dst/"osservazioni sul campo",{(26,31):(10,12)},pixel_check=True)
                self.assertFalse(checked["errors"],checked["errors"])
                self.assertEqual(checked["totals"]["pairs_checked"],1)

    def test_import_and_never_overwrite(self):
        with tempfile.TemporaryDirectory() as tmp:
            src, dst = self.setup_fixture(Path(tmp))
            report = audit_and_install(src, dst, "Z19", 123)
            self.assertEqual(report["status"], "EVIDENCE_IMPORTED_NOT_CERTIFIED")
            self.assertEqual(report["perimeter_pairs"], 1)
            self.assertTrue((dst / "osservazioni sul campo" / "zone-Z19" /
                             "26-31" / "originale" / "step_00001.png").is_file())
            with self.assertRaises(ValueError):
                audit_and_install(src, dst, "Z19", 123)

    def test_repeat_observation_in_distinct_run_keeps_previous_photo_unchanged(self):
        with tempfile.TemporaryDirectory() as tmp:
            src, dst = self.setup_fixture(Path(tmp))
            manifest = src / "maps" / "26-31" / "manifest.json"
            m = json.loads(manifest.read_text())
            m["status"] = "IN_PROGRESS"
            manifest.write_text(json.dumps(m))
            audit_and_install(src, dst, "Z19", 123)
            legacy = (dst / "osservazioni sul campo" / "zone-Z19" /
                      "26-31" / "originale" / "step_00001.png")
            legacy_hash = hashlib.sha256(legacy.read_bytes()).hexdigest()
            report = audit_and_install(src, dst, "Z19", 124, run_scoped=True)
            self.assertTrue(report["run_scoped"])
            run_copy = (dst / "osservazioni sul campo" / "zone-Z19" /
                        "runs" / "run-124" / "26-31" / "originale" /
                        "step_00001.png")
            self.assertTrue(run_copy.is_file())
            self.assertEqual(hashlib.sha256(run_copy.read_bytes()).hexdigest(), legacy_hash)
            self.assertEqual(hashlib.sha256(legacy.read_bytes()).hexdigest(), legacy_hash)
            with self.assertRaises(ValueError):
                audit_and_install(src, dst, "Z19", 124, run_scoped=True)
            report_map = audit(
                dst / "osservazioni sul campo", {(26, 31): (10, 12)},
                pixel_check=True)
            self.assertFalse(report_map["errors"], report_map["errors"])
            self.assertEqual(report_map["totals"]["maps"], 2)
            self.assertEqual(report_map["totals"]["pairs_checked"], 2)
            self.assertEqual(report_map["complete_maps"], 0)

    def test_run_scope_rejects_forged_destination_and_invalid_id(self):
        with tempfile.TemporaryDirectory() as tmp:
            src, dst = self.setup_fixture(Path(tmp))
            for bad in (-1, 0, True, 10**13):
                with self.subTest(run_id=bad):
                    with self.assertRaises(ValueError):
                        audit_and_install(src, dst, "Z19", bad, run_scoped=True)
            with self.assertRaises(ValueError):
                audit_and_install(src, dst, "Z19", 123, run_scoped="yes")
            self.assertFalse((dst / "osservazioni sul campo").exists())

    def test_reject_corrupted_png_or_extraneous_content(self):
        with tempfile.TemporaryDirectory() as tmp:
            src, dst = self.setup_fixture(Path(tmp))
            target = src / "maps" / "26-31" / "hd" / "step_00001.png"
            target.write_bytes(target.read_bytes() + b"corrupt")
            with self.assertRaises(ValueError):
                audit_and_install(src, dst, "Z19", 123)
            self.assertFalse((dst / "osservazioni sul campo").exists())

    def test_reject_missing_stock_parity_or_mismatched_zone(self):
        with tempfile.TemporaryDirectory() as tmp:
            src, dst = self.setup_fixture(Path(tmp))
            report_file = src / "result.json"
            report = json.loads(report_file.read_text())
            report["stock_independent_parity"]["status"] = "MISMATCH"
            report_file.write_text(json.dumps(report))
            with self.assertRaises(ValueError):
                audit_and_install(src, dst, "Z19", 123)
            with self.assertRaises(ValueError):
                audit_and_install(src, dst, "Z18", 123)


if __name__ == "__main__":
    unittest.main()
