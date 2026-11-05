"""ROM-free regression: all new zone starts match AUTHENTIC BPEI Fly inputs.

The golden input SHA-256s were independently archived from the private,
successful stock-mGBA run 42036540744; they are *not* map completion claims.
"""
from __future__ import annotations

import hashlib
import json
from pathlib import Path
import unittest

from research.fieldwork_zone_plan import zone_inventory
from research.secure_fly_grid import (
    TOWN_TARGETS, build_grid_replay
)
from research.secure_fly_menu_probe import REPLAY
from research.zone_fieldwork_runner import parse_replay, starting_script


ROOT = Path(__file__).resolve().parents[1]
PROOF = ROOT / "docs/fieldwork-results/fly-grid-original-run-42036540744.json"


class OriginalFlyStartProofTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.proof = json.loads(PROOF.read_text(encoding="utf-8"))
        cls.original = parse_replay(REPLAY)
        cls.records = {x["city"]: x for x in cls.proof["observed_landings"]}

    def test_proof_identifies_original_BPEI_run_with_full_16_city_coverage(self):
        doc = self.proof
        self.assertEqual(doc["source_run_id"], 42036540744)
        self.assertEqual(doc["source_artifact_id"], 13420645000)
        self.assertEqual(doc["rom_sha1"], "1692db322400c3141c5de2db38469913ceb1f4d4")
        self.assertEqual(doc["certified_maps"], 0)
        self.assertEqual(doc["perimeter_screenshot_pairs"], 0)
        self.assertEqual(len(self.records), 16)
        self.assertEqual(set(self.records),
                         {t[0] for t in TOWN_TARGETS})
        self.assertEqual(
            hashlib.sha256(REPLAY.read_bytes()).hexdigest(),
            doc["original_verified_replay_sha256"])

    def test_every_verified_original_landing_stays_with_its_owned_zone(self):
        for city, x, y, zone in TOWN_TARGETS:
            with self.subTest(city=city):
                record = self.records[city]
                self.assertEqual(record["owned_zone"], zone)
                self.assertEqual(record["original_grid"], [x, y])
                self.assertEqual(record["landing_frame"], 12570)
                self.assertEqual(
                    record["status"],
                    "OBSERVED_ORIGINAL_GAME_MAP_CHANGE_NOT_PERIMETER_CERTIFIED")
                self.assertIn(record["observed_mapid"],
                              {m["id"] for m in zone_inventory(zone)})
                self.assertRegex(record["menu_original_sha256"], r"^[a-f0-9]{64}$")

    def test_tamperproof_joypad_files_exactly_match_each_observed_original_run(self):
        for city, x, y, zone in TOWN_TARGETS:
            with self.subTest(city=city):
                original_inputs = build_grid_replay(self.original, city)
                expected_bytes = "".join(
                    f"{frame} {mask}\n" for frame, mask in original_inputs
                ).encode("ascii")
                expected_hash = hashlib.sha256(expected_bytes).hexdigest()
                self.assertEqual(expected_hash,
                                 self.records[city]["joypad_sha256"])
                if city == "LittlerootTown":
                    # Existing Z01 original verified replay deliberately unchanged.
                    continue
                if city == "OldaleTown":
                    path = ROOT / "research/replays/zone-alternates/Z01-OldaleTown.txt"
                elif city == "VerdanturfTown":
                    path = ROOT / "research/replays/zone-alternates/Z06-VerdanturfTown.txt"
                else:
                    path = ROOT / "research/replays/zones" / f"{zone}.txt"
                    self.assertEqual(starting_script(zone), path)
                self.assertTrue(path.is_file(), f"Missing original Fly input: {path}")
                self.assertEqual(path.read_bytes(), expected_bytes)
                self.assertEqual(parse_replay(path), original_inputs)

    def test_new_zone_replays_do_not_override_previous_verified_frontier_starts(self):
        for zone in ("Z18", "Z19"):
            script = starting_script(zone)
            self.assertIsNotNone(script)
            self.assertTrue(script.is_file())
        self.assertNotEqual(starting_script("Z01").name, "Z01.txt")
        self.assertIsNone(starting_script("Z10"))
        self.assertIsNone(starting_script("Z14"))
        self.assertIsNone(starting_script("Z17"))
        self.assertIsNone(starting_script("Z20"))


if __name__=="__main__":
    unittest.main()
