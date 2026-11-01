import struct
import unittest

from research.save_preflight import (
    SECTION_BYTES, SECTOR_BYTES, MAGIC, inspect_sav, inspect_state,
    sector_checksum,
)


def make_sector(section_id, count):
    data = bytearray(SECTOR_BYTES)
    data[0] = section_id + 1
    struct.pack_into("<HHII", data, 0xFF4, section_id,
                     sector_checksum(data[:SECTION_BYTES]), MAGIC, count)
    return data


class TestSavePreflight(unittest.TestCase):
    def test_checksum(self):
        data = bytearray(SECTION_BYTES)
        struct.pack_into("<I", data, 0, 0xDEADBEEF)
        self.assertEqual(sector_checksum(data), (0xDEAD + 0xBEEF) & 0xFFFF)

    def test_complete_latest_generation_in_64kb(self):
        data = b"".join(make_sector(i, 25) for i in range(14))
        data += make_sector(3, 24) + make_sector(4, 24)
        r = inspect_sav(data)
        self.assertTrue(r["complete_latest_generation"])
        self.assertFalse(r["canonical_flash128"])
        self.assertEqual(r["valid_sector_count"], 16)

    def test_corrupted_checksum(self):
        data = bytearray().join(make_sector(i, 25) for i in range(14))
        data[0] ^= 0xFF
        self.assertFalse(inspect_sav(data)["complete_latest_generation"])

    def test_state_header(self):
        data = b"GBASTATE" + bytes([0, 0, 0, 4]) + b"POKEMON EMERBPEI"
        r = inspect_state(data + bytes(300))
        self.assertTrue(r["recognized_header"])
        self.assertEqual(r["game_code"], "BPEI")


if __name__ == "__main__":
    unittest.main()
