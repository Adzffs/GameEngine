"""Exercise the acceptance runner against disposable Git/CMake repositories."""
import importlib.util
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


SPEC = importlib.util.spec_from_file_location('runner', Path(__file__).resolve().parents[1]
                                             / 'tools/run_headless_review.py')
runner = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(runner)


@unittest.skipUnless(all(shutil.which(x) for x in ('git', 'cmake', 'ctest')), 'Git and CMake required')
class ReviewTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.source = self.root / 'source'
        self.source.mkdir()
        self.output = self.root / 'evidence'
        self.git('init', '-q')
        self.git('config', 'user.name', 'Fixture')
        self.git('config', 'user.email', 'fixture@example.invalid')
        (self.source / 'tools').mkdir()
        (self.source / 'tests').mkdir()
        (self.source / 'tools/check_documentation.py').write_text('print("fixture")\n')
        (self.source / 'tests/test_fixture.py').write_text(
            'import unittest\nclass Test(unittest.TestCase):\n def test_ok(self): pass\n')
        (self.source / '.gitignore').write_text('__pycache__/\n')

    def git(self, *args):
        return subprocess.check_output(['git', '-C', str(self.source), *args], text=True).strip()

    def fixture(self, missing=None, failing=None):
        cmake = ['cmake_minimum_required(VERSION 3.20)', 'project(Fixture NONE)', 'enable_testing()']
        for name in sorted(runner.REQUIRED_TESTS - {missing}):
            cmd = 'false' if name == failing else 'true'
            cmake += [f'add_test(NAME {name} COMMAND ${{CMAKE_COMMAND}} -E {cmd})',
                      f'set_tests_properties({name} PROPERTIES LABELS headless)']
        (self.source / 'CMakeLists.txt').write_text('\n'.join(cmake) + '\n')
        self.git('add', '.')
        self.git('commit', '-qm', 'Fixture')
        return self.git('rev-parse', 'HEAD'), self.git('rev-parse', 'HEAD^{tree}')

    def run_review(self, **kwargs):
        commit, tree = self.fixture(**kwargs)
        result = runner.review(self.source, self.output, commit, tree, 1)
        self.assertEqual(result, json.loads((self.output / 'receipt.json').read_text()))
        return result

    def test_full_gate(self):
        result = self.run_review()
        self.assertEqual(result['status'], 'commands_passed')
        self.assertEqual(result['registered_headless'], len(runner.REQUIRED_TESTS))
        self.assertEqual(len(result['steps']), 9)
        self.assertTrue(all((self.output / x['log']).is_file() for x in result['steps']))

    def test_missing_registration_stops_before_test_execution(self):
        result = self.run_review(missing='StarterJourneyReplayCliTests')
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['missing_required'], ['StarterJourneyReplayCliTests'])
        self.assertNotIn('ctest', [x['name'] for x in result['steps']])

    def test_failure_retains_other_check_results(self):
        result = self.run_review(failing='AudioFeedbackTests')
        self.assertEqual(result['status'], 'failed')
        codes = {x['name']: x['exit_code'] for x in result['steps']}
        self.assertNotEqual(codes['ctest'], 0)
        self.assertEqual(codes['documentation'], 0)
        self.assertEqual(codes['python-tests'], 0)

    def test_pin_mismatch_and_dirty_checkout_refused(self):
        commit, tree = self.fixture()
        with self.assertRaises(ValueError):
            runner.review(self.source, self.output, commit, '0' * 40, 1)
        (self.source / 'untracked').write_text('dirty')
        with self.assertRaises(ValueError):
            runner.review(self.source, self.output, commit, tree, 1)
        self.assertFalse(self.output.exists())

    def test_existing_output_refused(self):
        commit, tree = self.fixture()
        self.output.mkdir()
        sentinel = self.output / 'keep'
        sentinel.write_text('keep')
        with self.assertRaises(FileExistsError):
            runner.review(self.source, self.output, commit, tree, 1)
        self.assertEqual(sentinel.read_text(), 'keep')


if __name__ == '__main__':
    unittest.main()
