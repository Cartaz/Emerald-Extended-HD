"""Standalone native C regression programs, run inside the unittest suite.

These programs used to run only in the historical GitHub workflow, so the local
suite never exercised them. Each must compile with -Werror and exit 0.
"""
from pathlib import Path
import tempfile
import unittest
from native_toolchain import ROOT, compile_and_run, mgba_include_args

NATIVE = ROOT / "research/native"
WORLD = [NATIVE / "emerald_world.c", NATIVE / "emerald_map.c"]


class NativeCSuite(unittest.TestCase):
    def run_program(self, name, sources, flags=()):
        with tempfile.TemporaryDirectory() as tmp:
            return compile_and_run(self, [*sources, ROOT / "tests" / f"{name}.c"],
                                   Path(tmp) / f"{name}.exe", flags)

    def test_invalid_renderer_arguments(self):
        out = self.run_program("test_native_invalid", [NATIVE / "emerald_map.c"], ["-I", str(NATIVE)])
        self.assertIn("passed", out)

    def test_synthetic_connected_world(self):
        out = self.run_program("test_native_world", WORLD, ["-I", str(NATIVE)])
        self.assertIn("passed", out)

    def test_bounded_rom_border_and_connection_priority(self):
        out = self.run_program("test_native_border", WORLD, ["-I", str(NATIVE)])
        self.assertIn("passed", out)

    def test_bpei_ram_layout_reader(self):
        out = self.run_program("test_bpei_ram", [],
                               ["-I", str(NATIVE), "-Wno-unused-function", *mgba_include_args(self)])
        self.assertIn("passed", out)

    def test_zone_transition_grace(self):
        out = self.run_program("test_zone_transition_grace", [],
                               ["-D_GNU_SOURCE", "-O2", "-Wno-unused-function",
                                *mgba_include_args(self)])
        self.assertIn("tests passed", out)


if __name__ == "__main__":
    unittest.main()
