import tempfile
import unittest
from pathlib import Path
from research.field_capture_export import export,W,H

class TestFieldCapture(unittest.TestCase):
    def test_same_frame_original_hd_and_metadata(self):
        raw=bytes([1,2,3,255])*(W*H)
        with tempfile.TemporaryDirectory() as directory:
            result=export(raw,Path(directory),7000)
            self.assertEqual(result["original_source"],"HD_center_live_mGBA_240x160")
            self.assertTrue((Path(directory)/"ricognizione_iniziale"/"originale"/"frame_007000.png").is_file())
            self.assertTrue((Path(directory)/"ricognizione_iniziale"/"hd"/"frame_007000.png").is_file())
    def test_unverified_movement_cannot_be_labeled_step(self):
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError,"unverified"):
                export(bytes(W*H*4),Path(directory),7000,step=1,kind="passo")
if __name__=="__main__":unittest.main()
