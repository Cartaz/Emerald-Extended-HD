"""ROM-free original VRAM tileset source and palette compositor tests."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class NativeLiveBG(unittest.TestCase):
    def test_live_tileset_palette_and_foreground_gate(self):
        if not shutil.which("gcc"):
            self.skipTest("GCC unavailable")
        with tempfile.TemporaryDirectory() as td:
            exe = Path(td) / "live-bg-test.exe"
            cmd = ["gcc", "-std=c11", "-O2", "-Wall", "-Wextra",
                   "-Werror", "-Wno-unused-function",
                   "-I", str(ROOT / "research/native"),
                   "-I", str(ROOT / "upstream/mgba/include"),
                   "-I", str(ROOT / "local-build/mgba/include"),
                   str(ROOT / "tests/test_live_bg_native.c"),
                   "-o", str(exe)]
            subprocess.run(cmd, cwd=ROOT, check=True, capture_output=True, text=True)
            result = subprocess.run([str(exe)], cwd=ROOT, check=True, capture_output=True, text=True)
            self.assertIn("OK", result.stdout)


if __name__ == "__main__":
    unittest.main()
