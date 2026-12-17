"""Behavior contract: a black fade must not authenticate an HD camera."""
from pathlib import Path
import shutil,subprocess,tempfile,unittest
from PIL import Image
from research.qa_capture_video import outside_has_artwork

ROOT=Path(__file__).resolve().parents[1]

class CameraEvidenceTests(unittest.TestCase):
    def test_black_stock_bright_hd_is_a_reveal_not_an_original_match(self):
        stock=Image.new("RGBA",(240,160),(0,0,0,255))
        hd=Image.new("RGBA",(960,640),(0,0,0,255))
        hd.paste(Image.new("RGBA",(150,80),(255,170,40,255)),(450,150))
        self.assertFalse(stock.convert("RGB").getbbox())
        self.assertTrue(outside_has_artwork(hd))
        hd.paste(Image.new("RGBA",(150,80),(0,0,0,255)),(450,150))
        self.assertFalse(outside_has_artwork(hd))

    def test_roma_free_colored_witness(self):
        cc=shutil.which("gcc")
        if not cc:self.skipTest("GCC unavailable")
        with tempfile.TemporaryDirectory() as td:
            exe=Path(td)/"camera_witness.exe"
            subprocess.run([cc,"-std=c11","-Wall","-Wextra","-Werror",
                  str(ROOT/"tests/test_hd_camera_witness.c"),"-o",str(exe)],
                  check=True,capture_output=True)
            result=subprocess.run([str(exe)],check=True,capture_output=True,text=True)
            self.assertIn("HD_CAMERA_COLOR_EVIDENCE_PASS",result.stdout)

if __name__=="__main__":
    unittest.main()
