"""Check the four pinned continuous-story logs; no game execution or trust attestation."""
import argparse
import json
from pathlib import Path
import re
import sys
import unittest

STAGES = (
    'tutorial_completed', 'tracks_claimed', 'shield_claimed', 'fangs_accepted',
    'fangs_prepared', 'fangs_killed', 'heart_unlocked', 'heart_accepted',
)
MARKERS = ('continuous_route', *(stage + '_ticks' for stage in STAGES),
           'post_clock_reload_pass')
STAGE_LINE = re.compile(r'([a-z_]+)_ticks=(\d+) world=(\d+) hp=(\d+) coins=(\d+) free=(\d+)')


def check_log(log, status, route):
    if status.strip() != '0':
        raise ValueError(f'{route}: process did not exit zero: {status.strip()!r}')
    significant = [line for line in log.splitlines()
                   if any(line.lstrip().startswith(key) for key in MARKERS)]
    if len(significant) != len(MARKERS):
        raise ValueError(f'{route}: missing or repeated markers')
    if significant[0] != f'continuous_route={route}' or significant[-1] != 'post_clock_reload_pass=1':
        raise ValueError(f'{route}: wrong route or failed endpoint reload')
    rows = []
    for stage, line in zip(STAGES, significant[1:-1]):
        match = STAGE_LINE.fullmatch(line)
        if not match or match[1] != stage:
            raise ValueError(f'{route}: expected {stage}, got {line!r}')
        ticks, world, hp, coins, free = map(int, match.groups()[1:])
        if ticks <= 0 or hp <= 0 or free > 28:
            raise ValueError(f'{route}: invalid stage values at {stage}')
        if rows and (ticks <= rows[-1]['ticks'] or world - ticks != rows[0]['world'] - rows[0]['ticks']):
            raise ValueError(f'{route}: non-increasing ticks or changed clock offset at {stage}')
        rows.append(dict(stage=stage, ticks=ticks, world=world, hp=hp, coins=coins, free=free))
    return rows


def check_directory(root):
    routes = {}
    for route in ('Torren', 'Nessa'):
        attempts = []
        for attempt in (1, 2):
            stem = root / f'{route}-{attempt}'
            attempts.append(check_log(stem.with_suffix('.log').read_text(encoding='utf-8'),
                                      stem.with_suffix('.exit').read_text(encoding='utf-8'), route))
        if attempts[0] != attempts[1]:
            raise ValueError(f'{route}: repeated stage records differ')
        routes[route] = attempts[0]
    return {'log_checks_passed': True, 'routes': routes,
            'native_execution_performed_by_checker': False, 'human_pacing_measured': False}


class ReceiptTests(unittest.TestCase):
    def fixture(self, route='Torren'):
        return '\n'.join([f'continuous_route={route}', 'ordinary log', *(
            f'{stage}_ticks={100+i*10} world={97+i*10} hp=50 coins=5 free=18'
            for i, stage in enumerate(STAGES)), 'post_clock_reload_pass=1', '{}'])

    def test_valid_routes(self):
        for route in ('Torren', 'Nessa'):
            self.assertEqual(len(check_log(self.fixture(route), '0\n', route)), 8)

    def test_wrong_exit(self):
        for status in ('1', '124', '', '0\n1'):
            with self.subTest(status=status), self.assertRaises(ValueError):
                check_log(self.fixture(), status, 'Torren')

    def test_invalid_markers(self):
        base = self.fixture()
        variants = (
            base.replace('continuous_route=Torren', 'continuous_route=Nessa'),
            base.replace('post_clock_reload_pass=1', 'post_clock_reload_pass=0'),
            base.replace('post_clock_reload_pass=1', ''),
            base + '\npost_clock_reload_pass=1',
            base.replace('tracks_claimed_ticks', 'shield_claimed_ticks'),
            base.replace('tracks_claimed_ticks', ' tracks_claimed_ticks'),
            base.replace('world=107', 'world=108'),
            base.replace('tracks_claimed_ticks=110 world=107', 'tracks_claimed_ticks=100 world=97'),
            base.replace('hp=50', 'hp=0'),
            base.replace('free=18', 'free=29'),
        )
        for variant in variants:
            with self.subTest(variant=variant), self.assertRaises(ValueError):
                check_log(variant, '0', 'Torren')

    def test_directory(self):
        from tempfile import TemporaryDirectory
        with TemporaryDirectory() as directory:
            root = Path(directory)
            for route in ('Torren', 'Nessa'):
                for attempt in (1, 2):
                    (root / f'{route}-{attempt}.log').write_text(self.fixture(route), encoding='utf-8')
                    (root / f'{route}-{attempt}.exit').write_text('0', encoding='utf-8')
            self.assertTrue(check_directory(root)['log_checks_passed'])
            path = root / 'Nessa-2.log'
            path.write_text(self.fixture('Nessa').replace('coins=5', 'coins=6'), encoding='utf-8')
            with self.assertRaises(ValueError):
                check_directory(root)
            path.unlink()
            with self.assertRaises(OSError):
                check_directory(root)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', type=Path, nargs='?')
    parser.add_argument('--self-test', action='store_true')
    args = parser.parse_args()
    if args.self_test:
        if args.directory is not None:
            parser.error('--self-test does not take a directory')
        return 0 if unittest.main(argv=[sys.argv[0]], exit=False).result.wasSuccessful() else 1
    if args.directory is None:
        parser.error('an evidence directory is required')
    try:
        receipt = check_directory(args.directory)
    except (OSError, ValueError) as exc:
        print(f'continuous receipt rejected: {exc}', file=sys.stderr)
        return 1
    print(json.dumps(receipt, indent=2))
    return 0


if __name__ == '__main__':
    sys.exit(main())
