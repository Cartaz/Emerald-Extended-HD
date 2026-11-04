"""ROM-free original GBA MapEvents warp-pointer/approach regression tests."""
from __future__ import annotations

import struct
import unittest

from research.fieldwork_zone_warp_plan import read_warp_events, warp_approaches
from research.rom_audit import ROM, BASE


class OriginalWarpPlanTests(unittest.TestCase):
    def fixture(self) -> tuple[ROM, list[dict]]:
        blob = bytearray(4096)
        blob[0xAC:0xB0] = b"BPEI"
        struct.pack_into("<I", blob, 0x100+4, BASE+0x300)
        blob[0x300+1] = 2
        struct.pack_into("<I", blob, 0x300+8, BASE+0x340)
        struct.pack_into("<hhBBBB", blob, 0x340, 4, 5, 0, 2, 3, 1)
        struct.pack_into("<hhBBBB", blob, 0x348, 2, 8, 0, 0, 127, 127)
        return ROM(bytes(blob)), [
            {"group": 0, "number": 9, "header": 0x100,
             "width": 10, "height": 10, "layout": 0x200}
        ]

    def test_original_eight_byte_warp_destination_and_coordinates(self):
        rom, maps = self.fixture()
        self.assertEqual(read_warp_events(rom, maps), [{
            "group": 0, "number": 9, "x": 4, "y": 5,
            "elevation": 0, "warp_index": 0, "warp_id": 2,
            "dest_group": 1, "dest_number": 3
        }])

    def test_missing_events_and_outside_layout_do_not_create_visit(self):
        rom, maps = self.fixture()
        raw = bytearray(rom.data)
        struct.pack_into("<I", raw, 0x100+4, 0)
        self.assertEqual(read_warp_events(ROM(bytes(raw)), maps), [])
        raw = bytearray(rom.data)
        struct.pack_into("<h", raw, 0x340, -1)
        self.assertEqual(read_warp_events(ROM(bytes(raw)), maps), [])

    def test_invalid_event_pointers_and_counts_fail_closed(self):
        rom, maps = self.fixture()
        raw = bytearray(rom.data)
        raw[0x300+1] = 97
        with self.assertRaises(ValueError):
            read_warp_events(ROM(bytes(raw)), maps)
        raw = bytearray(rom.data)
        struct.pack_into("<I", raw, 0x300+8, BASE+4092)
        with self.assertRaises(ValueError):
            read_warp_events(ROM(bytes(raw)), maps)
        raw = bytearray(rom.data)
        struct.pack_into("<I", raw, 0x100+4, BASE+4092)
        with self.assertRaises((ValueError, IndexError, struct.error)):
            read_warp_events(ROM(bytes(raw)), maps)

    def test_north_door_approach_is_first_and_static_solid_is_rejected(self):
        free = [True] * 100
        warp = {"x": 4, "y": 5}
        self.assertEqual(warp_approaches(warp, 10, 10, free),
                         [(4, 6, 2), (5, 5, 3), (3, 5, 4), (4, 4, 1)])
        free[6*10+4] = False
        self.assertEqual(warp_approaches(warp, 10, 10, free),
                         [(5, 5, 3), (3, 5, 4), (4, 4, 1)])
        with self.assertRaises(ValueError):
            warp_approaches({"x": 10, "y": 5}, 10, 10, free)
        with self.assertRaises(ValueError):
            warp_approaches(warp, 10, 10, free[:50])


if __name__ == "__main__":
    unittest.main()
