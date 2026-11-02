"""ROM-free tests: layout collision bits are metadata, never walkability proof."""
import unittest
from research.bpei_albanova_collision import static_flags, examine_map

class FakeROM:
    def __init__(self, blocks):
        self.blocks = blocks
    def ptr(self, pos, align=4):
        if pos != 104 or align != 2:
            raise AssertionError("unexpected layout pointer access")
        return 1000
    def u16(self, pos):
        if (pos - 1000) % 2:
            raise AssertionError("unaligned map read")
        return self.blocks[(pos - 1000) // 2]

class StaticBPEICollisionTests(unittest.TestCase):
    def test_bitfield_masks(self):
        self.assertEqual(static_flags(0xFFFF), {
            "metatile_id": 1023, "collision": 3, "elevation": 15
        })
        self.assertEqual(static_flags(0x2005), {
            "metatile_id": 5, "collision": 0, "elevation": 2
        })

    def test_cells_not_declared_reachable(self):
        sample = [0x3001, 0x3402, 0x3803, 0x3C04]
        info = {"group": 0, "number": 9, "layout": 100, "width": 2, "height": 2}
        result = examine_map(FakeROM(sample), info, [[0, 0], [1, 0], [0, 1], [1, 1]])
        self.assertEqual(result["collision_flag_counts"], {
            "0": 1, "1": 1, "2": 1, "3": 1
        })
        self.assertFalse(result["complete"])
        self.assertTrue(all(p["status"] == "STATIC_ONLY_UNVERIFIED_IN_GAME"
                            for p in result["candidates"]))

    def test_reject_duplicate_and_out_of_map(self):
        info = {"group": 0, "number": 9, "layout": 100, "width": 2, "height": 2}
        rom = FakeROM([0, 0, 0, 0])
        with self.assertRaises(ValueError):
            examine_map(rom, info, [[1, 0], [1, 0]])
        with self.assertRaises(ValueError):
            examine_map(rom, info, [[2, 0]])

if __name__ == "__main__":
    unittest.main()
