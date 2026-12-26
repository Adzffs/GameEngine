"""Exercise real subprocess outcomes without a production checkout."""
from pathlib import Path
import sys
import tempfile
import time
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
try:
    from story_review_process import run_logged
finally:
    sys.path.pop(0)


@unittest.skipUnless(sys.platform.startswith('linux'), 'Linux review runner')
class StoryProcessTests(unittest.TestCase):
    def execute(self, command, timeout=5):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'command.log'
            with path.open('xb') as stream:
                outcome = run_logged(command, directory, stream, timeout)
            return outcome, path.read_text()

    def test_real_exit_codes_and_output(self):
        for code in (0, 124, 127):
            with self.subTest(code=code):
                outcome, output = self.execute([sys.executable, '-c',
                    f'import sys; print("stdout"); print("stderr", file=sys.stderr); sys.exit({code})'])
                self.assertEqual(outcome, (code, 'exited'))
                self.assertIn('stdout', output)
                self.assertIn('stderr', output)

    def test_launch_failure(self):
        outcome, output = self.execute(['/nonexistent-embervale-review-executable'])
        self.assertEqual(outcome, (127, 'launch_error'))
        self.assertIn('nonexistent-embervale-review-executable', output)

    def test_timeout_preserves_output_and_stops_child_group(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'command.log'
            marker = Path(directory) / 'late-write'
            child = ('import time; from pathlib import Path; time.sleep(2); '
                     f'Path({str(marker)!r}).touch()')
            parent = ('import subprocess, sys, time; '
                      f'subprocess.Popen([sys.executable, "-c", {child!r}]); '
                      'print("started", flush=True); time.sleep(30)')
            with path.open('xb') as stream:
                outcome = run_logged([sys.executable, '-c', parent], directory, stream, 1)
            self.assertEqual(outcome, (124, 'timeout'))
            self.assertIn('started', path.read_text())
            time.sleep(2)
            self.assertFalse(marker.exists(), 'timed-out descendant still executed')

    def test_invalid_timeout(self):
        with self.assertRaises(ValueError):
            self.execute([sys.executable, '-c', 'pass'], 0)


if __name__ == '__main__':
    unittest.main()
