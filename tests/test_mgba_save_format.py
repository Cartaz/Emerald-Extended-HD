"""ROM-free contract for mGBA's optional genuine 16-byte RTC save suffix."""
import struct
import unittest

from research.save_recovery import FLASH, SECTOR, SIGNATURE
from research.save_recovery import validate_flash, validate_mgba_savedata


class MgbaRTCFormatTests(unittest.TestCase):
    def setUp(self):
        data = bytearray(FLASH)
        for i in range(14):
            # All-zero payload is a valid synthetic Gen III section checksum.
            struct.pack_into("<HHII", data, i * SECTOR + 0xFF4,
                             i, 0, SIGNATURE, 7)
        self.flash = bytes(data)

    def test_plain_flash_is_valid(self):
        info = validate_mgba_savedata(self.flash)
        self.assertEqual(info["rtc_footer_bytes"], 0)
        self.assertEqual(info["complete_generations"], [7])

    def test_sixteen_byte_rtc_suffix_is_preserved(self):
        rtc = bytes(range(16))
        info = validate_mgba_savedata(self.flash + rtc)
        self.assertEqual(info["rtc_footer_bytes"], len(rtc))
        # Raw recovery remains strict: it must never silently discard RTC.
        with self.assertRaises(ValueError):
            validate_flash(self.flash + rtc)

    def test_unexpected_suffix_size_is_rejected(self):
        for suffix in (b"X", b"X" * 15, b"X" * 17):
            with self.subTest(size=len(suffix)), self.assertRaises(ValueError):
                validate_mgba_savedata(self.flash + suffix)

    def test_flash_corruption_still_rejected(self):
        broken = bytearray(self.flash)
        broken[0xFF8] ^= 0x01
        for candidate in (bytes(broken), bytes(broken) + bytes(16)):
            with self.assertRaises(ValueError):
                validate_mgba_savedata(candidate)


if __name__ == "__main__":
    unittest.main()
