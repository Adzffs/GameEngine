"""Include the pinned story receipt checker in regular Python discovery."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

CHECKER = Path(__file__).resolve().parents[1] / 'tools' / 'continuous_story' / 'check_receipt.py'
sys.path.insert(0, str(CHECKER.parent))
import check_receipt


def load_tests(loader, tests, pattern):
    # Keep the documented standalone --self-test and normal discovery in sync.
    tests.addTests(loader.loadTestsFromTestCase(check_receipt.ReceiptTests))
    return tests


class ContinuousStoryReceiptCliTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name) / 'evidence with spaces'
        self.root.mkdir()
        stages = ('tutorial_completed', 'tracks_claimed', 'shield_claimed',
                  'fangs_accepted', 'fangs_prepared', 'fangs_killed',
                  'heart_unlocked', 'heart_accepted')
        self.ticks = {'Torren': (646, 780, 853, 882, 1075, 2469, 2527, 2594),
                      'Nessa': (646, 780, 907, 971, 1647, 3041, 3099, 3166)}
        for route, ticks in self.ticks.items():
            lines = [f'continuous_route={route}']
            lines.extend(f'{stage}_ticks={tick} world={tick} hp=50 coins=5 free=18'
                         for stage, tick in zip(stages, ticks))
            lines.append('post_clock_reload_pass=1')
            for attempt in (1, 2):
                stem = self.root / f'{route}-{attempt}'
                stem.with_suffix('.log').write_text('\n'.join(lines) + '\n', encoding='utf-8')
                stem.with_suffix('.exit').write_text('0\n', encoding='utf-8')

    def run_checker(self):
        # Run from outside the repository, as documented for separate evidence.
        return subprocess.run([sys.executable, str(CHECKER), str(self.root)],
                              cwd=self.root.parent, capture_output=True, text=True,
                              encoding='utf-8', timeout=15, check=False)

    def test_cli_reports_both_routes_without_claiming_game_execution(self):
        result = self.run_checker()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stderr, '')
        receipt = json.loads(result.stdout)
        self.assertIs(receipt['log_checks_passed'], True)
        self.assertIs(receipt['native_execution_performed_by_checker'], False)
        self.assertIs(receipt['human_pacing_measured'], False)
        self.assertEqual(set(receipt['routes']), set(self.ticks))
        for route, ticks in self.ticks.items():
            self.assertEqual([row['ticks'] for row in receipt['routes'][route]], list(ticks))

    def assert_rejected(self, diagnostic):
        result = self.run_checker()
        self.assertEqual(result.returncode, 1)
        self.assertEqual(result.stdout, '')
        self.assertIn('continuous receipt rejected:', result.stderr)
        self.assertIn(diagnostic, result.stderr)

    def test_cli_rejects_missing_exit_receipt(self):
        (self.root / 'Nessa-2.exit').unlink()
        self.assert_rejected('Nessa-2.exit')

    def test_cli_rejects_failed_process_despite_complete_markers(self):
        (self.root / 'Torren-2.exit').write_text('124\n', encoding='utf-8')
        self.assert_rejected('process did not exit zero')

    def test_cli_rejects_mislabeled_route(self):
        path = self.root / 'Nessa-2.log'
        path.write_text((self.root / 'Torren-2.log').read_text(encoding='utf-8'), encoding='utf-8')
        self.assert_rejected('wrong route')

    def test_cli_rejects_inconsistent_repeated_stages(self):
        path = self.root / 'Nessa-2.log'
        path.write_text(path.read_text(encoding='utf-8').replace('coins=5', 'coins=6'),
                        encoding='utf-8')
        self.assert_rejected('repeated stage records differ')


if __name__ == '__main__':
    unittest.main()
