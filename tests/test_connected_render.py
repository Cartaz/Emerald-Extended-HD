"""Synthetic map placements and viewport merging; no Nintendo assets."""
import sys
import struct
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'research'))
from rom_audit import BASE
from emerald_render import EmeraldRenderer
from connected_render import ConnectedRenderer
from test_emerald_render import fake_rom


def two_maps():
    b=bytearray(fake_rom())
    # Second 4x3 map: use only the known blue metatile (ID 1).
    struct.pack_into('<II',b,0x340,4,3)
    for at,ptr in ((0x348,0x400),(0x34C,0x460),(0x350,0x600),(0x354,0x620)):
        struct.pack_into('<I',b,at,BASE+ptr)
    for i in range(12): struct.pack_into('<H',b,0x460+2*i,1)
    maps=[{'group':0,'number':0,'layout':0x300,'width':4,'height':3,
           'connections':[{'code':4,'offset':0,'dest':(0,1)}]},
          {'group':0,'number':1,'layout':0x340,'width':4,'height':3,
           'connections':[{'code':3,'offset':0,'dest':(0,0)}]}]
    return ConnectedRenderer(EmeraldRenderer(bytes(b),require_known_rom=False),maps=maps)


class TestConnectedRender(unittest.TestCase):
    def test_joined_maps_use_original_pixels(self):
        r=two_maps()
        pixels,placements,conflicts=r.render(0,0,width=96,height=48,center_x=52,center_y=24)
        self.assertEqual(len(placements),2)
        self.assertEqual(conflicts,[])
        def pix(x,y):return pixels[(y*96+x)*4:(y*96+x+1)*4]
        self.assertEqual(pix(10,15),bytes([255,0,0,255]))
        self.assertEqual(pix(70,15),bytes([0,0,255,255]))
        self.assertEqual(pix(95,15),bytes([0,0,255,255]))

    def test_active_map_precedence_and_reverse_anchor(self):
        r=two_maps()
        a,p,c=r.render(0,1,width=96,height=48,center_x=24,center_y=24)
        self.assertEqual((p[-1].group,p[-1].number),(0,1))
        self.assertEqual(len(a),96*48*4)
        self.assertEqual(c,[])

    def test_cycle_conflict_is_detected_not_moved(self):
        r=two_maps()
        r.maps[(0,1)]['connections'][0]['offset']=2
        _,conflicts=r.plan(0,0,52,24,160,80)
        self.assertEqual(len(conflicts),1)
        self.assertEqual(conflicts[0]['to'],(0,0))

    def test_reject_invalid_viewport(self):
        r=two_maps()
        with self.assertRaises(ValueError):r.plan(0,0,0,0,0,48)


if __name__=='__main__':unittest.main()
