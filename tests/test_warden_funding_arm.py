"""Synthetic funding-policy runner checks, not native gameplay."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

TOOL = Path(__file__).resolve().parents[1] / 'tools/continuous_story'
sys.path.insert(0, str(TOOL))
import run_warden_arm as runner
import check_warden_receipt as checker


class FundingArmTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.binary = self.root / 'binary'
        self.world = self.root / 'world'
        self.binary.write_bytes(b'fake binary')
        self.world.write_bytes(b'fake world')
        self.evidence = self.root / 'evidence'

    def fake_process(self, policy, steel=lambda _: True):
        def run(command, *, cwd, env, stdout, **kwargs):
            route = 'Nessa' if env.get('EMBERVALE_NESSA') == '1' else 'Torren'
            shield = policy(cwd.name) == 'shields'
            lines = [f'continuous_route={route}']
            for i, stage in enumerate(checker.STAGES):
                if i == 8:
                    if shield:
                        lines.extend(('shield_funding_batch=1 pairs=1 gather_ticks=2 craft_ticks=3 sale_ticks=2',
                                      'continuous_warden_funding=shields'))
                    lines.extend(('continuous_warden_target_tonics=28',
                                  'continuous_warden_sales=1 continuous_warden_prep_ticks=10 continuous_warden_tonics_purchased=1'))
                if i == 9:
                    lines.extend(f'{k}={v}' for k, v in zip(checker.FIGHT, (10, 30, 100, 12, 2, 1)))
                    lines.append('continuous_warden_supplies=tonics_before:28 meat_before:3 tonics_after:27 meat_after:2')
                if i == 10:
                    if steel(cwd.name):
                        after = 5 if route == 'Nessa' else 3
                        lines.append(f'continuous_heart_steel=before_fight:0 before_claim:3 after_claim:{after} after_duplicate:{after}')
                    lines.append('continuous_heart_reward_contact=' + ('Mara' if route == 'Torren' else 'Brann'))
                coins = 9 if shield and i >= 8 else 5
                lines.append(f'{stage}_ticks={100+i*10} world={97+i*10} hp=50 coins={coins} free=18')
            lines.append('post_clock_warden_reload_pass=1')
            stdout.write(('\n'.join(lines) + '\n').encode('utf-8'))
            return subprocess.CompletedProcess(command, 0)
        return run

    def run_arm(self, funding=None):
        args = () if funding is None else (funding,)
        return runner.run_arm(self.binary, self.world, self.evidence, 28, 5, *args)

    def test_both_policies_record_matching_manifest_and_receipt(self):
        for policy in ('copper', 'shields'):
            with self.subTest(policy=policy):
                self.evidence = self.root / policy
                with patch.object(runner.subprocess, 'run', side_effect=self.fake_process(lambda _: policy)):
                    receipt = self.run_arm(None if policy == 'copper' else policy)
                manifest = json.loads((self.evidence / 'inputs.json').read_text())
                self.assertEqual(manifest['funding'], policy)
                self.assertEqual(receipt['funding'], policy)
                self.assertEqual(receipt['routes']['Torren']['steel_reward']['heart_reward_steel'], 0)
                self.assertEqual(receipt['routes']['Nessa']['steel_reward']['heart_reward_steel'], 2)
                batches = receipt['routes']['Torren']['shield_batches']
                if policy == 'shields':
                    self.assertEqual(batches['coins_earned'], 24)
                    self.assertEqual(batches['other_prep_ticks'], 3)
                else:
                    self.assertIsNone(batches)
                self.assertEqual(len(list(self.evidence.glob('*.exit'))), 4)

    def test_mismatched_and_mixed_funding_preserve_logs_without_receipt(self):
        for i, (expected, actual) in enumerate((('shields', lambda _: 'copper'),
                                                ('copper', lambda _: 'shields'),
                                                ('shields', lambda name: 'copper' if name == 'Nessa-2' else 'shields'))):
            with self.subTest(i=i):
                self.evidence = self.root / str(i)
                with patch.object(runner.subprocess, 'run', side_effect=self.fake_process(actual)):
                    with self.assertRaisesRegex(ValueError, 'funding policy mismatch'):
                        self.run_arm(expected)
                self.assertEqual(len(list(self.evidence.glob('*.log'))), 4)
                self.assertFalse((self.evidence / 'warden-receipt.json').exists())

    def test_new_arms_reject_missing_steel_but_keep_historical_logs_readable(self):
        for policy in ('copper', 'shields'):
            with self.subTest(policy=policy):
                self.evidence = self.root / policy
                with patch.object(runner.subprocess, 'run', side_effect=self.fake_process(lambda _: policy, lambda _: False)):
                    with self.assertRaisesRegex(ValueError, 'new arms require steel reward inventory'):
                        self.run_arm(policy)
                self.assertEqual(len(list(self.evidence.glob('*.log'))), 4)
                self.assertEqual(len(list(self.evidence.glob('*.exit'))), 4)
                self.assertFalse((self.evidence / 'warden-receipt.json').exists())
                historical = checker.check_directory(self.evidence, 28, policy)
                self.assertTrue(all('steel_reward' not in r for r in historical['routes'].values()))

    def test_new_arms_reject_mixed_steel_evidence(self):
        for i, steel in enumerate((lambda name: name != 'Nessa-2', lambda name: name.startswith('Torren'))):
            with self.subTest(i=i):
                self.evidence = self.root / str(i)
                with patch.object(runner.subprocess, 'run', side_effect=self.fake_process(lambda _: 'copper', steel)):
                    with self.assertRaisesRegex(ValueError, 'repeated records differ|mixed steel reward'):
                        self.run_arm('copper')
                self.assertEqual(len(list(self.evidence.glob('*.log'))), 4)
                self.assertFalse((self.evidence / 'warden-receipt.json').exists())

    def test_unknown_policy_refused_before_creating_evidence(self):
        with self.assertRaisesRegex(ValueError, 'invalid funding'):
            self.run_arm('unknown')
        self.assertFalse(self.evidence.exists())

    def test_cli_passes_selected_policy(self):
        argv = ['run_warden_arm.py', str(self.binary), str(self.world), str(self.evidence),
                '--target-tonics', '28', '--funding', 'shields']
        with patch.object(sys, 'argv', argv), patch.object(runner, 'run_arm') as run:
            self.assertEqual(runner.main(), 0)
        run.assert_called_once_with(self.binary, self.world, self.evidence, 28, 600, 'shields')


if __name__ == '__main__':
    unittest.main()
