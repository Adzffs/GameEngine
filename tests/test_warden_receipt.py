"""Synthetic continuous Warden receipt contract tests; no native execution."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

CHECKER = Path(__file__).resolve().parents[1] / 'tools/continuous_story/check_warden_receipt.py'
sys.path.insert(0, str(CHECKER.parent))
import check_warden_receipt as checker


def fixture(route):
    lines = [f'continuous_route={route}']
    for i, stage in enumerate(checker.STAGES):
        if i == 8:
            lines.append('continuous_warden_sales=8 continuous_warden_prep_ticks=10 continuous_warden_tonics_purchased=28')
        if i == 9:
            lines.extend(('warden_fight_phase_ticks=10', 'warden_damage_taken=30',
                          'warden_damage_dealt=100', 'warden_minimum_health=12',
                          'warden_food_used=2', 'warden_kills=1'))
        if i == 10:
            lines.append('continuous_heart_reward_contact=' + ('Mara' if route == 'Torren' else 'Brann'))
        lines.append(f'{stage}_ticks={100+i*10} world={97+i*10} hp=50 coins=5 free=18')
    return '\n'.join(lines + ['post_clock_warden_reload_pass=1', '{}'])


class WardenReceiptTests(unittest.TestCase):
    def test_routes(self):
        for route in ('Torren', 'Nessa'):
            result = checker.check_log(fixture(route), '0\n', route)
            self.assertEqual(len(result['stages']), 11)
            self.assertEqual(result['metrics']['warden_kills'], 1)

    def test_funding_policy_isolation(self):
        base = fixture('Torren')
        tagged = base.replace('continuous_warden_sales=8 continuous_warden_prep_ticks=10 continuous_warden_tonics_purchased=28',
                              'shield_funding_batch=1 pairs=1 gather_ticks=2 craft_ticks=3 sale_ticks=2\n'
                              'continuous_warden_funding=shields\ncontinuous_warden_target_tonics=32\n'
                              'continuous_warden_sales=1 continuous_warden_prep_ticks=10 continuous_warden_tonics_purchased=1')
        tagged = tagged.replace('warden_prepared_ticks=180 world=177 hp=50 coins=5',
                                'warden_prepared_ticks=180 world=177 hp=50 coins=9')
        checker.check_log(base, '0', 'Torren')
        checker.check_log(tagged, '0', 'Torren', funding='shields')
        for log, policy in ((base, 'shields'), (tagged, 'copper'),
                            (tagged.replace('=shields', '=unknown'), 'shields'),
                            (tagged.replace('=shields', '=shields\ncontinuous_warden_funding=shields'), 'shields')):
            with self.subTest(policy=policy, log=log), self.assertRaises(ValueError):
                checker.check_log(log, '0', 'Torren', funding=policy)

    def test_reject_invalid_records(self):
        base = fixture('Torren')
        for old, new in (('warden_kills=1', 'warden_kills=0'),
                         ('warden_kills=1', 'warden_kills=1\nwarden_kills=1'),
                         ('warden_damage_dealt=100', 'warden_damage_dealt=0'),
                         ('warden_minimum_health=12', 'warden_minimum_health=0'),
                         ('warden_fight_phase_ticks=10', 'warden_fight_phase_ticks=11'),
                         ('continuous_warden_prep_ticks=10', 'continuous_warden_prep_ticks=9'),
                         ('continuous_warden_tonics_purchased=28', 'continuous_warden_tonics_purchased=33'),
                         ('continuous_heart_reward_contact=Mara', 'continuous_heart_reward_contact=Brann'),
                         ('warden_defeated_ticks=190 world=187', 'warden_defeated_ticks=190 world=188'),
                         ('post_clock_warden_reload_pass=1', 'post_clock_reload_pass=1'),
                         ('post_clock_warden_reload_pass=1', 'warden_attempt_failed=1\npost_clock_warden_reload_pass=1'),
                         ('post_clock_warden_reload_pass=1', '')):
            with self.subTest(old=old, new=new), self.assertRaises(ValueError):
                checker.check_log(base.replace(old, new), '0', 'Torren')
        with self.assertRaises(ValueError):
            checker.check_log(base, '124', 'Torren')

    def test_cli_requires_four_consistent_successes(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / 'with spaces'
            root.mkdir()
            for route in ('Torren', 'Nessa'):
                for attempt in (1, 2):
                    (root / f'{route}-{attempt}.log').write_text(fixture(route), encoding='utf-8')
                    (root / f'{route}-{attempt}.exit').write_text('0', encoding='utf-8')
            def invoke():
                return subprocess.run([sys.executable, str(CHECKER), str(root)], cwd=temp,
                                      capture_output=True, text=True, timeout=15)
            result = invoke()
            self.assertEqual(result.returncode, 0, result.stderr)
            receipt = json.loads(result.stdout)
            self.assertIs(receipt['native_execution_performed_by_checker'], False)
            self.assertIs(receipt['human_pacing_measured'], False)
            path = root / 'Nessa-2.log'
            path.write_text(fixture('Nessa').replace('warden_food_used=2', 'warden_food_used=3'), encoding='utf-8')
            result = invoke()
            self.assertEqual(result.returncode, 1)
            self.assertEqual(result.stdout, '')
            self.assertIn('repeated records differ', result.stderr)
            path.unlink()
            result = invoke()
            self.assertEqual(result.returncode, 1)
            self.assertEqual(result.stdout, '')


if __name__ == '__main__':
    unittest.main()
