"""ROM-free regression for deterministic outdoor -> indoor test input."""
import sys
import unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"research"))
from intro_to_house import replay

class TestMapTransitionReplay(unittest.TestCase):
    def test_replay_sorted_and_bounded(self):
        steps = replay()
        self.assertGreater(len(steps),300)
        self.assertEqual(steps,sorted(steps))
        self.assertLessEqual(steps[-1][0],10000)
        self.assertEqual(steps[0],(1,1))

    def test_house_dialogue_inputs_released(self):
        steps = replay()
        tail=[(f,b) for f,b in steps if f>=8500]
        self.assertTrue(tail)
        for on,off in zip(tail[::2],tail[1::2]):
            self.assertEqual(on[1],1)
            self.assertEqual(off[1],0)
            self.assertEqual(off[0]-on[0],5)

if __name__=="__main__":
    unittest.main()
