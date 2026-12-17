"""ROM-free tests of the 20-zone matrix, frontier sampling and evidence gates."""
from __future__ import annotations

import json
import os
import struct
from pathlib import Path
import tempfile
import unittest

from research.aggregate_hoenn_fieldwork import summarize
from research.fieldwork_zone_plan import connection_exit_candidates, outside_frontier, zone_inventory
from research.fieldwork_zone_warp_plan import warp_approaches
from research.hoenn_one_zone_control import validate_request as validate_one_zone_request, request_from_event
from research.hoenn_matrix_control import (
    ALLOWED_FIELDS, EXPECTED_ZONES, select_request, validate_request,
    validate_manifest,
)
from research.zone_fieldwork_runner import parse_replay, preserve_stock_seed, run_zone, starting_script, validate_sealed_zone_seed
from research.zone_seed_authenticator import validate_native_save_transition, probe_start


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


    def test_cardinal_connection_overlap_with_real_original_offset_rule(self):
        # Synthetic numeric maps, no Nintendo ROM or saved-game bytes.
        src = {"width": 5, "height": 4}
        dst = {"width": 3, "height": 3}
        src_free = [True] * 20
        dst_free = [True] * 9
        self.assertEqual(
            connection_exit_candidates(src, dst, 2, 1, src_free, dst_free),
            [(1, 0), (2, 0), (3, 0)])
        self.assertEqual(
            connection_exit_candidates(src, dst, 1, 1, src_free, dst_free),
            [(1, 3), (2, 3), (3, 3)])
        self.assertEqual(
            connection_exit_candidates(src, dst, 3, -1, src_free, dst_free),
            [(0, 0), (0, 1)])
        self.assertEqual(
            connection_exit_candidates(src, dst, 4, -1, src_free, dst_free),
            [(4, 0), (4, 1)])

    def test_blocked_or_missing_partner_border_never_produces_link(self):
        src, dst = {"width": 5, "height": 4}, {"width": 3, "height": 3}
        source = [True] * 20
        target = [True] * 9
        target[6] = False  # dest northern link would hit a solid tile
        target[7] = False
        target[8] = False
        self.assertEqual(
            connection_exit_candidates(src, dst, 2, 1, source, target), [])
        self.assertEqual(
            connection_exit_candidates(src, dst, 1, 1, source, target),
            [(1, 3), (2, 3), (3, 3)])
        source[0] = False
        source[5] = False
        self.assertEqual(
            connection_exit_candidates(src, dst, 3, -1, source, [True] * 9),
            [])
        self.assertEqual(
            connection_exit_candidates(src, dst, 2, 100, source, target),
            [])

    def test_reject_invalid_static_link_geometry(self):
        src, dst = {"width": 5, "height": 4}, {"width": 3, "height": 3}
        for code, offset, first, second in (
            (0, 0, [True] * 20, [True] * 9),
            (5, 0, [True] * 20, [True] * 9),
            (2, 500, [True] * 20, [True] * 9),
            (2, 0, [True] * 8, [True] * 9),
            (2, 0, [True] * 20, [True] * 8),
        ):
            with self.subTest(code=code, offset=offset):
                with self.assertRaises(ValueError):
                    connection_exit_candidates(src, dst, code, offset, first, second)




class OriginalArrowWarpExitTests(unittest.TestCase):
    """Original-ROM warp positions and ROM-free arrow-exit direction hypotheses."""

    def test_pacifidlog_house5_south_edge_warp_departure(self):
        # Original map is 10x9, source warp events at (4,8) and (5,8).
        walkable = [True] * (10 * 9)
        for x in (4, 5):
            choices = warp_approaches({"x": x, "y": 8}, 10, 9, walkable)
            self.assertEqual(choices[0], (x, 8, 1))
            self.assertIn((x, 7, 1), choices)
            self.assertEqual(len(choices), len(set(choices)))

    def test_interior_warp_does_not_invent_outward_exit(self):
        walkable = [True] * 25
        choices = warp_approaches({"x": 2, "y": 2}, 5, 5, walkable)
        self.assertEqual(len(choices), 4)
        self.assertNotIn((2, 2, 1), choices)
        self.assertNotIn((2, 2, 2), choices)

    def test_corner_exit_only_valid_boundary_directions(self):
        walkable = [True] * 12
        choices = warp_approaches({"x": 0, "y": 2}, 4, 3, walkable)
        self.assertEqual(choices[:2], [(0, 2, 1), (0, 2, 3)])
        self.assertNotIn((0, 2, 2), choices)
        self.assertNotIn((0, 2, 4), choices)

    def test_unwalkable_warp_cannot_be_outward_seed(self):
        walkable = [True] * 12
        walkable[2 * 4 + 1] = False
        choices = warp_approaches({"x": 1, "y": 2}, 4, 3, walkable)
        self.assertNotIn((1, 2, 1), choices)
        self.assertIn((1, 1, 1), choices)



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

class SingleZoneRequestTests(unittest.TestCase):
    def example(self, **changes):
        sample = dict(schema_version=1, request_id="zone-z01-targeted-0001",
                      zone="Z01", mode="dry-run", frame_budget=65000,
                      follow_connections=False)
        sample.update(changes)
        return sample

    def test_valid_single_zone_request(self):
        req = self.example(mode="live", follow_connections=True)
        self.assertEqual(validate_one_zone_request(req)["zone"], "Z01")
        self.assertFalse(validate_one_zone_request(self.example())["follow_connections"])
        self.assertFalse(validate_one_zone_request(self.example())["follow_warps"])
        self.assertTrue(validate_one_zone_request(
            self.example(follow_warps=True))["follow_warps"])

    def test_untrusted_zone_or_injected_shell_rejected(self):
        for changes in (
            {"zone": "Z21"}, {"zone": "Z1"}, {"zone": "Z01;echo hacked"},
            {"request_id": "../escape"}, {"schema_version": 2},
            {"mode": "LIVE"}, {"frame_budget": True}, {"frame_budget": 999999},
            {"follow_connections": "true"}, {"follow_connections": 1},
            {"follow_warps": "true"}, {"follow_warps": 1},
            {"unexpected": "subcommand"},
        ):
            with self.subTest(changes=changes):
                with self.assertRaises(ValueError):
                    validate_one_zone_request(self.example(**changes))

    def test_push_and_manual_request_are_isolated(self):
        with tempfile.TemporaryDirectory() as folder:
            control = Path(folder) / "req.json"
            control.write_text(json.dumps(self.example()))
            self.assertEqual(
                request_from_event("push", control)["request_id"],
                "zone-z01-targeted-0001")
            with self.assertRaises(ValueError):
                request_from_event("manual", control)
            self.assertTrue(request_from_event(
                "workflow_dispatch", control, zone="Z01", mode="live",
                frame_budget="65000", follow_connections="true")["follow_connections"])
            self.assertTrue(request_from_event(
                "workflow_dispatch", control, zone="Z01", mode="live",
                frame_budget="65000", follow_connections="true",
                follow_warps="true")["follow_warps"])




class AuthenticZoneReplayTests(unittest.TestCase):
    def test_z18_and_z19_scripts_are_exact_prefixes_of_verified_z01_source(self):
        source = Path("research/replays/2026-11-02_albanova_ci_perimeter.txt")
        recorded = parse_replay(source)
        for zone, last, expected_count in (("Z19", 3870, 10), ("Z18", 6820, 22)):
            with self.subTest(zone=zone):
                script = starting_script(zone)
                self.assertIsNotNone(script)
                expected = [e for e in recorded if e[0] <= last]
                self.assertEqual(len(expected), expected_count)
                self.assertEqual(parse_replay(script), expected)
                self.assertEqual(expected[-1][0], last)

    def test_passive_start_requires_owned_position_and_no_joypad_movement(self):
        with tempfile.TemporaryDirectory() as d:
            path = Path(d) / "trace.csv"
            path.write_text(
                "frame,event,group,number,x,y,direction,attempt,detail\n"
                "315,START,26,31,4,8,-1,0,verified_original_ram\n"
                "315,FINISHED,26,31,4,8,-1,0,verified_start_only\n"
            )
            self.assertEqual(probe_start(path, "Z19"), (26, 31, 4, 8))
            with self.assertRaises(ValueError):
                probe_start(path, "Z18")
            path.write_text(path.read_text() + "316,INPUT_DOWN,26,31,4,8,0,1,mask=64\n")
            with self.assertRaises(ValueError):
                probe_start(path, "Z19")

    @staticmethod
    def fake_flash(counter, complete=True):
        # Pure synthetic Flash sectors: none of these bytes is a game save.
        data = bytearray(131072)
        for section in range(14 if complete else 13):
            struct.pack_into("<HHII", data, section*4096 + 0xFF4,
                             section, 0, 0x08012025, counter)
        return bytes(data)

    def test_sealed_seed_must_advance_valid_native_flash_generation(self):
        before = self.fake_flash(11)
        after = self.fake_flash(12)
        self.assertEqual(validate_native_save_transition(before, after),
                         {"source_generation": 11, "verified_generation": 12})
        with self.assertRaises(ValueError):
            validate_native_save_transition(before, before)
        with self.assertRaises(ValueError):
            validate_native_save_transition(before, self.fake_flash(10))
        with self.assertRaises(ValueError):
            validate_native_save_transition(before, self.fake_flash(12, complete=False))
        with self.assertRaises(ValueError):
            validate_native_save_transition(before, b"untrusted")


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

    def test_zone_specific_save_requires_authenticity_provenance_and_matching_hash(self):
        import hashlib
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            sealed = root / "transported_save.enc.b64"
            sealed.write_text("synthetic-ciphertext-not-a-real-save")
            with self.assertRaises(ValueError):
                validate_sealed_zone_seed(sealed, "Z18")
            proof = {
                "zone": "Z18",
                "game_code": "BPEI",
                "rom_sha1": "1692db322400c3141c5de2db38469913ceb1f4d4",
                "status": "AUTHENTIC_SAVED_GAME_REPLAY_AND_REBOOT_VERIFIED",
                "sealed_save_sha256": hashlib.sha256(sealed.read_bytes()).hexdigest(),
            }
            (root / "seed_provenance.json").write_text(json.dumps(proof))
            validate_sealed_zone_seed(sealed, "Z18")
            with self.assertRaises(ValueError):
                validate_sealed_zone_seed(sealed, "Z19")
            sealed.write_text("changed")
            with self.assertRaises(ValueError):
                validate_sealed_zone_seed(sealed, "Z18")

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
            # Windows NTFS does not expose POSIX chmod permission bits via stat().
            if os.name != "nt":
                self.assertEqual(stock.stat().st_mode & 0o777, 0o600)

    def test_independent_stock_compares_every_retained_frontier_frame(self):
        # Synthetic CRCs only: no ROM, save, emulator, or commercial assets.
        from unittest.mock import patch
        from types import SimpleNamespace
        from research.zone_fieldwork_runner import independent_stock
        with tempfile.TemporaryDirectory() as d:
            temp = Path(d)
            (temp / "zone_autonav.csv").write_text(
                "frame,event,group,number,x,y,direction,attempt,detail\n"
                "100,START,0,0,1,1,-1,0,verified_original_ram\n",
                encoding="utf-8")
            samples = [(200 + i, 0x1000 + i) for i in range(15)]
            stdout = "".join(
                f"STOCK_RGB_CRC {frame} {crc:08x}\n"
                for frame, crc in samples).encode("ascii")
            fake = SimpleNamespace(returncode=0, stdout=stdout)
            with patch("research.zone_fieldwork_runner.safe_subprocess",
                       return_value=fake):
                result = independent_stock(
                    b"synthetic", temp / "unused.sav", temp, [], samples)
            self.assertEqual(result["status"], "PASS")
            self.assertEqual(result["sampled_frames"], 15)
            self.assertEqual(result["matching_frames"], 15)
            self.assertEqual(
                len((temp / "stock_frames.txt").read_text().splitlines()), 15)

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
