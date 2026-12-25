"""Synthetic receipt comparison checks, not native gameplay."""
import copy
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/continuous_story'))
import compare_warden_funding as comparison


class FundingComparisonTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.arms = {}
        for i, policy in enumerate(('copper', 'shields')):
            root = self.root / policy
            root.mkdir()
            binary, world = f'/bin/{policy}', f'/{policy}/world'
            manifest = dict(funding=policy, target_tonics=28, timeout_seconds=600,
                            command=[binary, '--replay-starter-short-journey', '--world', world],
                            sha256={binary: str(i+1)*64, world: 'a'*64})
            (root / 'inputs.json').write_text(json.dumps(manifest), encoding='utf-8')
            record = dict(stages={stage: dict(ticks=100+j*10, hp=50, coins=5, world=100+j*10, free=18)
                                  for j, stage in enumerate(comparison.STAGES)},
                          metrics=dict(continuous_warden_prep_ticks=10, continuous_warden_sales=1,
                                       continuous_warden_tonics_purchased=1, warden_fight_phase_ticks=10,
                                       warden_minimum_health=12, warden_damage_taken=30,
                                       warden_damage_dealt=100, warden_food_used=2),
                          supplies=dict(tonics_before=28, meat_before=3, tonics_after=27, meat_after=2),
                          tonic_target_explicit=True, shield_batches=None if i == 0 else {'pairs': 1})
            record['stages']['warden_prepared']['coins'] = 1
            if i:
                record['metrics']['continuous_warden_prep_ticks'] = 8
                for stage in comparison.STAGES[8:]:
                    record['stages'][stage]['ticks'] -= 2
                    record['stages'][stage]['world'] -= 2
                record['stages']['warden_prepared']['coins'] = 9
            self.arms[policy] = dict(funding=policy, tonic_target=28,
                                     routes={r: copy.deepcopy(record) for r in ('Torren', 'Nessa')})
            self.arms[policy]['routes']['Torren']['stages']['heart_claimed']['coins'] += 75
            self.save(policy)
        mock = patch.object(comparison, 'check_directory', side_effect=lambda root, target, funding: self.arms[funding])
        self.addCleanup(mock.stop)
        self.checker = mock.start()

    def save(self, policy):
        (self.root / policy / 'warden-receipt.json').write_text(json.dumps(self.arms[policy]), encoding='utf-8')

    def manifest_change(self, fn):
        path = self.root / 'shields' / 'inputs.json'
        manifest = json.loads(path.read_text(encoding='utf-8'))
        fn(manifest)
        path.write_text(json.dumps(manifest), encoding='utf-8')

    def compare(self):
        return comparison.compare(self.root / 'copper', self.root / 'shields')

    def test_matched_arms_report_signed_deltas_without_approval(self):
        result = self.compare()
        self.assertEqual(self.checker.call_count, 2)
        for route in result['routes'].values():
            self.assertEqual(route['shields_minus_copper']['preparation_ticks'], -2)
            self.assertEqual(route['shields_minus_copper']['total_ticks'], -2)
            self.assertEqual(route['shields_minus_copper']['prepared_coins'], 8)
            self.assertEqual(route['funding_budget']['copper']['copper_ore_sold_inferred'], 8)
            self.assertEqual(route['funding_budget']['shields']['coins_earned'], 24)
        self.assertFalse(result['balance_approved'])
        self.assertFalse(result['build_provenance_verified'])
        self.assertFalse(result['native_execution_performed_by_comparator'])

    def test_impossible_copper_budget(self):
        self.arms['copper']['routes']['Torren']['stages']['warden_prepared']['coins'] = 5
        self.save('copper')
        with self.assertRaisesRegex(ValueError, 'sale budget'):
            self.compare()

    def test_impossible_visit_count(self):
        self.arms['copper']['routes']['Torren']['metrics']['continuous_warden_sales'] = 0
        self.save('copper')
        with self.assertRaisesRegex(ValueError, 'visit count'):
            self.compare()

    def test_shield_pair_count(self):
        self.arms['shields']['routes']['Torren']['shield_batches']['pairs'] = 2
        self.save('shields')
        with self.assertRaisesRegex(ValueError, 'pair count'):
            self.compare()

    def test_matched_overpurchase(self):
        for policy in ('copper', 'shields'):
            self.arms[policy]['routes']['Torren']['supplies']['tonics_before'] = 29
            self.save(policy)
        with self.assertRaisesRegex(ValueError, 'purchase budget'):
            self.compare()

    def test_already_funded(self):
        for policy in ('copper', 'shields'):
            for record in self.arms[policy]['routes'].values():
                record['stages']['heart_accepted']['coins'] = 25
                record['stages']['warden_prepared']['coins'] = 5
                record['metrics']['continuous_warden_sales'] = 0
                if policy == 'shields':
                    record['shield_batches']['pairs'] = 0
            self.save(policy)
        result = self.compare()
        for route in result['routes'].values():
            self.assertEqual(route['funding_budget']['copper']['coins_earned'], 0)
            self.assertEqual(route['funding_budget']['shields']['shield_pairs'], 0)

    def test_world_mismatch(self):
        self.manifest_change(lambda m: m['sha256'].update({'/shields/world': 'b'*64}))
        with self.assertRaisesRegex(ValueError, 'arms differ'):
            self.compare()

    def test_timeout_mismatch(self):
        self.manifest_change(lambda m: m.update(timeout_seconds=500))
        with self.assertRaisesRegex(ValueError, 'arms differ'):
            self.compare()

    def test_same_binary(self):
        self.manifest_change(lambda m: m['sha256'].update({'/bin/shields': '1'*64}))
        with self.assertRaisesRegex(ValueError, 'distinct instrumented'):
            self.compare()

    def test_invalid_command(self):
        self.manifest_change(lambda m: m['command'].append('--extra'))
        with self.assertRaisesRegex(ValueError, 'invalid manifest command'):
            self.compare()

    def test_invalid_hash(self):
        self.manifest_change(lambda m: m['sha256'].update({'/shields/world': 'not a hash'}))
        with self.assertRaisesRegex(ValueError, 'invalid manifest hashes'):
            self.compare()

    def test_changed_saved_receipt(self):
        self.arms['shields']['routes']['Nessa']['stages']['heart_claimed']['coins'] += 1
        with self.assertRaisesRegex(ValueError, 'saved receipt differs'):
            self.compare()

    def test_changed_pre_funding_checkpoint(self):
        self.arms['shields']['routes']['Nessa']['stages']['heart_accepted']['hp'] -= 1
        self.save('shields')
        with self.assertRaisesRegex(ValueError, 'pre-funding checkpoints differ'):
            self.compare()

    def test_unequal_healing_supplies(self):
        self.arms['shields']['routes']['Torren']['supplies']['tonics_before'] += 1
        self.save('shields')
        with self.assertRaisesRegex(ValueError, 'starting healing supplies differ'):
            self.compare()

    def test_missing_healing_evidence(self):
        self.arms['shields']['routes']['Torren']['supplies'] = None
        self.save('shields')
        with self.assertRaisesRegex(ValueError, 'healing evidence required'):
            self.compare()

    def test_failed_raw_log_check_propagates(self):
        self.checker.side_effect = ValueError('nonzero process exit')
        with self.assertRaisesRegex(ValueError, 'nonzero process exit'):
            self.compare()


if __name__ == '__main__':
    unittest.main()
