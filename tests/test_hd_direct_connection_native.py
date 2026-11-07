"""Compiler-based BPEI ROM-free gate: HD direct connections preserve stock band."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT=Path(__file__).resolve().parents[1]


class NativeDirectConnectionHDTest(unittest.TestCase):
    def test_genuine_direct_route_beyond_seven_tiles(self):
        if not shutil.which("gcc"):
            self.skipTest("GCC not installed")
        with tempfile.TemporaryDirectory() as folder:
            exe=Path(folder)/"hd-connected-map.exe"
            cmd=["gcc","-std=c11","-O2","-Wall","-Wextra","-Werror",
                 "-I",str(ROOT/"research/native"),
                 str(ROOT/"tests/test_native_active_border.c"),
                 str(ROOT/"research/native/emerald_map.c"),
                 str(ROOT/"research/native/emerald_world.c"),
                 "-o",str(exe)]
            subprocess.run(cmd,check=True,capture_output=True,cwd=ROOT)
            run=subprocess.run([str(exe)],check=True,capture_output=True,
                               text=True,cwd=ROOT)
            self.assertIn("passed",run.stdout)


if __name__ == "__main__":
    unittest.main()
