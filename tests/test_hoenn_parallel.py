"""ROM-free tests of the 20-zone matrix, frontier sampling and evidence gates."""
from __future__ import annotations

import json
from pathlib import Path
import tempfile
import unittest

from research.aggregate_hoenn_fieldwork import summarize
from research.fieldwork_zone_plan import outside_frontier, zone_inventory
from research.hoenn_matrix_control import (
    ALLOWED_FIELDS, EXPECTED_ZONES, select_request, validate_request,
    validate_manifest,
)
from research.zone_fieldwork_runner import parse_replay, preserve_stock_seed, run_zone


class ZoneFrontierTests(unittest.TestCase):
    def test_outer_solid_wall_frontier_without_interior_walkthrough_shots(self):
        w = h = 5
        free = [0 < x < 4 and 0 < y < 4
                for y in range(h) for x in range(w)]
        goals = outside_frontier(free, w, h)
        self.assertEqual(sum(goals), 8)
        self.assertFalse(goals[2 * w + 2])
        self.assertTrue(goals[1 * w + 1])

    def test_isolated_internal_obstacle_not_an_external_frontier(self):
        w = h = 7
        free = [not (x == 3 and y == 3)
                for y in range(h) for x in range(w)]
        goals = outside_frontier(free, w, h)
        self.assertEqual(sum(goals), 24)
        self.assertFalse(goals[3 * w + 2])

    def test_free_rectangle_border(self):
        self.assertEqual(sum(outside_frontier([True]*20, 5, 4)), 14)

    def test_invalid_layout(self):
        with self.assertRaises(ValueError):
            outside_frontier([True] * 8, 3, 3)

    def test_zone_inventories_518_unique_and_namespaced(self):
        self.assertEqual(len(zone_inventory("Z01")), 15)
        self.assertEqual(len(zone_inventory("Z20")), 47)
        self.assertEqual(len(validate_manifest()["zones"]), 20)
        for bad in ("Z00", "Z21", "Z1", "../Z01", ""):
            with self.assertRaises(ValueError):
                zone_inventory(bad)


class RequestTests(unittest.TestCase):
    def request(self, **updates):
        base = {
            "schema_version": 1, "request_id": "test-run-001",
            "mode": "dry-run", "max_parallel": 4, "frame_budget": 65000
        }
        base.update(updates)
        return base

    def test_accept_safe_values(self):
        for p in (4, 8, 12, 20):
            self.assertEqual(validate_request(self.request(max_parallel=p))["max_parallel"], p)
        self.assertEqual(validate_request(self.request(mode="live"))["mode"], "live")

    def test_reject_bad_inputs_and_injection(self):
        for payload in (
            self.request(max_parallel=21),
            self.request(max_parallel=True),
            self.request(mode="LIVE"),
            self.request(mode="live", frame_budget=1200),
            self.request(frame_budget=999999),
            self.request(request_id="../../touch"),
            self.request(schema_version=2),
            {**self.request(), "command": "echo nope"}
        ):
            with self.subTest(payload=str(payload)):
                with self.assertRaises(ValueError):
                    validate_request(payload)

    def test_one_file_push_is_distinct_from_manual_dispatch(self):
        with tempfile.TemporaryDirectory() as d:
            path = Path(d) / "launch.json"
            path.write_text(json.dumps(self.request(max_parallel=20)))
            self.assertEqual(select_request("push", path)["max_parallel"], 20)
            result = select_request("workflow_dispatch", path, mode="dry-run",
                                    parallel="8", frames="65000")
            self.assertEqual(result["max_parallel"], 8)


class EvidenceTests(unittest.TestCase):
    def test_no_automatic_live_movement_in_dry_run(self):
        with tempfile.TemporaryDirectory() as folder:
            report = run_zone("Z05", "dry-run", 65000, Path(folder))
            self.assertEqual(report["status"], "PREPARED_NOT_EXECUTED")
            self.assertEqual(report["actual_movements"], 0)
            self.assertEqual(report["retained_perimeter_pairs"], 0)
            self.assertEqual(report["map_completion_claims"], 0)
            self.assertEqual(len(report["maps"]), 31)

    def test_replay_rejects_conflicting_frames(self):
        with tempfile.TemporaryDirectory() as d:
            path = Path(d) / "input.txt"
            path.write_text("1 2\n1 4\n", encoding="ascii")
            with self.assertRaises(ValueError):
                parse_replay(path)
            path.write_text("1 0\n2 16\n", encoding="ascii")
            self.assertEqual(parse_replay(path), [(1, 0), (2, 16)])

    def test_stock_parity_reuses_unchanged_initial_flash128_seed(self):
        # No proprietary save, ROM or key is used in this ROM-free regression.
        with tempfile.TemporaryDirectory() as d:
            directory = Path(d)
            primary = directory / "live.sav"
            primary.write_bytes(b"A" * 131072)
            stock = preserve_stock_seed(primary, directory)
            self.assertNotEqual(primary, stock)
            self.assertEqual(stock.read_bytes(), b"A" * 131072)
            primary.write_bytes(b"B" * 131072)
            self.assertEqual(stock.read_bytes(), b"A" * 131072)
            self.assertEqual(stock.stat().st_mode & 0o777, 0o600)

    def test_stock_parity_rejects_invalid_initial_save(self):
        with tempfile.TemporaryDirectory() as d:
            directory = Path(d)
            primary = directory / "invalid.sav"
            primary.write_bytes(b"invalid")
            with self.assertRaises(ValueError):
                preserve_stock_seed(primary, directory)

    def test_aggregator_rejects_missing_artifact(self):
        with tempfile.TemporaryDirectory() as d:
            summary, markdown = summarize(Path(d))
            self.assertEqual(summary["status"], "INVALID_MISSING_RESULTS")
            self.assertEqual(len(summary["errors"]), 20)
            self.assertEqual(summary["totals"]["certified_maps"], 0)
            self.assertIn("Z01", markdown)

    def test_all_twenty_distinct_reports_are_prepared_not_certified(self):
        zone_index = validate_manifest()
        with tempfile.TemporaryDirectory() as d:
            base = Path(d)
            for zone in zone_index["zones"]:
                directory = base / f"hoenn-zone-{zone['id']}"
                directory.mkdir(parents=True)
                report = {
                    "zone": zone["id"], "status": "PREPARED_NOT_EXECUTED",
                    "map_count": zone["map_count"], "actual_movements": 0,
                    "map_completion_claims": 0, "retained_perimeter_pairs": 0,
                    "maps": [{"mapid": m["id"], "status": "NOT_VISITED",
                              "complete": False} for m in zone["maps"]]
                }
                (directory / "result.json").write_text(json.dumps(report))
            summary, markdown = summarize(base)
            self.assertFalse(summary["errors"])
            self.assertEqual(summary["status"], "PREPARED_ONLY")
            self.assertEqual(summary["totals"]["map_count_assigned"], 518)
            self.assertEqual(summary["totals"]["certified_maps"], 0)
            self.assertEqual([z["zone"] for z in summary["zones"]], EXPECTED_ZONES)
            self.assertIn("518/518", markdown)


if __name__ == "__main__":
    unittest.main()
