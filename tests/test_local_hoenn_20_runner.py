"""ROM-free, fail-closed Windows 20-zone coordinator tests."""
import csv
import json
import tempfile
import unittest
from pathlib import Path

from research.hoenn_matrix_control import validate_manifest
from research.local_hoenn_20_runner import (ALL_ZONES, FIELDS,
    read_trace, run_job, validated_seed, zone_ids)


class LocalTwentyZonesTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.manifest = validate_manifest()

    def test_unique_owner_for_all_518(self):
        self.assertEqual(len(ALL_ZONES), 20)
        assigned = [mid for zone in ALL_ZONES
                    for mid in zone_ids(self.manifest, zone)]
        self.assertEqual(len(assigned), 518)
        self.assertEqual(len(set(assigned)), 518)

    def test_dry_run_does_not_touch_emulator_or_claim_maps(self):
        with tempfile.TemporaryDirectory() as td:
            output = Path(td) / "run"
            output.mkdir()
            report = run_job("Z01", "dry-run", 20000, Path(td), output,
                             self.manifest, None, False, False)
            self.assertEqual(report["status"], "PREPARED_NOT_EXECUTED")
            self.assertEqual(report["assigned"], 15)
            self.assertEqual(report["perimeter_complete"], 0)
            self.assertEqual(report["adjacent_movements"], 0)
            self.assertTrue((output / "Z01" / "result.json").exists())

    def test_missing_live_seed_blocks_non_z01_without_emulator(self):
        with tempfile.TemporaryDirectory() as td:
            output = Path(td) / "run"
            output.mkdir()
            report = run_job("Z02", "live", 20000, Path(td), output,
                             self.manifest, b"no-rom-needed", False, False)
            self.assertEqual(report["status"], "BLOCKED_NO_AUTHENTIC_START")
            self.assertFalse((output / "Z02" / "controller.csv").exists())

    def test_unverified_save_without_replay_cannot_start(self):
        with tempfile.TemporaryDirectory() as td:
            seeds = Path(td) / "Salvataggi_privati" / "zone-seeds"
            seeds.mkdir(parents=True)
            (seeds / "Z02.sav").write_bytes(bytes(131072))
            self.assertIsNone(validated_seed("Z02", Path(td)))

    def test_adjacent_original_frame_is_not_perimeter_certification(self):
        with tempfile.TemporaryDirectory() as td:
            path = Path(td) / "controller.csv"
            rows = [
                [0, "INIT", -1, -1, -1, -1, -1, 0, "zone_maps=15"],
                [101, "START", 1, 0, 8, 7, -1, 0, "verified_original_ram"],
                [102, "INPUT_DOWN", 1, 0, 8, 7, 1, 1, "mask=128"],
                [120, "INPUT_UP", 1, 0, 8, 7, -1, 1, "mask=0"],
                [122, "MOVED", 1, 0, 8, 8, 1, 1, "real_ram_displacement"],
                [140, "FINISHED", 1, 0, 8, 8, -1, 1, "frame_limit"],
            ]
            with path.open("w", newline="", encoding="utf-8") as handle:
                writer = csv.writer(handle)
                writer.writerow(FIELDS)
                writer.writerows(rows)
            report = read_trace(path, {"1:0", "0:9"})
            self.assertEqual(report["adjacent_movements"], 1)
            self.assertEqual(report["movement_frames"], [122])
            self.assertEqual(report["observed_map_ids"], ["1:0"])

    def test_missing_start_never_counts_move(self):
        with tempfile.TemporaryDirectory() as td:
            path = Path(td) / "controller.csv"
            with path.open("w", newline="", encoding="utf-8") as handle:
                writer = csv.writer(handle)
                writer.writerow(FIELDS)
                writer.writerow([10, "MOVED", 1, 0, 8, 8, 1, 1, "real_ram_displacement"])
            report = read_trace(path, {"1:0"})
            self.assertEqual(report["adjacent_movements"], 0)
            self.assertIsNone(report["start"])

    def test_foreign_zone_movement_never_counts(self):
        with tempfile.TemporaryDirectory() as td:
            path = Path(td) / "controller.csv"
            with path.open("w", newline="", encoding="utf-8") as handle:
                writer = csv.writer(handle)
                writer.writerow(FIELDS)
                writer.writerow([10, "START", 1, 0, 8, 7, -1, 0, "verified_original_ram"])
                writer.writerow([11, "INPUT_DOWN", 1, 0, 8, 7, 1, 1, "mask=128"])
                writer.writerow([30, "MOVED", 1, 0, 8, 8, 1, 1, "real_ram_displacement"])
            report = read_trace(path, {"0:9"})
            self.assertEqual(report["adjacent_movements"], 0)


if __name__ == "__main__":
    unittest.main()
