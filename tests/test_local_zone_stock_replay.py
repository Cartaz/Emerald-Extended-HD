"""ROM-free regressions for honest local controller-to-stock replays."""
from __future__ import annotations
from pathlib import Path
import sys
import tempfile
import unittest

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT))
from research.local_zone_stock_replay import merge,read_boot


class StockReplayUnitTests(unittest.TestCase):
    def sample(self):
        return [
            dict(frame="100",event="START",detail="verified_original_ram"),
            dict(frame="101",event="INPUT_DOWN",detail="mask=32"),
            dict(frame="105",event="INPUT_UP",detail="mask=0"),
            dict(frame="130",event="MOVED",detail="real_ram_displacement"),
            dict(frame="140",event="FINISHED",detail="frontier_exhausted_or_unreachable"),
        ]

    def test_only_inputs_from_original_core_not_fake_movement(self):
        events,report=merge([(1,1),(2,0),(120,1)],self.sample(),130,True)
        self.assertEqual(events,[(1,1),(2,0),(101,32),(105,0)])
        self.assertEqual(report["observed_real_movements"],1)
        self.assertFalse(report["certifies_perimeter"])

    def test_requires_authenticated_start(self):
        with self.assertRaises(ValueError):
            merge([],[],130)
        with self.assertRaises(ValueError):
            merge([],self.sample()+self.sample(),130)

    def test_pre_start_or_invalid_masks_rejected(self):
        bad=self.sample()
        bad[1]={**bad[1],"frame":"99"}
        with self.assertRaises(ValueError):
            merge([],bad,130)
        bad=self.sample()
        bad[1]={**bad[1],"detail":"mask=0"}
        with self.assertRaises(ValueError):
            merge([],bad,130)

    def test_no_real_movement_is_not_validated_as_real_movement(self):
        with self.assertRaises(ValueError):
            merge([],self.sample(),105,True)

    def test_conflicting_frames_refused(self):
        bad=self.sample()
        bad.insert(2,dict(frame="101",event="INPUT_UP",detail="mask=0"))
        with self.assertRaises(ValueError):
            merge([(1,1)],bad,130)

    def test_boot_rejects_unsorted_and_non_numeric(self):
        with tempfile.TemporaryDirectory() as folder:
            p=Path(folder)/"replay.txt"
            p.write_text("1 2\n20 0\n",encoding="ascii")
            self.assertEqual(read_boot(p),[(1,2),(20,0)])
            p.write_text("20 0\n10 1\n",encoding="ascii")
            with self.assertRaises(ValueError):
                read_boot(p)
            p.write_text("3 THREE\n",encoding="ascii")
            with self.assertRaises(ValueError):
                read_boot(p)


if __name__=="__main__":
    unittest.main()
