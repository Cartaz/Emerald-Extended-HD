"""ROM-free regression tests for fieldwork evidence auditing."""
import csv
import hashlib
import json
import tempfile
import unittest
from pathlib import Path

from PIL import Image
from research.fieldwork_coverage_audit import audit, load_inventory

COLUMNS = ["global_step", "session", "step", "frame", "group", "number",
           "x", "y", "kind", "source", "independently_stock_compared",
           "sha256_originale", "sha256_hd"]


class FieldworkAuditTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        base = Path(self.tmp.name)
        self.folder = base / "osservazioni sul campo" / "fiction" / "0-9"
        self.folder.mkdir(parents=True)
        self.root = base / "osservazioni sul campo"
        self.inventory_path = base / "inventory.csv"
        self.inventory_path.write_text("group,number,width_metatiles,height_metatiles\n0,9,4,4\n")
        self.rows = []
        self.add_step(1, 1, 1)
        self.add_step(2, 2, 1)
        self.write_csv()

    def add_step(self, n, x, y):
        lo = Image.new("RGBA", (240, 160), (n * 20, 23, 45, 255))
        hi = Image.new("RGBA", (960, 640), (5, 10, 15, 255))
        hi.paste(lo, (360, 240))
        hashes = {}
        for name, im in (("originale", lo), ("hd", hi)):
            path = self.folder / name / f"step_{n:05d}.png"
            path.parent.mkdir(exist_ok=True)
            im.save(path)
            hashes[name] = hashlib.sha256(path.read_bytes()).hexdigest()
        self.rows.append(dict(global_step=str(n), session="A", step=str(n),
                              frame=str(n * 16), group="0", number="9",
                              x=str(x), y=str(y), kind="position_change",
                              source="synthetic-fixture",
                              independently_stock_compared="False",
                              sha256_originale=hashes["originale"],
                              sha256_hd=hashes["hd"]))

    def write_csv(self):
        with (self.folder / "tracciato.csv").open("w", newline="") as f:
            writer = csv.DictWriter(f, fieldnames=COLUMNS)
            writer.writeheader()
            writer.writerows(self.rows)

    def run_audit(self, pixel_check=True):
        return audit(self.root, load_inventory(self.inventory_path),
                     pixel_check=pixel_check)

    def test_valid_pair_and_frontier_not_completion(self):
        r = self.run_audit()
        self.assertEqual(r["errors"], [])
        self.assertEqual(r["totals"]["pairs_checked"], 2)
        self.assertEqual(r["totals"]["unique_tiles"], 2)
        self.assertEqual(r["maps"][0]["neighbor_probe_candidates"], 6)
        self.assertEqual(r["complete_maps"], 0)
        self.assertFalse(r["maps"][0]["physical_perimeter_complete"])

    def test_perimeter_only_keeps_full_trace_without_interior_png(self):
        self.add_step(3, 3, 1)
        self.write_csv()
        for n in (1, 2):
            for kind in ("originale", "hd"):
                (self.folder / kind / f"step_{n:05d}.png").unlink()
        (self.folder / "manifest.json").write_text(
            json.dumps({"screenshot_global_steps": [3]}) + "\n", encoding="utf-8")
        result = self.run_audit()
        self.assertEqual(result["errors"], [])
        self.assertEqual(result["totals"]["steps"], 3)
        self.assertEqual(result["totals"]["pairs_checked"], 1)
        self.assertEqual(result["maps"][0]["retained_screenshot_pairs"], 1)

    def test_reject_unexpected_interior_png_when_manifest_selects_border(self):
        self.add_step(3, 3, 1)
        self.write_csv()
        (self.folder / "manifest.json").write_text(
            json.dumps({"screenshot_global_steps": [3]}) + "\n", encoding="utf-8")
        self.assertTrue(any("unexpected/missing" in e for e in self.run_audit()["errors"]))

    def setup_authenticated_zone_trace(self):
        # Representative public/synthetic fixture of the real zone runner
        # format: every movement has a row, only frontier positions have PNG.
        zone_dir = self.root / "zone-Z01"
        self.folder.parent.rename(zone_dir)
        self.folder = zone_dir / "0-9"
        self.rows[0]["sha256_originale"] = ""
        self.rows[0]["sha256_hd"] = ""
        for mode in ("originale", "hd"):
            (self.folder / mode / "step_00001.png").unlink()
        for row in self.rows:
            row["source"] = "actual_original_BPEI_mGBA_EWRAM_movement"
        (self.folder / "manifest.json").write_text(json.dumps({
            "mapid": "0:9", "status": "IN_PROGRESS", "complete": False,
            "trace_steps": 2, "perimeter_screenshot_pairs": 1,
            "frontier_static_candidates": 4
        }), encoding="utf-8")
        self.write_csv()

    def test_authentic_zone_schema_interior_traversal_without_image(self):
        self.setup_authenticated_zone_trace()
        result = self.run_audit()
        self.assertFalse(result["errors"], result["errors"])
        self.assertEqual(result["totals"]["steps"], 2)
        self.assertEqual(result["totals"]["pairs_checked"], 1)
        self.assertEqual(result["maps"][0]["retained_screenshot_pairs"], 1)
        self.assertEqual(result["complete_maps"], 0)
        self.assertEqual(result["maps"][0]["screenshot_policy"],
                         "authentic_rom_static_frontier_not_physically_certified")

    def test_authenticated_zone_schema_rejects_unpaired_hash(self):
        self.setup_authenticated_zone_trace()
        self.rows[1]["sha256_hd"] = ""
        self.write_csv()
        self.assertTrue(any("unpaired" in e for e in self.run_audit()["errors"]))

    def test_authenticated_zone_schema_rejects_wrong_image_count(self):
        self.setup_authenticated_zone_trace()
        manifest = self.folder / "manifest.json"
        obj = json.loads(manifest.read_text())
        obj["perimeter_screenshot_pairs"] = 2
        manifest.write_text(json.dumps(obj))
        self.assertTrue(any("screenshot count mismatch" in e
                            for e in self.run_audit()["errors"]))

    def test_authenticated_zone_schema_rejects_extra_png(self):
        self.setup_authenticated_zone_trace()
        # A valid PNG not selected in the original movement trace is
        # evidence contamination and must not silently pass auditing.
        Image.new("RGBA", (240, 160)).save(
            self.folder / "originale" / "step_00001.png")
        self.assertTrue(any("unexpected/missing" in e
                            for e in self.run_audit()["errors"]))

    def test_authenticated_zone_schema_rejects_fake_provenance(self):
        self.setup_authenticated_zone_trace()
        self.rows[0]["source"] = "synthetic-fixture"
        self.write_csv()
        self.assertTrue(any("unverified provenance" in e
                            for e in self.run_audit()["errors"]))

    def test_reject_missing_png(self):
        (self.folder / "hd" / "step_00002.png").unlink()
        self.assertTrue(any("missing hd image" in e for e in self.run_audit()["errors"]))

    def test_reject_hash_mismatch(self):
        (self.folder / "hd" / "step_00002.png").write_bytes(b"fake")
        self.assertTrue(any("SHA-256 mismatch" in e for e in self.run_audit()["errors"]))

    def test_reject_nonadjacent_step(self):
        self.rows[1]["x"] = "3"
        self.write_csv()
        self.assertTrue(any("non-adjacent" in e for e in self.run_audit(False)["errors"]))

    def test_detect_center_mismatch_even_with_valid_hash(self):
        path = self.folder / "hd" / "step_00002.png"
        with Image.open(path) as old:
            im = old.copy()
        im.putpixel((360, 240), (222, 111, 0, 255))
        im.save(path)
        self.rows[1]["sha256_hd"] = hashlib.sha256(path.read_bytes()).hexdigest()
        self.write_csv()
        self.assertTrue(any("HD center differs" in e for e in self.run_audit()["errors"]))


if __name__ == "__main__":
    unittest.main()
