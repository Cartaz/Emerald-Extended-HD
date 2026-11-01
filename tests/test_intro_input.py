"""Synthetic test for replay navigation; never loads a commercial ROM."""
import sys
import unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "research"))
from intro_input import events


class TestIntroReplay(unittest.TestCase):
    def test_event_frames_increasing(self):
        e=events()
        self.assertGreater(len(e),250)
        self.assertEqual(e,sorted(e))
    def test_held_keys_are_bounded(self):
        e=events()
        for (start,held),(end,released) in zip(e[::2],e[1::2]):
            if start >= 5700:break
            self.assertEqual(held,1)
            self.assertEqual(released,0)
            self.assertEqual(end-start,5)
    def test_exit_movement(self):
        e=dict(events())
        self.assertEqual(e[6800],16)
        self.assertEqual(e[7090],0)
        self.assertEqual(e[7200],128)
        self.assertEqual(e[7640],0)


if __name__ == "__main__":
    unittest.main()
