"""ROM-free contract tests: warp approach inputs must face the warp tile."""
import unittest

from research.fieldwork_zone_warp_plan import warp_approaches
from research.fieldwork_warp_reachability import classify_approaches


class WarpDirectionContractTests(unittest.TestCase):
    def test_four_approaches_face_center_warp(self):
        width = height = 5
        warp = {"x": 2, "y": 2}
        approaches = warp_approaches(warp, width, height, [True] * 25)
        # BPEI/CSV convention 1=S, 2=N, 3=W, 4=E (C controller agrees).
        expected = {
            (2, 3, 2),  # south of warp -> press north
            (3, 2, 3),  # east of warp -> press west
            (1, 2, 4),  # west of warp -> press east
            (2, 1, 1),  # north of warp -> press south
        }
        self.assertEqual(set(approaches), expected)
        delta = {1: (0, 1), 2: (0, -1), 3: (-1, 0), 4: (1, 0)}
        for x, y, direction in approaches:
            dx, dy = delta[direction]
            self.assertEqual((x + dx, y + dy), (2, 2))

    def test_blocked_press_excludes_each_direction(self):
        warp = {"x": 2, "y": 2}
        approaches = warp_approaches(warp, 5, 5, [True] * 25)
        for candidate in approaches:
            x, y, direction = candidate
            result = classify_approaches(
                5, 5, [True] * 25, (x, y), [candidate],
                blocked={(x, y, {1: 1, 2: 0, 3: 2, 4: 3}[direction])},
            )
            self.assertEqual(result["reachable_approaches"], 0)

    def test_impassable_approach_filtered(self):
        free = [True] * 25
        free[3 * 5 + 2] = False
        approaches = warp_approaches({"x": 2, "y": 2}, 5, 5, free)
        self.assertNotIn((2, 3, 2), approaches)
        self.assertEqual(len(approaches), 3)


if __name__ == "__main__":
    unittest.main()
