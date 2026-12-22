import json
import os
import subprocess
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

TOOL = Path(__file__).resolve().parents[1] / 'tools/continuous_story'
sys.path.insert(0, str(TOOL))
import run_warden_arm as runner


@unittest.skipUnless(os.name == 'posix', 'Linux diagnostic runner')
class WardenArmTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix='warden test ')
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.world = self.root / 'world.json'
        self.world.write_text('{}', encoding='utf-8')
        self.binary = self.root / 'fake replay'
        self.evidence = self.root / 'evidence'

    def fake(self, target=24, fail_route=False, delay=False, supplies=True, mutate_world=False):
        self.binary.write_text(f'#!{sys.executable}\n' + f'''
import os, sys, time
from pathlib import Path
sys.path.insert(0, {str(TOOL)!r})
import check_warden_receipt as c
route = 'Nessa' if os.environ.get('EMBERVALE_NESSA') == '1' else 'Torren'
if sys.argv[1:] != ['--replay-starter-short-journey', '--world', {str(self.world)!r}]: sys.exit(91)
if not Path.cwd().name.startswith(route + '-'): sys.exit(92)
print('continuous_route=' + route, flush=True)
if {delay!r}: time.sleep(10)
if {mutate_world!r}: Path(sys.argv[-1]).write_text('changed', encoding='utf-8')
for i, stage in enumerate(c.STAGES):
    if i == 8:
        if {target!r} is not None: print('continuous_warden_target_tonics=' + str({target!r}))
        print('continuous_warden_sales=1 continuous_warden_prep_ticks=10 continuous_warden_tonics_purchased=1')
    if i == 9:
        for k, v in zip(c.FIGHT, [10, 30, 100, 12, 2, 1]): print(f'{{k}}={{v}}')
        if {supplies!r}: print(f'continuous_warden_supplies=tonics_before:{{{target!r} or 32}} meat_before:3 tonics_after:{{({target!r} or 32) - 1}} meat_after:2')
    if i == 10: print('continuous_heart_reward_contact=' + ('Mara' if route == 'Torren' else 'Brann'))
    print(f'{{stage}}_ticks={{100+i*10}} world={{97+i*10}} hp=50 coins=5 free=18')
print('post_clock_warden_reload_pass=1')
if {fail_route!r} and route == 'Nessa': sys.exit(3)
''', encoding='utf-8')
        self.binary.chmod(0o700)

    def run_arm(self, target=24, timeout=5):
        return runner.run_arm(self.binary, self.world, self.evidence, target, timeout)

    def test_success_and_no_overwrite(self):
        self.fake()
        with patch.dict(os.environ, {'EMBERVALE_NESSA': '1'}):
            self.assertTrue(self.run_arm()['log_checks_passed'])
        manifest = json.loads((self.evidence / 'inputs.json').read_text())
        self.assertEqual(manifest['sha256'][str(self.binary)], runner.digest(self.binary))
        self.assertEqual(len(list(self.evidence.glob('*.exit'))), 4)
        saved = (self.evidence / 'warden-receipt.json').read_bytes()
        with self.assertRaises(FileExistsError):
            self.run_arm()
        self.assertEqual((self.evidence / 'warden-receipt.json').read_bytes(), saved)

    def test_wrong_or_historical_target(self):
        self.fake(target=28)
        with self.assertRaises(ValueError):
            self.run_arm()
        self.assertFalse((self.evidence / 'warden-receipt.json').exists())
        self.evidence = self.root / 'historical'
        self.fake(target=None)
        with self.assertRaisesRegex(ValueError, 'explicit target'):
            self.run_arm(target=32)
        self.assertFalse((self.evidence / 'warden-receipt.json').exists())

    def test_failure_keeps_all_four_attempts(self):
        self.fake(fail_route=True)
        with self.assertRaises(ValueError):
            self.run_arm()
        self.assertEqual(sorted(p.read_text().strip() for p in self.evidence.glob('*.exit')), ['0', '0', '3', '3'])
        self.assertFalse((self.evidence / 'warden-receipt.json').exists())

    def test_new_arm_requires_inventory_evidence(self):
        self.fake(supplies=False)
        with self.assertRaisesRegex(ValueError, 'supply inventory'):
            self.run_arm()
        self.assertEqual(len(list(self.evidence.glob('*.exit'))), 4)
        self.assertFalse((self.evidence / 'warden-receipt.json').exists())

    def test_world_mutation_rejects_successful_logs(self):
        self.fake(mutate_world=True)
        with self.assertRaisesRegex(ValueError, 'changed during arm'):
            self.run_arm()
        self.assertEqual([p.read_text().strip() for p in self.evidence.glob('*.exit')], ['0'] * 4)
        self.assertFalse((self.evidence / 'warden-receipt.json').exists())

    def test_launch_failure_preserves_all_attempts(self):
        self.fake()
        self.binary.chmod(0o600)
        with self.assertRaises(ValueError):
            self.run_arm()
        self.assertEqual([p.read_text().strip() for p in self.evidence.glob('*.exit')], ['127'] * 4)
        self.assertEqual(len(list(self.evidence.glob('*.log'))), 4)
        for log in self.evidence.glob('*.log'):
            self.assertIn('runner_launch_error=', log.read_text())
        self.assertFalse((self.evidence / 'warden-receipt.json').exists())

    def test_real_timeout_keeps_all_attempts(self):
        self.fake(delay=True)
        with self.assertRaises(ValueError):
            self.run_arm(timeout=1)
        self.assertEqual(len(list(self.evidence.glob('*.log'))), 4)
        for log in self.evidence.glob('*.log'):
            self.assertIn('runner_timeout=1', log.read_text())
        self.assertEqual([p.read_text().strip() for p in self.evidence.glob('*.exit')], ['124'] * 4)
        self.assertFalse((self.evidence / 'warden-receipt.json').exists())

    def test_timeout_preserves_partial_output(self):
        self.fake()

        def timed_out(command, *, cwd, stdout, timeout, **kwargs):
            stdout.write(f'partial {cwd.name}\n'.encode('utf-8'))
            raise subprocess.TimeoutExpired(command, timeout)

        with patch.object(runner.subprocess, 'run', side_effect=timed_out) as run:
            with self.assertRaises(ValueError):
                self.run_arm(timeout=1)
        self.assertEqual(run.call_count, 4)
        for name in ('Torren-1', 'Nessa-1', 'Torren-2', 'Nessa-2'):
            self.assertEqual((self.evidence / f'{name}.log').read_text(),
                             f'partial {name}\n\nrunner_timeout=1\n')
            self.assertEqual((self.evidence / f'{name}.exit').read_text(), '124\n')
        self.assertFalse((self.evidence / 'warden-receipt.json').exists())


if __name__ == '__main__':
    unittest.main()
