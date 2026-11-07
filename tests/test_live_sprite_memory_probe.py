"""Synthetic guards for the stock Sprite memory scan: never spawn actors."""
from pathlib import Path
import os
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class TestLiveSpriteMemoryProbe(unittest.TestCase):
    def test_unique_sprite_scan_and_ambiguous_scan(self):
        if not shutil.which("gcc"):
            self.skipTest("gcc unavailable")
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / "sprite-mem-test.exe"
            command = ["gcc", "-std=c11", "-O2", "-Wall", "-Wextra",
                       "-Werror", "-Wno-unused-function",
                       "-I", str(ROOT / "research"),
                       "-I", str(ROOT / "research/native"),
                       "-I", str(ROOT / "upstream/mgba/include"),
                       "-I", str(ROOT / "local-build/mgba/include"),
                       str(ROOT / "tests/test_live_sprite_memory_probe.c"),
                       "-o", str(exe)]
            subprocess.run(command, cwd=ROOT, check=True, capture_output=True, text=True)
            env = os.environ.copy()
            env["PATH"] = "C:\\msys64\\mingw64\\bin;" + env.get("PATH", "")
            result = subprocess.run([str(exe)], cwd=ROOT, env=env,
                                    capture_output=True, text=True, check=True)
            self.assertIn("OK", result.stdout)


if __name__ == "__main__":
    unittest.main()
