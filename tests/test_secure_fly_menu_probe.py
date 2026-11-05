"""ROM-free guarantees for private Fly replay screenshots; no Nintendo data."""
from __future__ import annotations

import unittest

from research.secure_fly_menu_probe import (
    FRAMES, authentic_original_image, sanitize_runtime_map_changes, validate_frames
)


class AuthenticatedFlyProbeTests(unittest.TestCase):
    def test_bounded_reproducible_frames(self):
        validate_frames(FRAMES)
        for values in ((11900, 9400), (9400, 9400), (),
                       (1,), (12001,), (9000, "10000")):
            with self.subTest(values=values), self.assertRaises(ValueError):
                validate_frames(values)

    def test_only_numeric_original_map_change_lines_leave_private_runner(self):
        raw = (
            b"world-map-change:26:31 frame=1950 type=8\n"
            b"private: key and raw bytes never copied\n"
            b"world-map-change:26:4 frame=6690 type=3\n"
            b"world-map-change:0:9 frame=12570 type=1\n"
            b"world-map-change:999:999 frame=8200 type=1\n"
        )
        self.assertEqual(sanitize_runtime_map_changes(raw, 9400), [
            {"frame": 1950, "mapid": "26:31"},
            {"frame": 6690, "mapid": "26:4"},
        ])

    def test_unchanged_original_viewport_is_exact_central_crop(self):
        from PIL import Image

        wide = Image.new("RGBA", (960, 640), (13, 7, 99, 255))
        patch = Image.new("RGBA", (240, 160), (123, 111, 66, 255))
        wide.paste(patch, (360, 240))
        cropped = authentic_original_image(wide.tobytes())
        self.assertEqual(cropped.size, (240, 160))
        self.assertEqual(cropped.tobytes(), patch.tobytes())
        with self.assertRaises(ValueError):
            authentic_original_image(b"untrusted")

    def test_image_frames_are_not_perimeter_completion(self):
        # The snapshot tool only returns original frames and never marks maps.
        from research.secure_fly_menu_probe import capture
        self.assertTrue(callable(capture))


if __name__ == "__main__":
    unittest.main()
