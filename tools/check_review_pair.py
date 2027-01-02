"""Check matching serial client/headless receipt summaries; never grant release approval."""
import argparse
import json
from pathlib import Path
import re
import stat
import xml.etree.ElementTree as ET

from run_headless_review import REQUIRED_TESTS, CLIENT_REQUIRED_TESTS, ctest_evidence

# Also required by the consolidated acceptance handoff, even on a runner
# revision that has not yet incorporated these three into REQUIRED_TESTS.
STORY_TESTS = {'DialogueDefinitionTests', 'QuestWorldIntegrationTests',
               'QuestDialogueIntegrationTests'}
STEPS = {'cmake-version', 'ctest-version', 'python-version', 'configure',
         'build', 'inventory', 'ctest', 'python-tests', 'documentation'}
NONPASSING = {'skipped', 'failures', 'errors', 'expected_failures', 'unexpected_successes'}


def unique_object(pairs):
    obj = {}
    for key, value in pairs:
        if key in obj:
            raise ValueError(f'Duplicate receipt field: {key}')
        obj[key] = value
    return obj


def require_regular_file(path):
    path = Path(path)
    if not stat.S_ISREG(path.lstat().st_mode):
        raise ValueError(f'Nonregular evidence file: {path.name}')
    return path


def read_receipt(path):
    return json.loads(require_regular_file(path).read_text(encoding='utf-8'), object_pairs_hook=unique_object)


def check_receipt(receipt, commit, tree, *, client):
    errors = []
    def require(condition, message):
        if not condition:
            errors.append(message)

    def positive(value):
        return type(value) is int and value > 0

    if not isinstance(receipt, dict):
        return ['Receipt must be an object']
    require(receipt.get('commit') == commit and receipt.get('tree') == tree, 'Wrong source pin')
    scope = 'all registered tests; SDL dummy drivers' if client else 'headless only'
    require(receipt.get('scope') == scope, 'Wrong acceptance scope')
    require(type(receipt.get('test_jobs')) is int and receipt['test_jobs'] == 1, 'Tests not serial')
    require(receipt.get('status') == 'commands_passed' and not receipt.get('error'), 'Runner did not pass')
    if client:
        require(receipt.get('sdl_environment') == {'SDL_VIDEODRIVER': 'dummy', 'SDL_AUDIODRIVER': 'dummy'},
                'Missing dummy-driver configuration')
    else:
        require('sdl_environment' not in receipt and 'sdl_dir' not in receipt, 'Headless receipt includes SDL configuration')
    required = REQUIRED_TESTS | STORY_TESTS | (CLIENT_REQUIRED_TESTS if client else set())
    names = receipt.get('required_tests')
    require(isinstance(names, list) and all(isinstance(n, str) for n in names)
            and len(names) == len(set(names)) and required <= set(names), 'Missing or invalid mandatory test names')
    if not client and isinstance(names, list):
        require(not any(isinstance(name, str) and name in CLIENT_REQUIRED_TESTS for name in names),
                'Client-only mandatory tests in headless receipt')
    require(receipt.get('missing_required') == [], 'Missing required registrations')
    count = receipt.get('registered_all' if client else 'registered_headless')
    reported, passed = receipt.get('ctest_reported'), receipt.get('ctest_passed')
    require(all(positive(n) for n in (count, reported, passed)) and count == reported == passed
            and count >= len(required) and (not isinstance(names, list) or count >= len(names)),
            'CTest counts do not establish a complete pass')
    require(receipt.get('ctest_nonpassing') == [], 'Nonpassing CTest entries')
    steps = receipt.get('steps')
    if isinstance(steps, list) and all(isinstance(s, dict) and isinstance(s.get('name'), str) for s in steps):
        step_names = [s['name'] for s in steps]
        require(STEPS <= set(step_names) and len(step_names) == len(set(step_names)), 'Missing or duplicate command steps')
        require(all(type(s.get('exit_code')) is int and s['exit_code'] == 0 for s in steps), 'Nonpassing command step')
    else:
        errors.append('Invalid command steps')
    py = receipt.get('python_tests')
    if isinstance(py, dict):
        require(all(positive(py.get(k)) for k in ('discovered', 'run', 'successful'))
                and py['discovered'] == py['run'] == py['successful'] and py.get('all_discovered_passed') is True,
                'Incomplete Python discovery pass')
        require(all(type(py.get(k)) is int and py[k] == 0 for k in NONPASSING), 'Nonpassing Python entries')
        details = py.get('nonpassing_details')
        require(isinstance(details, dict) and all(details.get(k) == [] for k in NONPASSING), 'Missing or nonempty Python failure details')
    else:
        errors.append('Missing Python evidence')
    return errors


def check_pair(client, headless, commit, tree):
    if not all(isinstance(pin, str) and re.fullmatch(r'[0-9a-f]{40}', pin) for pin in (commit, tree)):
        raise ValueError('Supply independently reviewed full commit and tree pins')
    issues = {'client': check_receipt(client, commit, tree, client=True),
              'headless': check_receipt(headless, commit, tree, client=False)}
    if not any(issues.values()):
        client_count = client['python_tests']['discovered']
        headless_count = headless['python_tests']['discovered']
        if client_count != headless_count:
            issues['pair'] = [f'Python discovery counts differ: client={client_count}, headless={headless_count}']
    return {'commit': commit, 'tree': tree, 'summary_checks_passed': not any(issues.values()),
            'issues': issues, 'release_approved': False,
            'scope': 'Receipt summary consistency only; inspect raw logs, Windows, gameplay and device evidence separately.'}


def check_command_logs(folder, receipt):
    """Require the pinned runner's adjacent command logs, not merely exit codes."""
    errors = []
    for step in receipt['steps']:
        name = step['name']
        log = name + '.log'
        if name not in STEPS or step.get('log') != log:
            errors.append(f'Unexpected command log reference: {name}')
            continue
        path = folder / log
        if path.is_symlink() or not path.is_file():
            errors.append(f'Missing or nonregular command log: {log}')
    return errors


def check_passing_junit_totals(path, count):
    """CTest's suite totals must also describe a complete pass."""
    root = ET.parse(path).getroot()
    totals = {'tests': str(count), 'failures': '0', 'disabled': '0', 'skipped': '0'}
    if 'errors' in root.attrib:
        totals['errors'] = '0'
    for name, expected in totals.items():
        if root.get(name) != expected:
            raise ValueError(f'CTest JUnit suite total {name} differs from complete pass')


def check_artifacts(path, receipt, *, client):
    """Cross-check existing runner outputs; do not treat them as authenticated."""
    errors = []
    folder = Path(path).parent
    errors.extend(check_command_logs(folder, receipt))
    try:
        inventory = read_receipt(folder / 'inventory.log')
        tests = inventory['tests']
        if not isinstance(tests, list) or not all(
                isinstance(test, dict) and isinstance(test.get('name'), str) and test['name']
                for test in tests):
            raise ValueError('Invalid CTest inventory names')
        names = {test['name'] for test in tests}
        if len(names) != len(tests):
            raise ValueError('Duplicate CTest inventory names')
        count = receipt['registered_all' if client else 'registered_headless']
        if len(names) != count or not set(receipt['required_tests']) <= names:
            raise ValueError('Inventory does not establish all claimed registrations')
        junit = require_regular_file(folder / 'ctest.junit.xml')
        # Report the stricter paired-gate totals before the shared runner
        # can reject the same fields with a less specific diagnostic.
        check_passing_junit_totals(junit, count)
        evidence = ctest_evidence(junit, names)
        if any(evidence[key] != receipt[key] for key in evidence):
            raise ValueError('CTest JUnit outcomes differ from receipt')
    except (OSError, ValueError, TypeError, KeyError, RecursionError, ET.ParseError) as exc:
        errors.append(f'CTest artifacts: {exc}')
    try:
        python = read_receipt(folder / 'python-tests.json')
        # JSON serialization preserves the distinction between booleans and integers.
        if json.dumps(python, sort_keys=True) != json.dumps(receipt['python_tests'], sort_keys=True):
            raise ValueError('Python discovery report differs from receipt')
    except (OSError, ValueError, TypeError, KeyError, RecursionError) as exc:
        errors.append(f'Python artifact: {exc}')
    return errors


def headless_inventory_names(path, *, headless_only):
    tests = read_receipt(Path(path).parent / 'inventory.log')['tests']
    if not isinstance(tests, list):
        raise ValueError('Invalid inventory tests')
    selected = set()
    for test in tests:
        name = test['name']
        properties = test.get('properties', [])
        if not isinstance(properties, list) or not all(isinstance(p, dict) for p in properties):
            raise ValueError(f'Invalid CTest properties: {name}')
        labels = [p.get('value') for p in properties if p.get('name') == 'LABELS']
        if len(labels) > 1 or any(not isinstance(v, list) or
                                  not all(isinstance(label, str) for label in v) for v in labels):
            raise ValueError(f'Invalid CTest labels: {name}')
        if labels and 'headless' in labels[0]:
            selected.add(name)
        elif headless_only:
            raise ValueError(f'Non-headless test in headless inventory: {name}')
    return selected


def check_inventory_pair(client_path, headless_path):
    try:
        client = headless_inventory_names(client_path, headless_only=False)
        headless = headless_inventory_names(headless_path, headless_only=True)
        unexpected = sorted(CLIENT_REQUIRED_TESTS & (client | headless))
        if unexpected:
            return ['Client-only tests in headless inventory: ' + ', '.join(unexpected)]
        if client != headless:
            return [f'Headless registrations differ: client-only={sorted(client - headless)}, '
                    f'headless-only={sorted(headless - client)}']
    except (OSError, ValueError, TypeError, KeyError, AttributeError, RecursionError) as exc:
        return [f'Paired inventory: {exc}']
    return []


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('client', type=Path)
    parser.add_argument('headless', type=Path)
    parser.add_argument('commit')
    parser.add_argument('tree')
    parser.add_argument('--verify-artifacts', action='store_true',
                        help='Require adjacent command logs, inventory, JUnit and Python discovery files')
    args = parser.parse_args()
    try:
        client, headless = read_receipt(args.client), read_receipt(args.headless)
        result = check_pair(client, headless, args.commit, args.tree)
        if args.verify_artifacts:
            issues = {}
            if not result['summary_checks_passed']:
                issues['pair'] = ['Valid summaries required before artifact checks']
            elif args.client.parent.resolve() == args.headless.parent.resolve():
                issues['pair'] = ['Use distinct evidence directories']
            else:
                issues = {'client': check_artifacts(args.client, client, client=True),
                          'headless': check_artifacts(args.headless, headless, client=False)}
                if not any(issues.values()):
                    issues['pair'] = check_inventory_pair(args.client, args.headless)
            result['artifact_issues'] = issues
            result['artifact_checks_passed'] = not any(issues.values())
            result['scope'] = ('Receipt and adjacent command log presence/inventory/JUnit/Python consistency only; '
                               'inspect command logs, Windows, gameplay and device evidence separately.')
    except (OSError, ValueError, RecursionError) as exc:
        parser.exit(1, f'Invalid receipt input: {exc}\n')
    print(json.dumps(result, indent=2))
    return 0 if result['summary_checks_passed'] and result.get('artifact_checks_passed', True) else 1


if __name__ == '__main__':
    raise SystemExit(main())
