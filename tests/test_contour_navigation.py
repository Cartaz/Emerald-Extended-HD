"""Compile and run ROM-free regression tests against the actual C contour planner."""
from __future__ import annotations

import subprocess
import tempfile
import unittest
from pathlib import Path
from native_toolchain import require_gcc

ROOT = Path(__file__).resolve().parents[1]


class NativeContourPlannerTests(unittest.TestCase):
    def test_compiled_contour_follower_and_real_edge_rules(self):
        compiler = require_gcc(self)
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / "contour-native"
            compile_result = subprocess.run(
                [
                    compiler, "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror",
                    "-I", str(ROOT),
                    str(ROOT / "tests/fieldwork_contour_native.c"),
                    "-o", str(output),
                ],
                capture_output=True,
                text=True,
                check=False,
                timeout=60,
            )
            self.assertEqual(
                compile_result.returncode, 0,
                "Contour C compilation failed:\n" + compile_result.stderr,
            )
            result = subprocess.run(
                [str(output)], capture_output=True, text=True,
                check=False, timeout=15,
            )
            self.assertEqual(
                result.returncode, 0,
                "Native contour assertions failed:\n" + result.stderr,
            )
            self.assertIn("7 ROM-free native regression tests PASS", result.stdout)


if __name__ == "__main__":
    unittest.main()
