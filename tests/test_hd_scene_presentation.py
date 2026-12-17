"""ROM-free end-to-end C regression of 2× fullscreen original-frame renderer."""
from pathlib import Path
import shutil,subprocess,tempfile,unittest
ROOT=Path(__file__).resolve().parents[1]
class TestFullScene(unittest.TestCase):
 def test_native_fullscreen_and_scene_transition(self):
  compiler=shutil.which("gcc")
  if not compiler:self.skipTest("GCC unavailable")
  with tempfile.TemporaryDirectory() as folder:
   exe=Path(folder)/"full-scene-test.exe"
   subprocess.run([compiler,"-std=c11","-O2","-Wall","-Wextra","-Werror",
                   str(ROOT/"tests/test_hd_scene_presentation.c"),"-o",str(exe)],
                  cwd=ROOT,check=True,capture_output=True,text=True)
   p=subprocess.run([str(exe)],cwd=ROOT,check=True,capture_output=True,text=True)
   self.assertIn("ORIGINAL_PIXEL_IDENTITY_PASS",p.stdout)
if __name__=="__main__": unittest.main()
