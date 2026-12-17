#!/usr/bin/env python3
"""Private local headless BPEI boot, no ROM or save file written to disk."""
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from research.run_private_exploration import read_rom

rom = ROOT / "Pokemon - Versione Smeraldo.gba"
binary = ROOT / "local-build" / "bin" / "mgba_local_scout.exe"
output = ROOT / "_migration" / "windows-headless-boot.log"
if not binary.is_file():
    raise SystemExit("No local scout binary; run Compila_Smeraldo_HD_Locale.bat")
data = read_rom(rom)
p = subprocess.run(
    [str(binary), "--frames", "420", "--trace-map", "60"],
    input=data, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
    cwd=ROOT, timeout=100, check=False,
)
data = b""
out = p.stdout.decode("utf-8", "replace")
err = p.stderr.decode("utf-8", "replace")
output.write_text(out + "\n" + err, encoding="utf-8")
print("SCOUT_EXIT", p.returncode)
print("OUTPUT_TAIL", "\n".join((out + "\n" + err).splitlines()[-12:]))
if p.returncode:
    raise SystemExit(p.returncode)
print("HEADLESS_BOOT_PASS_420_FRAMES")
