"""Run pinned River Crossing headless or SDL dummy-driver checks and retain evidence."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import xml.etree.ElementTree as ET


REQUIRED_TESTS = {
    'AppearanceProfileTests', 'StarterLessonSafetyTests', 'EntityDeathEventTests',
    'QuestSystemTests', 'PlayerSaveTextCodecTests', 'PlayerSaveSafetyTests',
    'StarterTutorialCheckpointTests',
    'PlayerSaveFileStoreTests', 'WorldPlayerPersistenceTests',
    'WorldPlayerPersistenceLifecycleTests', 'PlayerAutosaveTests',
    'PlayerSaveStateTests', 'PlayerSaveCrashTests',
    'PlayerSaveOwnershipTests', 'PlayerAutosaveInterruptionTests',
    'StarterJourneyReplayCliTests', 'StarterWorldVisualBridgeIntegration',
    'ProgressionIntegerLimitsTests', 'StatIntegerLimitsTests',
    'EquipmentIntegerLimitsTests', 'CombatStyleIntegerLimitsTests',
    'PlayerStatTotalTests', 'InventoryStackOperationsTests', 'AudioFeedbackTests',
    # Protect the authored-content and PCM gates in both build modes.
    'ContentValidationTests', 'QuestDefinitionTests', 'AudioPcmPeakTests',
    # The content-safety candidate also requires the dialogue/quest journey gates.
    'DialogueDefinitionTests', 'QuestWorldIntegrationTests', 'QuestDialogueIntegrationTests',
    # Require the regressions for the latest runtime fixes and shipped asset checks.
    'GameLaunchOptionsTests', 'StarterRegionTests', 'InventoryTransactionTests',
    'RewardTableTests', 'AudioAssetChecks', 'WorldArtAssetChecks',
}


CLIENT_REQUIRED_TESTS = {
    'AudioPlaybackTests', 'AudioUnavailableTests', 'AudioGraphicsTests',
    'RiverCrossingLauncherTests', 'AppearancePanelTests', 'CharacterHeldItemTests',
    'GameEngineStartupCliTests', 'PlayerSaveRecoveryCliTests',
    'EnginePlayerPersistenceLifecycleTests', 'ClientDialogueIntegrationTests',
    'ClientShopIntegrationTests', 'ClientCraftingIntegrationTests', 'ClientBankIntegrationTests',
    # Full client evidence must include rendering, published-world launch and
    # each independent character capture group (SDL >= 3.4 on this candidate).
    'PlayerSaveGraphicsTests', 'UsabilityGraphicsTests', 'PlayerAnimationTests',
    'WoodcuttingGraphicsTests', 'MiningGraphicsTests', 'WorldArtResourceGraphicsTests',
    'MeleeGraphicsTests', 'MonsterGraphicsTests', 'MeleeClickIntegrationTests',
    'CombatFeedbackTests', 'CameraPresentationTests', 'MonsterRetaliationTests',
    'QuestGraphicsTests', 'CraftingTableGraphicsTests', 'PublishedWorldClientLaunchTests',
    'CharacterFitPreviewTests.cardinal', 'CharacterFitPreviewTests.diagonal',
    'CharacterFitPreviewTests.actions', 'WorldArtPackagingIntegration',
}


# Run in a fresh, non-optimized interpreter with the reviewed source as cwd.
# Count actual successful methods, not testsRun minus skips (subtests and
# class fixtures can contribute skip records without a matching testsRun).
PYTHON_DISCOVERY = """\
import json
from pathlib import Path
import sys
import unittest

class ReviewResult(unittest.TextTestResult):
    successful = 0

    def addSuccess(self, test):
        super().addSuccess(test)
        self.successful += 1

suite = unittest.defaultTestLoader.discover('tests', pattern='test_*.py')
discovered = suite.countTestCases()
result = unittest.TextTestRunner(verbosity=2, resultclass=ReviewResult).run(suite)
evidence = {'discovered': discovered, 'run': result.testsRun,
            'successful': result.successful, 'skipped': len(result.skipped),
            'failures': len(result.failures), 'errors': len(result.errors),
            'expected_failures': len(result.expectedFailures),
            'unexpected_successes': len(result.unexpectedSuccesses),
            'nonpassing_details': {
                'skipped': [{'test': test.id(), 'reason': reason} for test, reason in result.skipped],
                'failures': [test.id() for test, _ in result.failures],
                'errors': [test.id() for test, _ in result.errors],
                'expected_failures': [test.id() for test, _ in result.expectedFailures],
                'unexpected_successes': [test.id() for test in result.unexpectedSuccesses],
            },
            'all_discovered_passed': bool(discovered and result.successful == discovered
                                          and result.testsRun == discovered
                                          and result.wasSuccessful()
                                          and not result.skipped and not result.expectedFailures)}
Path(sys.argv[1]).write_text(json.dumps(evidence, indent=2) + '\\n', encoding='utf-8')
if not result.successful:
    print('Python discovery produced no successful test methods', file=sys.stderr)
sys.exit(0 if result.wasSuccessful() and result.successful else 1)
"""


def git(source, *args):
    return subprocess.check_output(['git', '--no-replace-objects', '-C', str(source),
                                    *args], text=True).strip()


def reject_git_overrides(source):
    # Ask Git itself for repository-local variables without inheriting any
    # Git overrides during this discovery. An alternate index can conceal
    # staged changes from all of the checkout checks below.
    env = {key: value for key, value in os.environ.items() if not key.startswith('GIT_')}
    local_vars = subprocess.check_output(['git', 'rev-parse', '--local-env-vars'],
                                         cwd=source, env=env, text=True).splitlines()
    inherited = sorted(set(local_vars).intersection(os.environ))
    if inherited:
        raise ValueError('Unset repository-local Git environment variables: ' + ', '.join(inherited))


def ctest_inventory_names(path):
    def unique_object(pairs):
        obj = {}
        for key, value in pairs:
            if key in obj:
                raise ValueError(f'Duplicate field in CTest inventory: {key}')
            obj[key] = value
        return obj

    try:
        inventory = json.loads(path.read_text(encoding='utf-8'), object_pairs_hook=unique_object)
    except (json.JSONDecodeError, RecursionError) as exc:
        raise ValueError('Invalid CTest inventory JSON') from exc
    if not isinstance(inventory, dict) or not isinstance(inventory.get('tests'), list):
        raise ValueError('Invalid CTest inventory tests list')
    tests = inventory['tests']
    if not all(isinstance(test, dict) and isinstance(test.get('name'), str) and test['name']
               for test in tests):
        raise ValueError('Invalid CTest inventory names')
    names = {test['name'] for test in tests}
    if len(names) != len(tests):
        raise ValueError('Duplicate names in CTest inventory')
    return names


def ctest_evidence(path, expected):
    root = ET.parse(path).getroot()
    if root.tag != 'testsuite':
        raise ValueError('Unexpected CTest JUnit root')
    cases = root.findall('testcase')
    names = [case.attrib['name'] for case in cases]
    if len(names) != len(set(names)) or set(names) != expected:
        raise ValueError('CTest JUnit names do not match the registered inventory')
    nonpassing = sorted(case.attrib['name'] for case in cases
                        if case.get('status') != 'run' or any(
                            case.find(tag) is not None for tag in ('failure', 'error', 'skipped')))
    # CTest also emits aggregate counts. Never promote an internally
    # contradictory report to a complete pass. Older/minimal reports may omit
    # these attributes; the exact testcase inventory remains mandatory.
    if 'tests' in root.attrib and root.get('tests') != str(len(cases)):
        raise ValueError('CTest JUnit aggregate test count differs from testcase inventory')
    if not nonpassing and any(root.get(key, '0') != '0'
                              for key in ('failures', 'disabled', 'skipped', 'errors')):
        raise ValueError('CTest JUnit aggregate counts contradict passing testcases')
    return {'ctest_reported': len(cases), 'ctest_nonpassing': nonpassing,
            'ctest_passed': len(cases) - len(nonpassing)}


def review(source, output, commit, tree, jobs, additional_required=(), sdl_dir=None, *, test_jobs=1):
    client = sdl_dir is not None
    required = REQUIRED_TESTS | set(additional_required)
    if client:
        sdl_dir = Path(sdl_dir).resolve()
        if not any((sdl_dir / name).is_file() for name in ('SDL3Config.cmake', 'sdl3-config.cmake')):
            raise ValueError('Supply a directory containing an SDL3 CMake package config')
        required |= CLIENT_REQUIRED_TESTS
    label_args = [] if client else ['-L', 'headless']
    client_flag = 'ON' if client else 'OFF'
    source, output = source.resolve(), output.resolve()
    if not all(re.fullmatch(r'[0-9a-f]{40}', pin) for pin in (commit, tree)):
        raise ValueError('Supply full SHA-1 commit and tree pins')
    if jobs < 1:
        raise ValueError('Jobs must be positive')
    if test_jobs < 1:
        raise ValueError('Test jobs must be positive')
    if output == source or source in output.parents:
        raise ValueError('Evidence directory must be outside the source checkout')
    reject_git_overrides(source)
    if Path(git(source, 'rev-parse', '--show-toplevel')).resolve() != source:
        raise ValueError('Source must be the repository root')
    if git(source, 'replace', '--list') or os.path.lexists(
            git(source, 'rev-parse', '--path-format=absolute', '--git-path', 'info/grafts')):
        raise ValueError('Use a clean clone without replacement refs or grafts')

    def verify_source():
        if git(source, 'rev-parse', 'HEAD') != commit or git(source, 'rev-parse', 'HEAD^{tree}') != tree:
            raise ValueError('Source commit or tree does not match the reviewed pins')
        # NUL delimiters preserve filenames containing whitespace or newlines.
        # Without exclusion options, --others includes ignored files too.
        if git(source, 'ls-files', '--others', '-z'):
            raise ValueError('Untracked or ignored files in source checkout')
        entries = git(source, 'ls-files', '-v', '-z').split('\0')
        if any(entry and not entry.startswith('H ') for entry in entries):
            raise ValueError('Index flags or nonstandard entries hide source changes')
        if git(source, 'status', '--porcelain', '--untracked-files=all'):
            raise ValueError('Source checkout is not clean')

    verify_source()
    output.mkdir(parents=True, exist_ok=False)
    receipt = {'commit': commit, 'tree': tree, 'scope': 'all registered tests; SDL dummy drivers' if client else 'headless only',
               'required_tests': sorted(required), 'steps': [], 'status': 'incomplete',
               'build_jobs': jobs, 'test_jobs': test_jobs}

    if client:
        receipt['sdl_dir'] = str(sdl_dir)
        receipt['sdl_environment'] = {'SDL_VIDEODRIVER': 'dummy', 'SDL_AUDIODRIVER': 'dummy'}

    def save():
        (output / 'receipt.json').write_text(json.dumps(receipt, indent=2) + '\n', encoding='utf-8')

    def run(name, command):
        log = output / (name + '.log')
        # Python process-level regressions use assert; never inherit optimization.
        env = {**os.environ, 'PYTHONDONTWRITEBYTECODE': '1'}
        env.pop('PYTHONOPTIMIZE', None)
        # Do not let an unrelated checkout or globally configured module path
        # shadow the reviewed test modules or Python standard library.
        env.pop('PYTHONPATH', None)
        # Do not inherit a host-specific CTest concurrency setting.
        env.pop('CTEST_PARALLEL_LEVEL', None)
        if client:
            # Clear inherited alternate spellings; the pinned CMake tests use
            # SDL_AUDIODRIVER for both dummy playback and unavailable-driver overrides.
            env.pop('SDL_VIDEO_DRIVER', None)
            env.pop('SDL_AUDIO_DRIVER', None)
            env.update(receipt['sdl_environment'])
        with log.open('wb') as stream:
            try:
                code = subprocess.run(command, cwd=source, stdout=stream,
                                      stderr=subprocess.STDOUT, check=False,
                                      env=env).returncode
            except OSError as exc:
                stream.write(str(exc).encode('utf-8', errors='replace'))
                code = 127
        receipt['steps'].append({'name': name, 'command': command, 'exit_code': code,
                                 'log': log.name})
        save()
        return code == 0

    save()
    build = str(output / 'build')
    try:
        for name, command in (
            ('cmake-version', ['cmake', '--version']),
            ('ctest-version', ['ctest', '--version']),
            ('python-version', [sys.executable, '--version']),
            ('configure', ['cmake', '-S', str(source), '-B', build,
                           '-DCMAKE_BUILD_TYPE=Debug', '-DBUILD_TESTING=ON',
                           '-DGAMEENGINE_BUILD_CLIENT=' + client_flag,
                           '-DGAMEENGINE_BUILD_GRAPHICS_TESTS=' + client_flag,
                           '-DGAMEENGINE_BUILD_CONTENT_TOOLS=ON', '-DPython3_EXECUTABLE=' + sys.executable]
                          + (['-G', 'Ninja', '-DSDL3_DIR=' + str(sdl_dir)] if client else [])),
            ('build', ['cmake', '--build', build, '--config', 'Debug', '--parallel', str(jobs)]),
            ('inventory', ['ctest', '--test-dir', build, '-C', 'Debug', *label_args,
                           '--show-only=json-v1']),
        ):
            if not run(name, command):
                raise ValueError(f'{name} failed; see its log')
        names = ctest_inventory_names(output / 'inventory.log')
        missing = sorted(required - names)
        receipt.update({('registered_all' if client else 'registered_headless'): len(names),
                        'missing_required': missing})
        save()
        if missing:
            raise ValueError('Required tests not registered: ' + ', '.join(missing))
        if not client:
            unexpected = sorted(CLIENT_REQUIRED_TESTS & names)
            if unexpected:
                raise ValueError('Client-only tests in headless inventory: ' + ', '.join(unexpected))
        junit = output / 'ctest.junit.xml'
        python_report = output / 'python-tests.json'
        results = [run('ctest', ['ctest', '--test-dir', build, '-C', 'Debug', *label_args,
                                 '--no-tests=error', '--output-on-failure', '--output-junit', str(junit),
                                 '--parallel', str(test_jobs)]),
                   run('python-tests', [sys.executable, '-c', PYTHON_DISCOVERY, str(python_report)]),
                   run('documentation', [sys.executable, 'tools/check_documentation.py'])]
        verify_source()
        receipt.update(ctest_evidence(junit, names))
        if python_report.is_file():
            receipt['python_tests'] = json.loads(python_report.read_text(encoding='utf-8'))
        elif results[1]:
            raise ValueError('Python discovery returned zero without execution evidence')
        receipt['status'] = 'commands_passed' if all(results) and not receipt['ctest_nonpassing'] else 'failed'
    except (OSError, ValueError, KeyError, ET.ParseError, subprocess.SubprocessError) as exc:
        receipt.update({'status': 'failed', 'error': str(exc)})
    finally:
        save()
    return receipt


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('commit')
    parser.add_argument('tree')
    parser.add_argument('--jobs', type=int, default=2, help='Build parallelism')
    parser.add_argument('--test-jobs', type=int, default=1,
                        help='CTest parallelism (default: 1; independent of build jobs)')
    parser.add_argument('--require-test', action='append', default=[], metavar='NAME',
                        help='Require an additional exact CTest name (repeatable)')
    parser.add_argument('--sdl-dir', type=Path,
                        help='Opt in to Ninja client acceptance with SDL dummy drivers; supply SDL3 config directory')
    args = parser.parse_args()
    try:
        result = review(args.source, args.output, args.commit, args.tree, args.jobs, args.require_test,
                        args.sdl_dir, test_jobs=args.test_jobs)
    except (OSError, ValueError, subprocess.SubprocessError) as exc:
        parser.exit(1, str(exc) + '\n')
    print(json.dumps(result, indent=2))
    return 0 if result['status'] == 'commands_passed' else 1


if __name__ == '__main__':
    sys.exit(main())
