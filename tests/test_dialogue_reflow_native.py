"""No proprietary ROM images: native standard-dialogue pixel gate."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class DialogueReflowNative(unittest.TestCase):
    def test_detect_and_bottom_anchor_real_pixels(self):
        if not shutil.which("gcc"):
            self.skipTest("GCC not installed")
        with tempfile.TemporaryDirectory() as temp:
            exe = Path(temp) / "ui-test.exe"
            args = ["gcc", "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror",
                    "-I", str(ROOT / "research"),
                    str(ROOT / "tests" / "test_native_ui_reflow.c"),
                    "-o", str(exe)]
            subprocess.run(args, check=True, capture_output=True, cwd=ROOT)
            proc = subprocess.run([str(exe)], check=True, capture_output=True,
                                  text=True, cwd=ROOT)
            self.assertIn("passed", proc.stdout)


if __name__ == "__main__":
    unittest.main()
