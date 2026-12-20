"""Run the pinned River Crossing headless acceptance checks and retain evidence."""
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
            'unexpected_successes': len(result.unexpectedSuccesses)}
Path(sys.argv[1]).write_text(json.dumps(evidence, indent=2) + '\\n', encoding='utf-8')
if not result.successful:
    print('Python discovery produced no successful test methods', file=sys.stderr)
sys.exit(0 if result.wasSuccessful() and result.successful else 1)
"""


def git(source, *args):
    return subprocess.check_output(['git', '--no-replace-objects', '-C', str(source),
                                    *args], text=True).strip()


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
    return {'ctest_reported': len(cases), 'ctest_nonpassing': nonpassing,
            'ctest_passed': len(cases) - len(nonpassing)}


def review(source, output, commit, tree, jobs, additional_required=()):
    required = REQUIRED_TESTS | set(additional_required)
    source, output = source.resolve(), output.resolve()
    if not all(re.fullmatch(r'[0-9a-f]{40}', pin) for pin in (commit, tree)):
        raise ValueError('Supply full SHA-1 commit and tree pins')
    if jobs < 1:
        raise ValueError('Jobs must be positive')
    if output == source or source in output.parents:
        raise ValueError('Evidence directory must be outside the source checkout')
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
    receipt = {'commit': commit, 'tree': tree, 'scope': 'headless only',
               'required_tests': sorted(required), 'steps': [], 'status': 'incomplete'}

    def save():
        (output / 'receipt.json').write_text(json.dumps(receipt, indent=2) + '\n', encoding='utf-8')

    def run(name, command):
        log = output / (name + '.log')
        # Python process-level regressions use assert; never inherit optimization.
        env = {**os.environ, 'PYTHONDONTWRITEBYTECODE': '1'}
        env.pop('PYTHONOPTIMIZE', None)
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
                           '-DGAMEENGINE_BUILD_CLIENT=OFF', '-DGAMEENGINE_BUILD_GRAPHICS_TESTS=OFF',
                           '-DGAMEENGINE_BUILD_CONTENT_TOOLS=ON', '-DPython3_EXECUTABLE=' + sys.executable]),
            ('build', ['cmake', '--build', build, '--config', 'Debug', '--parallel', str(jobs)]),
            ('inventory', ['ctest', '--test-dir', build, '-C', 'Debug', '-L', 'headless',
                           '--show-only=json-v1']),
        ):
            if not run(name, command):
                raise ValueError(f'{name} failed; see its log')
        inventory = json.loads((output / 'inventory.log').read_text(encoding='utf-8'))
        names = {test['name'] for test in inventory['tests']}
        if len(names) != len(inventory['tests']):
            raise ValueError('Duplicate names in CTest inventory')
        missing = sorted(required - names)
        receipt.update({'registered_headless': len(names), 'missing_required': missing})
        save()
        if missing:
            raise ValueError('Required headless tests not registered: ' + ', '.join(missing))
        junit = output / 'ctest.junit.xml'
        python_report = output / 'python-tests.json'
        results = [run('ctest', ['ctest', '--test-dir', build, '-C', 'Debug', '-L', 'headless',
                                 '--no-tests=error', '--output-on-failure', '--output-junit', str(junit)]),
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
    parser.add_argument('--jobs', type=int, default=2)
    parser.add_argument('--require-test', action='append', default=[], metavar='NAME',
                        help='Require an additional exact headless CTest name (repeatable)')
    args = parser.parse_args()
    try:
        result = review(args.source, args.output, args.commit, args.tree, args.jobs, args.require_test)
    except (OSError, ValueError, subprocess.SubprocessError) as exc:
        parser.exit(1, str(exc) + '\n')
    print(json.dumps(result, indent=2))
    return 0 if result['status'] == 'commands_passed' else 1


if __name__ == '__main__':
    sys.exit(main())
