"""ROM-free test for BG1 occlusion semantics from original field_camera.c."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class NativeBG1Occlusion(unittest.TestCase):
    def test_original_bg1_normal_covered_split_and_fail_closed(self):
        if not shutil.which("gcc"):
            self.skipTest("GCC unavailable")
        with tempfile.TemporaryDirectory() as td:
            exe = Path(td)/"bg1-native-test.exe"
            command = ["gcc", "-std=c11", "-O2", "-Wall", "-Wextra",
                       "-Werror", "-I", str(ROOT/"research/native"),
                       str(ROOT/"tests/test_native_bg1_mask.c"),
                       str(ROOT/"research/native/emerald_map.c"),
                       "-o", str(exe)]
            subprocess.run(command, cwd=ROOT, check=True,
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            process = subprocess.run([str(exe)], cwd=ROOT, check=True,
                                     text=True, capture_output=True)
            self.assertIn("passed", process.stdout)


if __name__ == "__main__":
    unittest.main()
