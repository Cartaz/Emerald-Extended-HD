import hashlib
import tempfile
import unittest
from pathlib import Path
from research.run_private_exploration import read_rom,read_save,ROM_BYTES

class TestPrivateExplore(unittest.TestCase):
    def test_original_rom_required(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/"a.gba"
            bad=bytearray(ROM_BYTES)
            bad[0xac:0xb0]=b"BPEI"
            path.write_bytes(bad)
            with self.assertRaisesRegex(ValueError,"fingerprint mismatch"):
                read_rom(path)
    def test_save_source_one_only(self):
        with self.assertRaises(ValueError): read_save(state=None,save=None)
    def test_short_rom_rejected(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/"a.gba"
            path.write_bytes(b"WRONG")
            with self.assertRaises(ValueError): read_rom(path)

if __name__=="__main__":unittest.main()
