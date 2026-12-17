"""Synthetic map geometry tests; no Nintendo ROM, graphics or saved games."""
from __future__ import annotations
import sys
import unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"research"))

from hoenn_4x_sweep import (
    BORDER, VIEW_W, VIEW_H, add_rect, main_atlas, mask_for_map, place_local,
    prefix_for_value, rectsum, sweep_map
)


def scene():
    return {
      (0,0):{
         "group":0,"number":0,"width":10,"height":8,"map_type":"TOWN",
         "connections":[{"code":4,"offset":0,"direction":"east","dest":(0,1)}],
      },
      (0,1):{
         "group":0,"number":1,"width":12,"height":8,"map_type":"ROUTE",
         "connections":[{"code":3,"offset":0,"direction":"west","dest":(0,0)}],
      },
    }


class TestHoennGeometry(unittest.TestCase):
    def test_rectangular_precedence_and_integral(self):
        mask=bytearray(10*8)
        add_rect(mask,10,8,0,0,10,8,1)
        add_rect(mask,10,8,2,2,4,3,2)
        self.assertEqual(mask[2*10+3],2)
        self.assertEqual(mask[0],1)
        ps=prefix_for_value(mask,10,8,2)
        self.assertEqual(rectsum(ps,10,0,0,10,8),12)
        self.assertEqual(rectsum(ps,10,2,2,4,3),12)

    def test_connected_first_map_offsets(self):
        positions,issues=place_local(scene(),(0,0))
        self.assertEqual(positions[(0,1)],(10,0))
        self.assertEqual(issues,0)
        back,_=place_local(scene(),(0,1))
        self.assertEqual(back[(0,0)],(-10,0))

    def test_outer_band_and_connected_map(self):
        mask,w,h,places,issues=mask_for_map(scene(),(0,0))
        self.assertEqual((w,h),(10+VIEW_W,8+VIEW_H))
        self.assertEqual(len(places),2)
        self.assertEqual(mask[(VIEW_H//2)*w+VIEW_W//2],2)       # original map
        self.assertEqual(mask[(VIEW_H//2)*w+VIEW_W//2+10],2)       # genuine east neighbor
        self.assertEqual(mask[(VIEW_H//2)*w+VIEW_W//2+22],1)       # neighbor's ROM border
        self.assertEqual(mask[0],0)             # beyond original ROM border

    def test_all_tile_aligned_centers(self):
        record=sweep_map(scene(),(0,0))
        self.assertEqual(record["camera_centers_checked"],80)
        self.assertGreater(record["centers_with_missing"],0)
        self.assertLess(record["max_unresolved"],VIEW_W*VIEW_H)
        self.assertGreater(record["mean_rom_border"],0)

    def test_single_map_geometry_accounting(self):
        single={(0,0):{
          "group":0,"number":0,"width":10,"height":8,
          "map_type":"TOWN","connections":[]
        }}
        summary=main_atlas(single)
        self.assertEqual(summary["layout_metatiles"],80)
        self.assertEqual(summary["rom_border_metatiles"],(10+2*BORDER)*(8+2*BORDER)-80)
        self.assertEqual(summary["envelope_metatiles"],(10+VIEW_W)*(8+VIEW_H))
        self.assertEqual(
          summary["layout_metatiles"]+
          summary["rom_border_metatiles"]+
          summary["unresolved_metatiles"],
          summary["envelope_metatiles"])


if __name__=="__main__":
    unittest.main()
