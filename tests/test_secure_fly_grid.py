"""ROM-free original Hoenn regional grid and joypad event authenticity."""
from __future__ import annotations

import unittest

from research.secure_fly_grid import (
    A_BUTTON_FRAME, A_RELEASE_FRAME, CHOICE_SNAPSHOT_FRAME,
    GRID_ORIGIN_FRAME, MENU_OPEN_END_FRAME, ORIGINAL_CURSOR,
    PULSE_PERIOD, TOWN_TARGETS, build_grid_replay, city_coordinates,
    first_real_landing, grid_route,
)
from research.secure_fly_menu_probe import REPLAY
from research.zone_fieldwork_runner import parse_replay


class GenuineFlyGridInputTests(unittest.TestCase):
    def test_original_bpei_region_map_grid_and_source_are_not_invented(self):
        self.assertEqual(ORIGINAL_CURSOR, (22,12))
        self.assertEqual(city_coordinates("LittlerootTown"),(4,11,"Z01"))
        self.assertEqual(city_coordinates("PetalburgCity"),(1,9,"Z02"))
        self.assertEqual(city_coordinates("MauvilleCity"),(8,6,"Z06"))
        self.assertEqual(len(TOWN_TARGETS),16)
        self.assertEqual(len({n for n,*_ in TOWN_TARGETS}),16)

    def test_one_real_direction_per_tile_with_click_and_release(self):
        original=parse_replay(REPLAY)
        prefix=[(f,m) for f,m in original if f<=MENU_OPEN_END_FRAME]
        self.assertEqual(prefix[-1],(MENU_OPEN_END_FRAME,0))
        for name,x,y,_ in TOWN_TARGETS:
            with self.subTest(name=name):
                directions=grid_route(x,y)
                self.assertEqual(len(directions),abs(x-22)+abs(y-12))
                self.assertTrue(all(k in (16,32,64,128) for k in directions))
                script=build_grid_replay(original,name)
                self.assertEqual(script[:len(prefix)],prefix)
                self.assertEqual(script[-2:],[(A_BUTTON_FRAME,1),(A_RELEASE_FRAME,0)])
                self.assertEqual(len(script),len(prefix)+2*len(directions)+2)
                self.assertEqual(len(script),len({f for f,_ in script}))
                self.assertEqual(script,sorted(script))
                for i,mask in enumerate(directions):
                    self.assertIn((GRID_ORIGIN_FRAME+PULSE_PERIOD*i,mask),script)
                    self.assertIn((GRID_ORIGIN_FRAME+PULSE_PERIOD*i+1,0),script)
                self.assertLess(script[-3][0],CHOICE_SNAPSHOT_FRAME)

    def test_reject_injected_city_and_modified_verified_prefix(self):
        original=parse_replay(REPLAY)
        for name in ("../Z17","Albanova","", "foo;echo hacked"):
            with self.subTest(name=name),self.assertRaises(ValueError):
                build_grid_replay(original,name)
        with self.assertRaises(ValueError):
            build_grid_replay([row for row in original if row!=(10350,1)],"LittlerootTown")
        with self.assertRaises(ValueError):
            build_grid_replay([row for row in original if row!=(11050,32)],"LittlerootTown")

    def test_only_after_A_original_runtime_map_change_is_evidence(self):
        source=[{"frame":1950,"mapid":"26:31"},{"frame":6690,"mapid":"26:4"}]
        self.assertIsNone(first_real_landing(source))
        source.append({"frame":A_BUTTON_FRAME,"mapid":"0:5"})
        self.assertIsNone(first_real_landing(source))
        source.append({"frame":12570,"mapid":"0:9"})
        self.assertEqual(first_real_landing(source),"0:9")

    def test_grid_bounds_fail_closed(self):
        for x,y in ((-1,0),(28,8),(0,-1),(0,16),(True,3),(2,"3")):
            with self.subTest(x=x,y=y),self.assertRaises(ValueError):
                grid_route(x,y)
        with self.assertRaises(ValueError):
            grid_route(4,11,origin=(1,1))


if __name__=="__main__":
    unittest.main()
