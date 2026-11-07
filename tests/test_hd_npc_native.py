"""Synthetic C verification for ROM-only character graphics outside native GBA."""
from pathlib import Path
import os,shutil,subprocess,tempfile,unittest
ROOT=Path(__file__).resolve().parents[1]
class TestHdNpc(unittest.TestCase):
 def test_native_sprite_decode_and_clip(self):
  if not shutil.which("gcc"):self.skipTest("gcc unavailable")
  with tempfile.TemporaryDirectory() as tmp:
   exe=Path(tmp)/"npc-test.exe"
   compiler=["gcc","-std=c11","-O2","-Wall","-Wextra","-Werror",
     "-Wno-unused-function","-I",str(ROOT/"research/native"),
     "-I",str(ROOT/"upstream/mgba/include"),
     "-I",str(ROOT/"local-build/mgba/include"),
     str(ROOT/"tests/test_hd_npc_native.c"),"-o",str(exe)]
   subprocess.run(compiler,cwd=ROOT,check=True,capture_output=True,text=True)
   env=os.environ.copy()
   env["PATH"]="C:\\msys64\\mingw64\\bin;"+env.get("PATH","")
   proc=subprocess.run([str(exe)],cwd=ROOT,check=True,capture_output=True,text=True,env=env)
   self.assertIn("OK",proc.stdout)
if __name__=="__main__": unittest.main()
