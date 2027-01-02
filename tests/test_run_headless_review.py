"""Exercise the acceptance runner against disposable Git/CMake repositories."""
import importlib.util
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from unittest.mock import patch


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

    def fixture(self, missing=None, failing=None, disabled=None, skipped=None, extra_tests=()):
        cmake = ['cmake_minimum_required(VERSION 3.20)', 'project(Fixture NONE)', 'enable_testing()']
        for name in sorted((runner.REQUIRED_TESTS | {
                'PlayerSaveFileStoreTests', 'WorldPlayerPersistenceTests',
                'WorldPlayerPersistenceLifecycleTests', 'PlayerAutosaveTests',
                'PlayerSaveStateTests', 'PlayerSaveCrashTests',
                'PlayerSaveOwnershipTests', 'PlayerAutosaveInterruptionTests',
        } | set(extra_tests)) - {missing}):
            cmd = 'false' if name in (failing, skipped) else 'true'
            cmake += [f'add_test(NAME {name} COMMAND ${{CMAKE_COMMAND}} -E {cmd})',
                      f'set_tests_properties({name} PROPERTIES LABELS headless)']
        if disabled:
            cmake.append(f'set_tests_properties({disabled} PROPERTIES DISABLED TRUE)')
        if skipped:
            cmake.append(f'set_tests_properties({skipped} PROPERTIES SKIP_RETURN_CODE 1)')
        (self.source / 'CMakeLists.txt').write_text('\n'.join(cmake) + '\n')
        self.git('add', '.')
        self.git('commit', '-qm', 'Fixture')
        return self.git('rev-parse', 'HEAD'), self.git('rev-parse', 'HEAD^{tree}')

    def run_review(self, additional_required=(), **kwargs):
        commit, tree = self.fixture(**kwargs)
        result = runner.review(self.source, self.output, commit, tree, 1, additional_required)
        self.assertEqual(result, json.loads((self.output / 'receipt.json').read_text()))
        return result

    def client_fixture(self, missing=None, disabled=None, missing_headless=None):
        if not shutil.which('ninja'):
            self.skipTest('Ninja required for client acceptance')
        commit, tree = self.fixture(missing=missing_headless)
        sdl_dir = self.root / 'sdl'
        sdl_dir.mkdir()
        (sdl_dir / 'SDL3Config.cmake').write_text('# fixture, not an SDL library\n')
        with (self.source / 'CMakeLists.txt').open('a') as cmake:
            cmake.write('if(GAMEENGINE_BUILD_CLIENT AND GAMEENGINE_BUILD_GRAPHICS_TESTS)\n')
            for name in sorted(runner.CLIENT_REQUIRED_TESTS - {missing, 'WorldArtPackagingIntegration'}):
                cmake.write(f'add_test(NAME {name} COMMAND ${{CMAKE_COMMAND}} -E true)\n')
                cmake.write(f'set_tests_properties({name} PROPERTIES LABELS client)\n')
            if missing != 'WorldArtPackagingIntegration':
                cmake.write('if(CMAKE_GENERATOR MATCHES "^Ninja")\n'
                            'add_test(NAME WorldArtPackagingIntegration COMMAND ${CMAKE_COMMAND} -E true)\n'
                            'set_tests_properties(WorldArtPackagingIntegration PROPERTIES LABELS client)\n'
                            'endif()\n')
            if disabled:
                cmake.write(f'set_tests_properties({disabled} PROPERTIES DISABLED TRUE)\n')
            cmake.write('add_test(NAME DummyEnvironment COMMAND "${Python3_EXECUTABLE}" '
                        '-c "import os; assert os.environ[\'SDL_VIDEODRIVER\'] == \'dummy\'; '
                        'assert os.environ[\'SDL_AUDIODRIVER\'] == \'nonexistent-test-driver\'; '
                        'assert \'SDL_AUDIO_DRIVER\' not in os.environ")\n')
            cmake.write('set_tests_properties(DummyEnvironment PROPERTIES '
                        'ENVIRONMENT "SDL_AUDIODRIVER=nonexistent-test-driver")\nendif()\n')
        self.git('add', '.')
        self.git('commit', '-qm', 'Client fixture')
        return sdl_dir, self.git('rev-parse', 'HEAD'), self.git('rev-parse', 'HEAD^{tree}')

    def test_client_mode_all_labels_and_driver_override(self):
        sdl_dir, commit, tree = self.client_fixture()
        with patch.dict(os.environ, {'SDL_AUDIO_DRIVER': 'hardware', 'SDL_VIDEO_DRIVER': 'hardware',
                                     'CMAKE_GENERATOR': 'Unix Makefiles'}):
            result = runner.review(self.source, self.output, commit, tree, 1, sdl_dir=sdl_dir)
        self.assertEqual(result['status'], 'commands_passed')
        self.assertEqual(result['registered_all'],
                         len(runner.REQUIRED_TESTS | runner.CLIENT_REQUIRED_TESTS) + 1)
        self.assertEqual(result['ctest_passed'], result['registered_all'])
        self.assertNotIn('registered_headless', result)
        self.assertEqual(result['sdl_dir'], str(sdl_dir))
        self.assertIn('WorldArtPackagingIntegration', result['required_tests'])
        configure = next(step['command'] for step in result['steps'] if step['name'] == 'configure')
        self.assertEqual(configure[configure.index('-G') + 1], 'Ninja')
        self.assertEqual(result['ctest_nonpassing'], [])
        self.assertEqual(result, json.loads((self.output / 'receipt.json').read_text()))

    def test_client_mode_missing_registration(self):
        sdl_dir, commit, tree = self.client_fixture(missing='AudioGraphicsTests')
        result = runner.review(self.source, self.output, commit, tree, 1, sdl_dir=sdl_dir)
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['missing_required'], ['AudioGraphicsTests'])
        self.assertNotIn('ctest', [step['name'] for step in result['steps']])

    def test_client_mode_disabled_registration(self):
        sdl_dir, commit, tree = self.client_fixture(disabled='AudioGraphicsTests')
        result = runner.review(self.source, self.output, commit, tree, 1, sdl_dir=sdl_dir)
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['ctest_nonpassing'], ['AudioGraphicsTests'])

    def test_client_mode_missing_character_capture(self):
        name = 'CharacterFitPreviewTests.diagonal'
        self.assertIn(name, runner.CLIENT_REQUIRED_TESTS)
        sdl_dir, commit, tree = self.client_fixture(missing=name)
        result = runner.review(self.source, self.output, commit, tree, 1, sdl_dir=sdl_dir)
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['missing_required'], [name])
        self.assertNotIn('ctest', [step['name'] for step in result['steps']])

    def test_client_mode_missing_published_world_launch(self):
        name = 'PublishedWorldClientLaunchTests'
        self.assertIn(name, runner.CLIENT_REQUIRED_TESTS)
        sdl_dir, commit, tree = self.client_fixture(missing=name)
        result = runner.review(self.source, self.output, commit, tree, 1, sdl_dir=sdl_dir)
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['missing_required'], [name])

    def test_client_mode_disabled_save_graphics(self):
        name = 'PlayerSaveGraphicsTests'
        self.assertIn(name, runner.CLIENT_REQUIRED_TESTS)
        sdl_dir, commit, tree = self.client_fixture(disabled=name)
        result = runner.review(self.source, self.output, commit, tree, 1, sdl_dir=sdl_dir)
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['ctest_nonpassing'], [name])

    def test_client_mode_missing_packaging_registration(self):
        sdl_dir, commit, tree = self.client_fixture(missing='WorldArtPackagingIntegration')
        result = runner.review(self.source, self.output, commit, tree, 1, sdl_dir=sdl_dir)
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['missing_required'], ['WorldArtPackagingIntegration'])
        self.assertNotIn('ctest', [step['name'] for step in result['steps']])

    def test_client_mode_disabled_packaging_registration(self):
        sdl_dir, commit, tree = self.client_fixture(disabled='WorldArtPackagingIntegration')
        result = runner.review(self.source, self.output, commit, tree, 1, sdl_dir=sdl_dir)
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['ctest_nonpassing'], ['WorldArtPackagingIntegration'])

    def test_client_mode_invalid_sdl_path(self):
        commit, tree = self.fixture()
        with self.assertRaisesRegex(ValueError, 'SDL3 CMake package config'):
            runner.review(self.source, self.output, commit, tree, 1, sdl_dir=self.root)
        self.assertFalse(self.output.exists())

    def test_alternate_index_cannot_hide_staged_change(self):
        commit, tree = self.fixture()
        alternate = self.root / 'alternate-index'
        with patch.dict(os.environ, {'GIT_INDEX_FILE': str(alternate)}):
            self.git('read-tree', 'HEAD')
        changed = self.source / 'tools/check_documentation.py'
        original = changed.read_bytes()
        changed.write_bytes(original + b'# staged fixture\n')
        self.git('add', 'tools/check_documentation.py')
        changed.write_bytes(original)
        self.assertTrue(self.git('status', '--porcelain'))
        with patch.dict(os.environ, {'GIT_INDEX_FILE': str(alternate)}):
            self.assertEqual(self.git('status', '--porcelain'), '')
            with self.assertRaisesRegex(ValueError, 'GIT_INDEX_FILE'):
                runner.review(self.source, self.output, commit, tree, 1)
        self.assertFalse(self.output.exists())
        self.assertTrue(self.git('status', '--porcelain'))

    def test_inherited_git_config_rejected_before_output(self):
        commit, tree = self.fixture()
        with patch.dict(os.environ, {'GIT_CONFIG_COUNT': '1',
                                     'GIT_CONFIG_KEY_0': 'core.bare',
                                     'GIT_CONFIG_VALUE_0': 'false'}):
            with self.assertRaisesRegex(ValueError, 'GIT_CONFIG_COUNT'):
                runner.review(self.source, self.output, commit, tree, 1)
        self.assertFalse(self.output.exists())

    def test_inherited_git_directory_and_worktree_rejected(self):
        commit, tree = self.fixture()
        with patch.dict(os.environ, {'GIT_DIR': str(self.source / '.git'),
                                     'GIT_WORK_TREE': str(self.source)}):
            with self.assertRaisesRegex(ValueError, 'GIT_DIR, GIT_WORK_TREE'):
                runner.review(self.source, self.output, commit, tree, 1)
        self.assertFalse(self.output.exists())

    def test_nonlocal_git_environment_allowed(self):
        commit, tree = self.fixture()
        with patch.dict(os.environ, {'GIT_TERMINAL_PROMPT': '0'}):
            result = runner.review(self.source, self.output, commit, tree, 1)
        self.assertEqual(result['status'], 'commands_passed')
        self.assertEqual(result['ctest_passed'], len(runner.REQUIRED_TESTS))
        self.assertTrue(result['python_tests']['all_discovered_passed'])

    def test_latest_candidate_registrations_are_mandatory(self):
        for name in ('GameLaunchOptionsTests', 'StarterRegionTests',
                     'InventoryTransactionTests', 'RewardTableTests',
                     'AudioAssetChecks', 'WorldArtAssetChecks'):
            with self.subTest(name=name), tempfile.TemporaryDirectory() as directory:
                self.assertIn(name, runner.REQUIRED_TESTS)
                # Reuse the disposable repository, but keep independent evidence.
                commit, tree = self.fixture(missing=name)
                output = Path(directory) / 'evidence'
                result = runner.review(self.source, output, commit, tree, 1)
                self.assertEqual(result['status'], 'failed')
                self.assertEqual(result['missing_required'], [name])
                self.assertNotIn('ctest', [step['name'] for step in result['steps']])

    def test_client_only_registration_cannot_pass_headless_gate(self):
        name = 'AudioPlaybackTests'
        self.assertIn(name, runner.CLIENT_REQUIRED_TESTS)
        result = self.run_review(extra_tests=(name,))
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['missing_required'], [])
        self.assertIn('Client-only tests in headless inventory: ' + name, result['error'])
        self.assertNotIn('ctest', [step['name'] for step in result['steps']])

    def test_full_gate(self):
        result = self.run_review()
        self.assertEqual(result['status'], 'commands_passed')
        self.assertEqual(result['registered_headless'], len(runner.REQUIRED_TESTS))
        self.assertNotIn('WorldArtPackagingIntegration', result['required_tests'])
        configure = next(step['command'] for step in result['steps'] if step['name'] == 'configure')
        self.assertNotIn('-G', configure)
        self.assertEqual(result['ctest_passed'], len(runner.REQUIRED_TESTS))
        self.assertEqual(result['ctest_nonpassing'], [])
        self.assertEqual(result['python_tests']['successful'], 1)
        self.assertTrue(result['python_tests']['all_discovered_passed'])
        self.assertTrue(all(not items for items in result['python_tests']['nonpassing_details'].values()))
        self.assertEqual(len(result['steps']), 9)
        self.assertTrue(all((self.output / x['log']).is_file() for x in result['steps']))

    def review_python_fixture(self, content):
        (self.source / 'tests/test_fixture.py').write_text(content)
        result = self.run_review()
        self.assertEqual(result['python_tests'], json.loads((self.output / 'python-tests.json').read_text()))
        self.assertEqual(result['ctest_nonpassing'], [])
        self.assertEqual(next(x for x in result['steps'] if x['name'] == 'documentation')['exit_code'], 0)
        return result

    def test_default_test_jobs_ignores_inherited_parallelism(self):
        commit, tree = self.fixture()
        with (self.source / 'CMakeLists.txt').open('a') as cmake:
            cmake.write('add_test(NAME ParallelEnvironment COMMAND "${Python3_EXECUTABLE}" '
                        '-c "import os; assert \'CTEST_PARALLEL_LEVEL\' not in os.environ")\n'
                        'set_tests_properties(ParallelEnvironment PROPERTIES LABELS headless)\n')
        self.git('add', '.')
        self.git('commit', '-qm', 'Check concurrency environment')
        commit, tree = self.git('rev-parse', 'HEAD'), self.git('rev-parse', 'HEAD^{tree}')
        with patch.dict(os.environ, {'CTEST_PARALLEL_LEVEL': '8'}):
            result = runner.review(self.source, self.output, commit, tree, 2)
            self.assertEqual(os.environ['CTEST_PARALLEL_LEVEL'], '8')
        self.assertEqual(result['status'], 'commands_passed')
        self.assertEqual(result['build_jobs'], 2)
        self.assertEqual(result['test_jobs'], 1)
        command = next(x['command'] for x in result['steps'] if x['name'] == 'ctest')
        self.assertEqual(command[-2:], ['--parallel', '1'])

    def test_explicit_test_jobs_cli(self):
        commit, tree = self.fixture()
        process = subprocess.run([os.sys.executable, str(Path(runner.__file__)),
                                  str(self.source), str(self.output), commit, tree,
                                  '--jobs', '1', '--test-jobs', '2'],
                                 capture_output=True, text=True)
        self.assertEqual(process.returncode, 0, process.stderr + process.stdout)
        result = json.loads((self.output / 'receipt.json').read_text())
        self.assertEqual(result['status'], 'commands_passed')
        self.assertEqual(result['build_jobs'], 1)
        self.assertEqual(result['test_jobs'], 2)
        command = next(x['command'] for x in result['steps'] if x['name'] == 'ctest')
        self.assertEqual(command[-2:], ['--parallel', '2'])

    def test_nonpositive_test_jobs_refused(self):
        commit, tree = self.fixture()
        for jobs in (0, -1):
            with self.subTest(jobs=jobs):
                with self.assertRaisesRegex(ValueError, 'Test jobs must be positive'):
                    runner.review(self.source, self.output, commit, tree, 1, test_jobs=jobs)
                self.assertFalse(self.output.exists())

    def test_empty_python_discovery_refused(self):
        result = self.review_python_fixture('import unittest\n')
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['python_tests']['discovered'], 0)
        self.assertEqual(result['python_tests']['successful'], 0)

    def test_all_skipped_python_discovery_refused(self):
        result = self.review_python_fixture('import unittest\nclass Test(unittest.TestCase):\n'
                                            ' @unittest.skip("fixture")\n def test_skip(self): pass\n')
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['python_tests']['run'], 1)
        self.assertEqual(result['python_tests']['skipped'], 1)
        self.assertEqual(result['python_tests']['successful'], 0)

    def test_mixed_python_skips_preserve_success(self):
        result = self.review_python_fixture('import unittest\nclass Test(unittest.TestCase):\n'
                                            ' def test_ok(self): pass\n'
                                            ' @unittest.skip("fixture")\n def test_skip(self): pass\n')
        self.assertEqual(result['status'], 'commands_passed')
        self.assertEqual(result['python_tests']['discovered'], 2)
        self.assertEqual(result['python_tests']['successful'], 1)
        self.assertEqual(result['python_tests']['skipped'], 1)
        self.assertFalse(result['python_tests']['all_discovered_passed'])
        self.assertEqual(result['python_tests']['nonpassing_details']['skipped'],
                         [{'test': 'test_fixture.Test.test_skip', 'reason': 'fixture'}])

    def test_class_fixture_skip_identified_without_inflating_passes(self):
        result = self.review_python_fixture(
            'import unittest\nclass Test(unittest.TestCase):\n def test_ok(self): pass\n'
            'class Skipped(unittest.TestCase):\n @classmethod\n'
            ' def setUpClass(cls): raise unittest.SkipTest("class fixture")\n'
            ' def test_a(self): pass\n def test_b(self): pass\n')
        self.assertEqual(result['status'], 'commands_passed')
        report = result['python_tests']
        self.assertEqual((report['discovered'], report['run'], report['successful']), (3, 1, 1))
        self.assertFalse(report['all_discovered_passed'])
        self.assertEqual(report['nonpassing_details']['skipped'],
                         [{'test': 'setUpClass (test_fixture.Skipped)', 'reason': 'class fixture'}])

    def test_python_expected_failure_is_not_complete_coverage(self):
        result = self.review_python_fixture(
            'import unittest\nclass Test(unittest.TestCase):\n def test_ok(self): pass\n'
            ' @unittest.expectedFailure\n def test_xfail(self): self.fail("fixture")\n')
        self.assertEqual(result['status'], 'commands_passed')
        report = result['python_tests']
        self.assertFalse(report['all_discovered_passed'])
        self.assertEqual(report['nonpassing_details']['expected_failures'],
                         ['test_fixture.Test.test_xfail'])

    def test_python_nonpassing_ids_include_subtests_errors_and_unexpected_success(self):
        result = self.review_python_fixture(
            'import unittest\nclass Test(unittest.TestCase):\n def test_ok(self): pass\n'
            ' def test_sub(self):\n  with self.subTest(i=1): self.fail("fixture")\n'
            ' def test_error(self): raise RuntimeError("fixture")\n'
            ' @unittest.expectedFailure\n def test_xpass(self): pass\n')
        self.assertEqual(result['status'], 'failed')
        report = result['python_tests']
        self.assertFalse(report['all_discovered_passed'])
        self.assertEqual(report['nonpassing_details']['failures'],
                         ['test_fixture.Test.test_sub (i=1)'])
        self.assertEqual(report['nonpassing_details']['errors'], ['test_fixture.Test.test_error'])
        self.assertEqual(report['nonpassing_details']['unexpected_successes'],
                         ['test_fixture.Test.test_xpass'])

    def test_failing_python_discovery_retains_counts(self):
        result = self.review_python_fixture('import unittest\nclass Test(unittest.TestCase):\n'
                                            ' def test_ok(self): pass\n def test_fail(self): self.fail("fixture")\n')
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['python_tests']['successful'], 1)
        self.assertEqual(result['python_tests']['failures'], 1)

    def test_missing_registration_stops_before_test_execution(self):
        result = self.run_review(missing='StarterJourneyReplayCliTests')
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['missing_required'], ['StarterJourneyReplayCliTests'])
        self.assertNotIn('ctest', [x['name'] for x in result['steps']])

    def test_missing_content_validation_registration(self):
        self.assertIn('ContentValidationTests', runner.REQUIRED_TESTS)
        self.assert_missing_persistence_test('ContentValidationTests')

    def test_missing_quest_definition_registration(self):
        self.assertIn('QuestDefinitionTests', runner.REQUIRED_TESTS)
        self.assert_missing_persistence_test('QuestDefinitionTests')

    def test_missing_dialogue_definition_registration(self):
        self.assertIn('DialogueDefinitionTests', runner.REQUIRED_TESTS)
        self.assert_missing_persistence_test('DialogueDefinitionTests')

    def test_client_mode_missing_dialogue_definition_registration(self):
        sdl_dir, commit, tree = self.client_fixture(missing_headless='DialogueDefinitionTests')
        result = runner.review(self.source, self.output, commit, tree, 1, sdl_dir=sdl_dir)
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['missing_required'], ['DialogueDefinitionTests'])
        self.assertNotIn('ctest', [step['name'] for step in result['steps']])

    def test_missing_quest_world_integration_registration(self):
        self.assertIn('QuestWorldIntegrationTests', runner.REQUIRED_TESTS)
        self.assert_missing_persistence_test('QuestWorldIntegrationTests')

    def test_client_mode_missing_quest_world_integration_registration(self):
        sdl_dir, commit, tree = self.client_fixture(missing_headless='QuestWorldIntegrationTests')
        result = runner.review(self.source, self.output, commit, tree, 1, sdl_dir=sdl_dir)
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['missing_required'], ['QuestWorldIntegrationTests'])
        self.assertNotIn('ctest', [step['name'] for step in result['steps']])

    def test_missing_quest_dialogue_integration_registration(self):
        self.assertIn('QuestDialogueIntegrationTests', runner.REQUIRED_TESTS)
        self.assert_missing_persistence_test('QuestDialogueIntegrationTests')

    def test_client_mode_missing_quest_dialogue_integration_registration(self):
        sdl_dir, commit, tree = self.client_fixture(missing_headless='QuestDialogueIntegrationTests')
        result = runner.review(self.source, self.output, commit, tree, 1, sdl_dir=sdl_dir)
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['missing_required'], ['QuestDialogueIntegrationTests'])
        self.assertNotIn('ctest', [step['name'] for step in result['steps']])

    def test_missing_pcm_peak_registration(self):
        self.assertIn('AudioPcmPeakTests', runner.REQUIRED_TESTS)
        self.assert_missing_persistence_test('AudioPcmPeakTests')

    def test_client_mode_missing_headless_pcm_peak_registration(self):
        sdl_dir, commit, tree = self.client_fixture(missing_headless='AudioPcmPeakTests')
        result = runner.review(self.source, self.output, commit, tree, 1, sdl_dir=sdl_dir)
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['missing_required'], ['AudioPcmPeakTests'])
        self.assertNotIn('ctest', [step['name'] for step in result['steps']])

    def test_additional_required_registration_missing(self):
        result = self.run_review(additional_required=['OptionalFutureTest'])
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['required_tests'], sorted(runner.REQUIRED_TESTS | {'OptionalFutureTest'}))
        self.assertEqual(result['missing_required'], ['OptionalFutureTest'])
        self.assertNotIn('ctest', [x['name'] for x in result['steps']])

    def test_additional_required_cli_passes_and_deduplicates(self):
        extra = {'OptionalFutureTest', 'FutureRegression'}
        commit, tree = self.fixture(extra_tests=extra)
        process = subprocess.run([os.sys.executable, str(Path(runner.__file__)),
                                  str(self.source), str(self.output), commit, tree,
                                  '--jobs', '1', '--require-test', 'OptionalFutureTest',
                                  '--require-test', 'FutureRegression',
                                  '--require-test', 'OptionalFutureTest'],
                                 capture_output=True, text=True)
        self.assertEqual(process.returncode, 0, process.stderr + process.stdout)
        result = json.loads((self.output / 'receipt.json').read_text())
        self.assertEqual(result['status'], 'commands_passed')
        self.assertEqual(result['required_tests'], sorted(runner.REQUIRED_TESTS | extra))
        self.assertEqual(result['ctest_passed'], len(runner.REQUIRED_TESTS | extra))

    def test_additional_required_disabled_is_not_a_pass(self):
        result = self.run_review(additional_required=['OptionalFutureTest'],
                                 extra_tests=['OptionalFutureTest'], disabled='OptionalFutureTest')
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['missing_required'], [])
        self.assertEqual(result['ctest_nonpassing'], ['OptionalFutureTest'])

    def test_failure_retains_other_check_results(self):
        result = self.run_review(failing='AudioFeedbackTests')
        self.assertEqual(result['status'], 'failed')
        codes = {x['name']: x['exit_code'] for x in result['steps']}
        self.assertNotEqual(codes['ctest'], 0)
        self.assertEqual(codes['documentation'], 0)
        self.assertEqual(codes['python-tests'], 0)

    def test_disabled_registration_is_not_a_pass(self):
        result = self.run_review(disabled='AudioFeedbackTests')
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['ctest_nonpassing'], ['AudioFeedbackTests'])
        self.assertEqual(next(x for x in result['steps'] if x['name'] == 'ctest')['exit_code'], 0)

    def test_skipped_registration_is_not_a_pass(self):
        result = self.run_review(skipped='AudioFeedbackTests')
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['ctest_nonpassing'], ['AudioFeedbackTests'])
        self.assertEqual(next(x for x in result['steps'] if x['name'] == 'ctest')['exit_code'], 0)

    def test_invalid_inventory_retains_failed_receipt(self):
        commit, tree = self.fixture()
        valid = json.dumps({'tests': [{'name': name} for name in sorted(runner.REQUIRED_TESTS)]})
        original_run = subprocess.run
        for i, content in enumerate(('null', '[]', '{"tests": null}', '{"tests": {}}',
                                     '{"tests": [null]}', '{"tests": [{"name": []}]}',
                                     '{"tests": [{"name": ""}]}', '{"tests": [{"name": 7}]}',
                                     '{"tests": [{"name": "A"}, {"name": "A"}]}',
                                     '{"tests": [], ' + valid[1:],
                                     '{"tests": [{"name": "A", "name": "B"}]}')):
            with self.subTest(content=content):
                def run(command, *args, **kwargs):
                    if '--show-only=json-v1' in command:
                        kwargs['stdout'].write(content.encode('utf-8'))
                        return subprocess.CompletedProcess(command, 0)
                    return original_run(command, *args, **kwargs)
                output = self.root / f'evidence-{i}'
                with patch.object(runner.subprocess, 'run', side_effect=run):
                    result = runner.review(self.source, output, commit, tree, 1)
                self.assertEqual(result['status'], 'failed')
                self.assertIn('CTest inventory', result['error'])
                self.assertEqual(result, json.loads((output / 'receipt.json').read_text()))
                self.assertEqual((output / 'inventory.log').read_text(), content)
                self.assertNotIn('ctest', {step['name'] for step in result['steps']})
                self.assertFalse((output / 'ctest.junit.xml').exists())

    def test_incomplete_or_duplicate_junit_refused(self):
        report = self.root / 'report.xml'
        for content in ('<testsuite/>', '<testsuite><testcase name="A" status="run"/>'
                        '<testcase name="A" status="run"/></testsuite>'):
            report.write_text(content)
            with self.assertRaises(ValueError):
                runner.ctest_evidence(report, {'A'})

    def test_contradictory_junit_aggregates_refused(self):
        report = self.root / 'report.xml'
        for attr in ('tests="2"', 'tests="0"', 'tests="oops"', 'failures="1"',
                     'disabled="1"', 'skipped="1"', 'errors="1"', 'failures="-1"'):
            with self.subTest(attr=attr):
                report.write_text(f'<testsuite {attr}><testcase name="A" status="run"/></testsuite>')
                with self.assertRaisesRegex(ValueError, 'CTest JUnit aggregate'):
                    runner.ctest_evidence(report, {'A'})

    def test_consistent_or_minimal_junit_aggregates_accepted(self):
        report = self.root / 'report.xml'
        for attr in ('', 'tests="1" failures="0" disabled="0" skipped="0"'):
            with self.subTest(attr=attr):
                report.write_text(f'<testsuite {attr}><testcase name="A" status="run"/></testsuite>')
                self.assertEqual(runner.ctest_evidence(report, {'A'}),
                                 {'ctest_reported': 1, 'ctest_nonpassing': [], 'ctest_passed': 1})

    def test_pin_mismatch_and_dirty_checkout_refused(self):
        commit, tree = self.fixture()
        with self.assertRaises(ValueError):
            runner.review(self.source, self.output, commit, '0' * 40, 1)
        (self.source / 'untracked').write_text('dirty')
        with self.assertRaises(ValueError):
            runner.review(self.source, self.output, commit, tree, 1)
        self.assertFalse(self.output.exists())

    def test_ignored_source_file_refused(self):
        commit, tree = self.fixture()
        cache = self.source / 'tests/__pycache__'
        cache.mkdir()
        (cache / 'unreviewed.py').write_text('unreviewed')
        self.assertEqual(self.git('status', '--porcelain'), '')
        with self.assertRaisesRegex(ValueError, 'Untracked or ignored'):
            runner.review(self.source, self.output, commit, tree, 1)
        self.assertFalse(self.output.exists())

    def test_hidden_index_flags_refused(self):
        commit, tree = self.fixture()
        for flag, undo in (('--assume-unchanged', '--no-assume-unchanged'),
                           ('--skip-worktree', '--no-skip-worktree')):
            with self.subTest(flag=flag):
                self.git('update-index', flag, 'CMakeLists.txt')
                try:
                    with self.assertRaisesRegex(ValueError, 'Index flags'):
                        runner.review(self.source, self.output, commit, tree, 1)
                    self.assertFalse(self.output.exists())
                finally:
                    self.git('update-index', undo, 'CMakeLists.txt')

    def test_missing_checkpoint_registration_refused(self):
        self.assertIn('StarterTutorialCheckpointTests', runner.REQUIRED_TESTS)
        result = self.run_review(missing='StarterTutorialCheckpointTests')
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['missing_required'], ['StarterTutorialCheckpointTests'])
        self.assertNotIn('ctest', [x['name'] for x in result['steps']])

    def assert_missing_persistence_test(self, name):
        result = self.run_review(missing=name)
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['missing_required'], [name])
        self.assertNotIn('ctest', [x['name'] for x in result['steps']])

    def test_missing_world_persistence_refused(self):
        self.assert_missing_persistence_test('WorldPlayerPersistenceTests')

    def test_missing_world_lifecycle_refused(self):
        self.assert_missing_persistence_test('WorldPlayerPersistenceLifecycleTests')

    def test_missing_file_store_refused(self):
        self.assert_missing_persistence_test('PlayerSaveFileStoreTests')

    def test_missing_autosave_refused(self):
        self.assert_missing_persistence_test('PlayerAutosaveTests')

    def test_missing_save_state_refused(self):
        self.assert_missing_persistence_test('PlayerSaveStateTests')

    def test_missing_save_crash_refused(self):
        self.assert_missing_persistence_test('PlayerSaveCrashTests')

    def test_missing_save_ownership_refused(self):
        self.assert_missing_persistence_test('PlayerSaveOwnershipTests')

    def test_missing_autosave_interruption_refused(self):
        self.assert_missing_persistence_test('PlayerAutosaveInterruptionTests')

    def test_ignored_file_created_during_review_refused(self):
        self.fixture()
        (self.source / 'tools/check_documentation.py').write_text(
            'from pathlib import Path\n'
            'p = Path("tests/__pycache__")\n'
            'p.mkdir(exist_ok=True)\n'
            '(p / "unreviewed").write_text("new file")\n')
        self.git('add', '.')
        self.git('commit', '-qm', 'Write ignored file during review')
        result = runner.review(self.source, self.output, self.git('rev-parse', 'HEAD'),
                               self.git('rev-parse', 'HEAD^{tree}'), 1)
        self.assertEqual(result['status'], 'failed')
        self.assertIn('Untracked or ignored', result['error'])

    def test_inherited_optimization_cannot_hide_assertion_failures(self):
        self.fixture()
        with (self.source / 'CMakeLists.txt').open('a') as cmake:
            cmake.write('add_test(NAME PythonAssertionProbe COMMAND "${Python3_EXECUTABLE}" '
                        '-c "assert False")\n'
                        'set_tests_properties(PythonAssertionProbe PROPERTIES LABELS headless)\n')
        (self.source / 'tests/test_fixture.py').write_text(
            'import unittest\nclass Test(unittest.TestCase):\n def test_assertion(self): assert False\n')
        self.git('add', '.')
        self.git('commit', '-qm', 'Failing Python assertions')
        with patch.dict(os.environ, {'PYTHONOPTIMIZE': '2'}):
            result = runner.review(self.source, self.output, self.git('rev-parse', 'HEAD'),
                                   self.git('rev-parse', 'HEAD^{tree}'), 1)
            self.assertEqual(os.environ['PYTHONOPTIMIZE'], '2')
        self.assertEqual(result['status'], 'failed')
        self.assertEqual(result['ctest_nonpassing'], ['PythonAssertionProbe'])
        codes = {step['name']: step['exit_code'] for step in result['steps']}
        self.assertNotEqual(codes['ctest'], 0)
        self.assertNotEqual(codes['python-tests'], 0)
        self.assertEqual(result['python_tests']['failures'], 1)
        self.assertEqual(codes['documentation'], 0)

    def test_full_gate_with_optimization_in_parent(self):
        self.fixture()
        (self.source / 'tools/check_documentation.py').write_text(
            'import sys\nif sys.flags.optimize: raise RuntimeError("optimized")\n')
        self.git('add', '.')
        self.git('commit', '-qm', 'Check interpreter flags')
        with patch.dict(os.environ, {'PYTHONOPTIMIZE': '2'}):
            result = runner.review(self.source, self.output, self.git('rev-parse', 'HEAD'),
                                   self.git('rev-parse', 'HEAD^{tree}'), 1)
        self.assertEqual(result['status'], 'commands_passed')
        self.assertEqual(result['ctest_nonpassing'], [])


    def test_inherited_pythonpath_cannot_shadow_review_modules(self):
        self.fixture()
        foreign = self.root / 'foreign-python'
        foreign.mkdir()
        (foreign / 'unittest.py').write_text(
            'raise RuntimeError("foreign unittest loaded")\n')
        with (self.source / 'CMakeLists.txt').open('a') as cmake:
            cmake.write('add_test(NAME PythonPathProbe COMMAND "${Python3_EXECUTABLE}" '
                        '-c "import os, unittest; assert \'PYTHONPATH\' not in os.environ")\n'
                        'set_tests_properties(PythonPathProbe PROPERTIES LABELS headless)\n')
        (self.source / 'tools/check_documentation.py').write_text(
            'import os, unittest\n'
            'if "PYTHONPATH" in os.environ: raise RuntimeError("foreign search path")\n')
        self.git('add', '.')
        self.git('commit', '-qm', 'External Python path fixture')
        with patch.dict(os.environ, {'PYTHONPATH': str(foreign)}):
            result = runner.review(self.source, self.output, self.git('rev-parse', 'HEAD'),
                                   self.git('rev-parse', 'HEAD^{tree}'), 1)
            self.assertEqual(os.environ['PYTHONPATH'], str(foreign))
        self.assertEqual(result['status'], 'commands_passed', result)
        self.assertEqual(result['ctest_nonpassing'], [])
        self.assertTrue(result['python_tests']['all_discovered_passed'])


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
