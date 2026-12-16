"""Regression coverage for the district comparison tool. No display required."""
from contextlib import redirect_stdout
import io
import json
from pathlib import Path
import subprocess
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import check_3d_baseline as baseline


class DistrictComparisonTests(unittest.TestCase):
    def test_replay_order_is_significant(self):
        with self.assertRaisesRegex(ValueError, r"routes\[0\].ticks"):
            baseline.compare({"routes": [{"ticks": 1}, {"ticks": 2}]},
                             {"routes": [{"ticks": 2}, {"ticks": 1}]})

    def test_missing_checkpoint_and_wrong_type_are_detected(self):
        for different in ([], [1], [False], [True, True]):
            with self.subTest(different=different), self.assertRaises(ValueError):
                baseline.compare([True], different)
        with self.assertRaisesRegex(ValueError, "checkpoint"):
            baseline.compare({"checkpoint": True}, {})

    def test_static_path_verifies_reference_without_launching_a_process(self):
        with patch.object(subprocess, "run") as run, redirect_stdout(io.StringIO()):
            baseline.check(None)
        run.assert_not_called()

    def test_changed_map_is_rejected_before_starting_the_report(self):
        with patch.object(baseline, "WORLD") as world, patch.object(subprocess, "run") as run:
            world.read_bytes.return_value = b"{}"
            with self.assertRaisesRegex(ValueError, "district SHA-256"):
                baseline.check(Path("unused"))
            run.assert_not_called()

    def test_completed_but_different_story_fails(self):
        data = json.loads((baseline.REFERENCE / "replay.json").read_bytes())
        data["journey"]["story_routes"][1]["return_hp"] += 1
        with patch.object(subprocess, "run") as run, redirect_stdout(io.StringIO()):
            run.return_value.stdout = json.dumps(data).encode("utf-8")
            with self.assertRaisesRegex(ValueError, r"journey.story_routes\[1\].return_hp"):
                baseline.check(Path("report"))
            self.assertIn("--replay-river-story", run.call_args.args[0])


if __name__ == "__main__":
    unittest.main()
