"""Original joypad-only Fly variation safety tests, no ROM/save or secrets."""
from __future__ import annotations

import unittest

from research.secure_fly_variants import (
    BASELINE_RELEASE, LEFT_HOLDS, LEFT_START, REPLAY_END,
    landing_after_fly, make_replay_variant
)
from research.secure_fly_menu_probe import REPLAY
from research.zone_fieldwork_runner import parse_replay


class FlyMenuVariationSafetyTests(unittest.TestCase):
    def test_actual_verified_replay_supports_all_bounded_original_button_variants(self):
        source = parse_replay(REPLAY)
        self.assertIn((LEFT_START,32),source)
        self.assertIn((BASELINE_RELEASE,0),source)
        self.assertIn((12300,1),source)
        for hold in LEFT_HOLDS:
            with self.subTest(hold=hold):
                result=make_replay_variant(source,hold)
                self.assertEqual(result, sorted(result))
                self.assertEqual(len(result),len(set(f for f,_ in result)))
                self.assertIn((11050+hold,0),result)
                self.assertIn((12300,1),result)
                self.assertEqual(result[-1],(REPLAY_END,0))
                before=[e for e in source if e[0]<=REPLAY_END and e!=(11150,0)]
                self.assertEqual(
                    [e for e in result if e!=(11050+hold,0)],before)

    def test_original_script_identity_preserved_at_baseline(self):
        source=parse_replay(REPLAY)
        expected=[event for event in source if event[0]<=REPLAY_END]
        self.assertEqual(make_replay_variant(source,100),expected)

    def test_unverified_input_changes_are_rejected(self):
        source=parse_replay(REPLAY)
        for hold in (0,10,99,101,181,500,False,"100"):
            with self.subTest(hold=hold),self.assertRaises(ValueError):
                make_replay_variant(source,hold)
        corrupt=[x for x in source if x!=(11050,32)]
        with self.assertRaises(ValueError):
            make_replay_variant(corrupt,100)
        corrupt=[x for x in source if x!=(12300,1)]
        with self.assertRaises(ValueError):
            make_replay_variant(corrupt,100)

    def test_no_original_frame_after_A_means_no_destination_claim(self):
        changes=[
            {"frame":1950,"mapid":"26:31"},
            {"frame":6690,"mapid":"26:4"},
            {"frame":12300,"mapid":"0:12"},
        ]
        self.assertIsNone(landing_after_fly(changes))
        changes.append({"frame":12570,"mapid":"0:9"})
        self.assertEqual(landing_after_fly(changes),"0:9")


if __name__=="__main__":
    unittest.main()
