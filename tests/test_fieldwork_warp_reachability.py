"""Synthetic-only diagnostics for static-vs-reachable warp approaches."""
import unittest
from research.fieldwork_warp_reachability import classify_approaches


class ReachabilityTests(unittest.TestCase):
    def test_disconnected_room_not_counted_as_reachable(self):
        free = [True] * 25
        for y in range(5):
            free[y * 5 + 2] = False
        result = classify_approaches(5, 5, free, (0, 2),
                                      [(1, 2, 4), (3, 2, 3)])
        self.assertEqual(result["reachable_approach_indices"], [0])
        self.assertEqual(result["static_candidates"], 2)

    def test_observed_blocked_edge_prevents_candidate_press(self):
        result = classify_approaches(3, 1, [True] * 3, (0, 0),
                                      [(0, 0, 4), (2, 0, 3)],
                                      blocked={(0, 0, 3)})
        self.assertEqual(result["reachable_approach_indices"], [])

    def test_reachable_does_not_claim_transition(self):
        result = classify_approaches(2, 2, [True] * 4, (0, 0),
                                      [(1, 0, 3)])
        self.assertEqual(result["reachable_approaches"], 1)
        self.assertEqual(result["status"], "STATIC_BFS_ONLY_NOT_A_VERIFIED_WARP")

    def test_invalid_inputs_fail_closed(self):
        with self.assertRaises(ValueError):
            classify_approaches(2, 2, [True], (0, 0), [])
        with self.assertRaises(ValueError):
            classify_approaches(2, 2, [True] * 4, (4, 0), [])
        with self.assertRaises(ValueError):
            classify_approaches(2, 2, [True] * 4, (0, 0), [(2, 0, 1)])


if __name__ == "__main__":
    unittest.main()
