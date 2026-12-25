"""Synthetic acceptance summaries, not production execution evidence."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import check_review_pair as check

COMMIT, TREE = 'a' * 40, 'b' * 40


def receipt(client):
    names = check.REQUIRED_TESTS | check.STORY_TESTS | (check.CLIENT_REQUIRED_TESTS if client else set())
    count = len(names)
    result = {'commit': COMMIT, 'tree': TREE, 'status': 'commands_passed', 'test_jobs': 1,
              'scope': 'all registered tests; SDL dummy drivers' if client else 'headless only',
              'required_tests': sorted(names), 'missing_required': [],
              'registered_all' if client else 'registered_headless': count,
              'ctest_reported': count, 'ctest_passed': count, 'ctest_nonpassing': [],
              'steps': [{'name': name, 'exit_code': 0} for name in sorted(check.STEPS)],
              'python_tests': {'discovered': 4, 'run': 4, 'successful': 4, 'all_discovered_passed': True,
                               **dict.fromkeys(check.NONPASSING, 0),
                               'nonpassing_details': {k: [] for k in check.NONPASSING}}}
    if client:
        result['sdl_environment'] = {'SDL_VIDEODRIVER': 'dummy', 'SDL_AUDIODRIVER': 'dummy'}
    return result


class ReviewPairTests(unittest.TestCase):
    def test_matching_pair_is_not_release_approval(self):
        result = check.check_pair(receipt(True), receipt(False), COMMIT, TREE)
        self.assertTrue(result['summary_checks_passed'])
        self.assertFalse(result['release_approved'])

    def test_mismatched_pins_and_swapped_scope(self):
        for key in ('commit', 'tree'):
            with self.subTest(key=key):
                other = receipt(False)
                other[key] = 'c' * 40
                self.assertFalse(check.check_pair(receipt(True), other, COMMIT, TREE)['summary_checks_passed'])
        self.assertFalse(check.check_pair(receipt(False), receipt(True), COMMIT, TREE)['summary_checks_passed'])
        with self.assertRaises(ValueError):
            check.check_pair(receipt(True), receipt(False), 'a', TREE)

    def test_runner_pass_is_not_sufficient(self):
        for changes in ({'test_jobs': 2}, {'test_jobs': True}, {'status': 'failed'},
                        {'missing_required': ['a']}, {'ctest_passed': 1}, {'ctest_nonpassing': ['a']},
                        {'steps': []}, {'sdl_environment': {}}, {'required_tests': []}):
            with self.subTest(changes=changes):
                client = receipt(True)
                client.update(changes)
                self.assertFalse(check.check_pair(client, receipt(False), COMMIT, TREE)['summary_checks_passed'])
        client = receipt(True)
        client['steps'][0]['exit_code'] = 1
        self.assertFalse(check.check_pair(client, receipt(False), COMMIT, TREE)['summary_checks_passed'])

    def test_required_story_registration_and_python_details(self):
        headless = receipt(False)
        headless['required_tests'].remove('QuestDialogueIntegrationTests')
        self.assertFalse(check.check_pair(receipt(True), headless, COMMIT, TREE)['summary_checks_passed'])
        for changes in ({'skipped': 1}, {'all_discovered_passed': False}, {'successful': 3},
                        {'nonpassing_details': {}}, {'discovered': True}):
            with self.subTest(changes=changes):
                headless = receipt(False)
                headless['python_tests'].update(changes)
                self.assertFalse(check.check_pair(receipt(True), headless, COMMIT, TREE)['summary_checks_passed'])

    def test_malformed_receipts_and_cli(self):
        self.assertFalse(check.check_pair([], None, COMMIT, TREE)['summary_checks_passed'])
        with tempfile.TemporaryDirectory() as temp:
            client, headless = Path(temp) / 'client.json', Path(temp) / 'headless.json'
            client.write_text(json.dumps(receipt(True)), encoding='utf-8')
            headless.write_text(json.dumps(receipt(False)), encoding='utf-8')
            command = [sys.executable, str(Path(check.__file__)), str(client), str(headless), COMMIT, TREE]
            result = subprocess.run(command, capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertFalse(json.loads(result.stdout)['release_approved'])
            headless.write_text('{"commit":"a","commit":"b"}', encoding='utf-8')
            result = subprocess.run(command, capture_output=True, text=True)
            self.assertEqual(result.returncode, 1)
            self.assertIn('Duplicate receipt field', result.stderr)


if __name__ == '__main__':
    unittest.main()
