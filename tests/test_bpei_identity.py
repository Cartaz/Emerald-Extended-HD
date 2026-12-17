"""Compiler-backed ROM-free SHA-1/identity regression, including padding edges."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT=Path(__file__).resolve().parents[1]

class BpeiIdentityTests(unittest.TestCase):
    def test_hash_vectors_and_reject_unknown_bpei(self):
        if not shutil.which("gcc"):
            self.skipTest("GCC not installed")
        with tempfile.TemporaryDirectory() as temp:
            exe=Path(temp)/"bpei_identity_test.exe"
            command=["gcc","-std=c11","-O2","-Wall","-Wextra","-Werror",
                     str(ROOT/"tests/test_native_bpei_identity.c"),
                     "-o",str(exe)]
            subprocess.run(command,check=True,capture_output=True,text=True,cwd=ROOT)
            proc=subprocess.run([str(exe)],check=True,capture_output=True,text=True,cwd=ROOT)
            self.assertIn("tests passed",proc.stdout)

if __name__=="__main__":
    unittest.main()
