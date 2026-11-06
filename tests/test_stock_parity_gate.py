"""ROM-free regression for independent stock replay QA gate."""
import unittest
from research.zone_fieldwork_runner import stock_parity_passed


class StockParityGateTests(unittest.TestCase):
    def test_complete_replay_passes(self):
        self.assertTrue(stock_parity_passed({
            "status": "PASS", "sampled_frames": 157, "matching_frames": 157}))

    def test_unavailable_or_failed_replays_fail_closed(self):
        for status in ("UNAVAILABLE_NO_FRAME_SAMPLES",
                       "UNAVAILABLE_NO_AUTOPILOT_START", "MISMATCH",
                       "REPLAY_INPUT_CONFLICT", "STOCK_EXECUTION_FAILED",
                       "NOT_RUN_EMULATOR_FAILED", "FUTURE_UNKNOWN"):
            with self.subTest(status=status):
                self.assertFalse(stock_parity_passed({"status": status,
                    "sampled_frames": 0}))

    def test_missing_or_partial_accounting_fails(self):
        for result in ({"status": "PASS"},
                       {"status": "PASS", "sampled_frames": 0,
                        "matching_frames": 0},
                       {"status": "PASS", "sampled_frames": 157,
                        "matching_frames": 12}):
            with self.subTest(result=result):
                self.assertFalse(stock_parity_passed(result))


if __name__ == "__main__":
    unittest.main()
