"""Tests of the desktop audit preflight, no commercial ROM required."""
import hashlib
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from research import desktop_tasks


class DesktopTaskPreflightTests(unittest.TestCase):
    def test_missing_rom_rejected_before_running_tools(self):
        with tempfile.TemporaryDirectory() as tmp:
            absent = Path(tmp) / "absent.gba"
            with patch.object(desktop_tasks, "ROM", absent):
                with self.assertRaisesRegex(RuntimeError, "assente"):
                    desktop_tasks.verified_rom()

    def test_changed_rom_bytes_rejected(self):
        with tempfile.TemporaryDirectory() as tmp:
            altered = Path(tmp) / "altered.gba"
            altered.write_bytes(b"BPEI-invented-fixture")
            with patch.object(desktop_tasks, "ROM", altered):
                with self.assertRaisesRegex(RuntimeError, "non corrisponde"):
                    desktop_tasks.verified_rom()

    def test_matching_digest_accepted_without_touching_bytes(self):
        with tempfile.TemporaryDirectory() as tmp:
            valid = Path(tmp) / "synthetic.gba"
            data = b"synthetic-example-not-a-nintendo-rom"
            valid.write_bytes(data)
            with patch.object(desktop_tasks, "ROM", valid), patch.object(
                desktop_tasks, "EXPECTED_ROM", hashlib.sha1(data).hexdigest()
            ):
                self.assertIsNone(desktop_tasks.verified_rom())
            self.assertEqual(valid.read_bytes(), data)


if __name__ == "__main__":
    unittest.main()
