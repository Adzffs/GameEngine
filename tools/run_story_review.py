"""Build a pinned Linux core and run the opt-in authored story probe in isolation."""
import argparse
import json
from pathlib import Path
import re
import subprocess
import sys
import time

from run_headless_review import git, reject_git_overrides
from story_review_metrics import collect_metrics, prefix_errors
from story_review_process import run_logged

CORE = '791702e2e71b17a9a201ff93709fe589f7241ff7'
TREE = 'dec427972ced18e8d304850118311054f8cbc08c'
PROBE = 'cce9d3047999aba798b66e0b2eb3d394803aba77'
BLOB = '9a67aedf3b0ffc22de750162205e6bbe8bf45e77'
PROBE_PATH = 'tests/StoryOpeningReplayProbe.cpp'
MODES = {'opening': [], 'fangs': ['--fangs'], 'heart': ['--heart']}


def marker_errors(mode, output):
    if mode not in MODES:
        return ['unknown replay mode']
    lines = output.splitlines()
    expected = []
    for contact in ('Torren', 'Nessa'):
        expected.append('reward_contact=' + contact)
        if mode != 'opening':
            expected.extend(('fangs_kills=3', 'heart_accepted_at_zero=1'))
        if mode == 'heart':
            expected.extend(('warden_kills=1', 'heart_reward_contact=Mara',
                             'heart_completed_after_reload=1', 'heart_reward_contact=Brann',
                             'heart_completed_after_reload=1'))
    keys = ('reward_contact=', 'fangs_kills=', 'heart_accepted_at_zero=',
            'warden_kills=', 'heart_reward_contact=', 'heart_completed_after_reload=')
    actual = [line for line in lines if line.startswith(keys)]
    errors = []
    if actual != expected:
        errors.append(f'route markers out of sequence or invalid: expected {expected!r}, got {actual!r}')
    summaries = [line for line in lines if line.startswith('checks_passed=')]
    if len(summaries) != 1 or not lines or lines[-1] != summaries[0] or not re.fullmatch(
            r'checks_passed=[1-9][0-9]*', summaries[0]):
        errors.append('missing, repeated or invalid terminal checks_passed')
    if any(line.startswith(('warden_attempt_failed=', 'story opening probe failed:')) for line in lines):
        errors.append('explicit failure marker')
    return errors


def verify_source(source):
    reject_git_overrides(source)
    if Path(git(source, 'rev-parse', '--show-toplevel')).resolve() != source:
        raise ValueError('Source must be the repository root')
    if git(source, 'replace', '--list') or Path(git(source, 'rev-parse', '--path-format=absolute', '--git-path', 'info/grafts')).exists():
        raise ValueError('Replacement refs or grafts are not permitted')
    if git(source, 'rev-parse', 'HEAD') != CORE or git(source, 'rev-parse', 'HEAD^{tree}') != TREE:
        raise ValueError('Wrong core commit or tree')
    if git(source, 'ls-files', '--others', '-z') or git(source, 'status', '--porcelain', '--untracked-files=all'):
        raise ValueError('Source checkout is not clean')
    if any(entry and not entry.startswith('H ') for entry in git(source, 'ls-files', '-v', '-z').split('\0')):
        raise ValueError('Nonstandard index flags')
    if git(source, 'rev-parse', PROBE + ':' + PROBE_PATH) != BLOB:
        raise ValueError('Wrong probe blob')


def review(source, output, jobs, timeout, build_timeout=1800):
    source, output = source.resolve(), output.resolve()
    if output == source or source in output.parents or jobs < 1 or timeout < 1 or build_timeout < 1:
        raise ValueError('Use external evidence directory and positive jobs/timeout')
    verify_source(source)
    output.mkdir(parents=True, exist_ok=False)
    receipt = {'core': CORE, 'tree': TREE, 'probe_commit': PROBE, 'probe_blob': BLOB,
               'scope': 'Linux story-only; tutorial skipped', 'steps': [], 'status': 'incomplete',
               'replay_timeout_seconds': timeout, 'build_timeout_seconds': build_timeout}

    def save():
        (output / 'story-receipt.json').write_text(json.dumps(receipt, indent=2) + '\n', encoding='utf-8')

    def run(name, command, limit):
        log = output / (name + '.log')
        start = time.monotonic()
        with log.open('xb') as stream:
            code, outcome = run_logged(command, output, stream, limit)
        step = {'name': name, 'command': command, 'exit_code': code, 'log': log.name,
                'outcome': outcome, 'timeout_seconds': limit,
                'seconds': round(time.monotonic() - start, 3)}
        receipt['steps'].append(step)
        save()
        return step

    save()
    try:
        probe = output / 'StoryOpeningReplayProbe.cpp'
        probe.write_bytes(subprocess.check_output(['git', '--no-replace-objects', '-C', str(source),
                                                  'show', PROBE + ':' + PROBE_PATH]))
        if git(source, 'hash-object', '--no-filters', str(probe)) != BLOB:
            raise ValueError('Exported probe hash mismatch')
        build = output / 'build'
        executable = output / 'story-opening-probe'
        for name, cmd in (
            ('compiler-version', ['c++', '--version']),
            ('cmake-version', ['cmake', '--version']),
            ('configure', ['cmake', '-S', str(source), '-B', str(build), '-DCMAKE_BUILD_TYPE=Debug',
                           '-DGAMEENGINE_BUILD_CLIENT=OFF', '-DGAMEENGINE_BUILD_GRAPHICS_TESTS=OFF',
                           '-DBUILD_TESTING=OFF']),
            ('build-core', ['cmake', '--build', str(build), '--target', 'GameEngineCore', '--parallel', str(jobs)]),
            ('compile-probe', ['c++', '-std=c++20', '-I' + str(source / 'src'), str(probe),
                               str(build / 'libGameEngineCore.a'), '-lz', '-o', str(executable)]),
        ):
            if run(name, cmd, build_timeout)['exit_code'] != 0:
                raise ValueError(name + ' failed; see log')
        world = source / 'content/worlds/river-crossing.blockout.json'
        passed = True
        for mode, flags in MODES.items():
            step = run(mode, [str(executable), str(world), str(output / (mode + '-saves')), *flags], timeout)
            log_text = (output / step['log']).read_text(encoding='utf-8', errors='replace')
            step['marker_errors'] = marker_errors(mode, log_text)
            step['metrics'], step['metric_errors'] = collect_metrics(mode, log_text)
            passed = (passed and step['exit_code'] == 0
                      and not step['marker_errors'] and not step['metric_errors'])
            save()
        receipt['prefix_errors'] = prefix_errors(receipt['steps'])
        verify_source(source)
        receipt['status'] = 'commands_passed' if passed and not receipt['prefix_errors'] else 'failed'
    except (OSError, ValueError, subprocess.SubprocessError) as exc:
        receipt.update(status='failed', error=str(exc))
    finally:
        save()
    return receipt


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--jobs', type=int, default=2)
    parser.add_argument('--timeout', type=int, default=600, help='seconds per replay mode')
    parser.add_argument('--build-timeout', type=int, default=1800,
                        help='seconds per build/setup command')
    args = parser.parse_args()
    try:
        result = review(args.source, args.output, args.jobs, args.timeout, args.build_timeout)
    except (OSError, ValueError, subprocess.SubprocessError) as exc:
        parser.exit(1, str(exc) + '\n')
    print(json.dumps(result, indent=2))
    return 0 if result['status'] == 'commands_passed' else 1


if __name__ == '__main__':
    sys.exit(main())
