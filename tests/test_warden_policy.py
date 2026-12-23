import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/continuous_story"))
import check_warden_receipt as checker


def fixture(route, target=None, purchased=24):
    lines = [f'continuous_route={route}']
    for i, stage in enumerate(checker.STAGES):
        if i == 8:
            if target is not None:
                lines.append(f'{checker.TARGET}={target}')
            lines.append(f'continuous_warden_sales=8 continuous_warden_prep_ticks=10 continuous_warden_tonics_purchased={purchased}')
        if i == 9:
            lines.extend(('warden_fight_phase_ticks=10', 'warden_damage_taken=30',
                          'warden_damage_dealt=100', 'warden_minimum_health=12',
                          'warden_food_used=2', 'warden_kills=1'))
        if i == 10:
            lines.append('continuous_heart_reward_contact=' + ('Mara' if route == 'Torren' else 'Brann'))
        lines.append(f'{stage}_ticks={100+i*10} world={97+i*10} hp=50 coins=5 free=18')
    return '\n'.join(lines + ['post_clock_warden_reload_pass=1', '{}'])


class WardenPolicyTests(unittest.TestCase):
    def test_historical_and_explicit_control(self):
        self.assertFalse(checker.check_log(fixture('Torren'), '0', 'Torren')['tonic_target_explicit'])
        self.assertTrue(checker.check_log(fixture('Torren', 32), '0', 'Torren')['tonic_target_explicit'])

    def test_bounded_targets(self):
        for target in range(33):
            with self.subTest(target=target):
                record = checker.check_log(fixture('Nessa', target, target), '0', 'Nessa', target)
                self.assertEqual(record['tonic_target'], target)
                with self.assertRaises(ValueError):
                    checker.check_log(fixture('Nessa', target, target + 1), '0', 'Nessa', target)
        for target in (-1, 33):
            with self.assertRaises(ValueError):
                checker.check_log(fixture('Torren', target), '0', 'Torren', target)

    def test_reject_missing_wrong_duplicate_or_misplaced_marker(self):
        good = fixture('Torren', 24)
        marker = f'{checker.TARGET}=24'
        for log in (fixture('Torren'), fixture('Torren', 28),
                    good.replace(marker, marker + '\n' + marker),
                    good.replace(marker + '\n', '') + '\n' + marker):
            with self.subTest(log=log), self.assertRaises(ValueError):
                checker.check_log(log, '0', 'Torren', 24)
        with self.assertRaises(ValueError):
            checker.check_log(good, '0', 'Torren')

    def test_cli_policy_and_mixed_records(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            def write(target):
                for route in ('Torren', 'Nessa'):
                    for attempt in (1, 2):
                        (root / f'{route}-{attempt}.log').write_text(fixture(route, target), encoding='utf-8')
                        (root / f'{route}-{attempt}.exit').write_text('0', encoding='utf-8')
            def invoke(*args):
                return subprocess.run([sys.executable, checker.__file__, str(root), *args],
                                      capture_output=True, text=True, timeout=15)
            write(24)
            result = invoke('--target-tonics', '24')
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(json.loads(result.stdout)['tonic_target'], 24)
            for args in ((), ('--target-tonics', '28'), ('--target-tonics', '33')):
                result = invoke(*args)
                self.assertNotEqual(result.returncode, 0)
                self.assertEqual(result.stdout, '')
            write(32)
            for attempt in (1, 2):
                (root / f'Nessa-{attempt}.log').write_text(fixture('Nessa'), encoding='utf-8')
            result = invoke()
            self.assertNotEqual(result.returncode, 0)
            self.assertEqual(result.stdout, '')


if __name__ == '__main__':
    unittest.main()
