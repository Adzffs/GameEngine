"""Check matching serial client/headless receipt summaries; never grant release approval."""
import argparse
import json
from pathlib import Path
import re

from run_headless_review import REQUIRED_TESTS, CLIENT_REQUIRED_TESTS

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


def read_receipt(path):
    return json.loads(Path(path).read_text(encoding='utf-8'), object_pairs_hook=unique_object)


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
    return {'commit': commit, 'tree': tree, 'summary_checks_passed': not any(issues.values()),
            'issues': issues, 'release_approved': False,
            'scope': 'Receipt summary consistency only; inspect raw logs, Windows, gameplay and device evidence separately.'}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('client', type=Path)
    parser.add_argument('headless', type=Path)
    parser.add_argument('commit')
    parser.add_argument('tree')
    args = parser.parse_args()
    try:
        result = check_pair(read_receipt(args.client), read_receipt(args.headless), args.commit, args.tree)
    except (OSError, ValueError, RecursionError) as exc:
        parser.exit(1, f'Invalid receipt input: {exc}\n')
    print(json.dumps(result, indent=2))
    return 0 if result['summary_checks_passed'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
