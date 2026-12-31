"""Exercise the matched comparator through all eight synthetic raw receipts."""
import json
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/continuous_story'))
import compare_warden_funding as comparison
from check_warden_receipt import check_directory


def fixture(route, policy, reward=None):
    lines = [f'continuous_route={route}']
    shield = policy == 'shields'
    prepared = 9 if shield else 1
    defeated = prepared + (7 if shield else 3)
    expected = 75 if route == 'Torren' else 0
    for i, stage in enumerate(comparison.STAGES):
        coins = 5
        if i == 8:
            if shield:
                lines.extend(('shield_funding_batch=1 pairs=1 gather_ticks=2 craft_ticks=3 sale_ticks=2',
                              'continuous_warden_funding=shields'))
            lines.extend(('continuous_warden_target_tonics=28',
                          'continuous_warden_sales=1 continuous_warden_prep_ticks=10 continuous_warden_tonics_purchased=1'))
            coins = prepared
        if i == 9:
            lines.extend(('warden_fight_phase_ticks=10', 'warden_damage_taken=30',
                          'warden_damage_dealt=100', 'warden_minimum_health=12',
                          'warden_food_used=2', 'warden_kills=1',
                          'continuous_warden_supplies=tonics_before:28 meat_before:3 tonics_after:27 meat_after:2'))
            coins = defeated
        if i == 10:
            lines.append('continuous_heart_reward_contact=' + ('Mara' if route == 'Torren' else 'Brann'))
            coins = defeated + (expected if reward is None else reward)
        lines.append(f'{stage}_ticks={100+i*10} world={97+i*10} hp=50 coins={coins} free=18')
    return '\n'.join(lines + ['post_clock_warden_reload_pass=1', ''])


class RawFundingComparisonTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        for i, policy in enumerate(('copper', 'shields')):
            arm = self.root / policy
            arm.mkdir()
            binary, world = f'/bin/{policy}', '/maps/river-crossing'
            manifest = dict(funding=policy, target_tonics=28, timeout_seconds=600,
                            command=[binary, '--replay-starter-short-journey', '--world', world],
                            sha256={binary: str(i+1)*64, world: 'a'*64})
            (arm / 'inputs.json').write_text(json.dumps(manifest), encoding='utf-8')
            for route in ('Torren', 'Nessa'):
                for attempt in (1, 2):
                    (arm / f'{route}-{attempt}.exit').write_text('0\n', encoding='utf-8')
                self.write_route(policy, route)
            self.refresh_receipt(policy)

    def write_route(self, policy, route, reward=None):
        for attempt in (1, 2):
            path = self.root / policy / f'{route}-{attempt}.log'
            path.write_text(fixture(route, policy, reward), encoding='utf-8')

    def refresh_receipt(self, policy):
        arm = self.root / policy
        receipt = check_directory(arm, 28, policy)
        (arm / 'warden-receipt.json').write_text(json.dumps(receipt), encoding='utf-8')

    def compare(self):
        return comparison.compare(self.root / 'copper', self.root / 'shields')

    def test_valid_raw_arms_separate_fight_and_quest_coins(self):
        result = self.compare()
        for route, metrics in result['routes'].items():
            reward = 75 if route == 'Torren' else 0
            self.assertEqual(metrics['copper']['heart_reward_coins'], reward)
            self.assertEqual(metrics['shields']['heart_reward_coins'], reward)
            self.assertEqual(metrics['copper']['fight_coin_delta'], 3)
            self.assertEqual(metrics['shields']['fight_coin_delta'], 7)
            self.assertEqual(metrics['shields_minus_copper']['fight_coin_delta'], 4)
            self.assertEqual(metrics['shields_minus_copper']['heart_reward_coins'], 0)
        self.assertFalse(result['steel_inventory_evidence_present'])
        self.assertFalse(result['native_execution_performed_by_comparator'])
        self.assertFalse(result['balance_approved'])

    def test_phase_capacity_and_healing_deltas(self):
        for attempt in (1, 2):
            path = self.root / 'shields' / f'Torren-{attempt}.log'
            log = path.read_text(encoding='utf-8')
            log = log.replace('warden_prepared_ticks=180 world=177 hp=50 coins=9 free=18',
                              'warden_prepared_ticks=180 world=177 hp=50 coins=9 free=12')
            log = log.replace('warden_defeated_ticks=190 world=187 hp=50 coins=16 free=18',
                              'warden_defeated_ticks=190 world=187 hp=31 coins=16 free=16')
            log = log.replace('heart_claimed_ticks=200 world=197 hp=50 coins=91 free=18',
                              'heart_claimed_ticks=203 world=200 hp=35 coins=91 free=15')
            log = log.replace('tonics_after:27 meat_after:2', 'tonics_after:26 meat_after:3')
            path.write_text(log, encoding='utf-8')
        self.refresh_receipt('shields')
        result = self.compare()['routes']['Torren']
        for arm in ('copper', 'shields'):
            m = result[arm]
            self.assertEqual(m['pre_funding_ticks'] + m['preparation_ticks'] +
                             m['fight_ticks'] + m['heart_claim_ticks'], m['total_ticks'])
            self.assertEqual(m['tonics_used'] + m['meat_used'], m['food_used'])
        delta = result['shields_minus_copper']
        expected = dict(pre_funding_ticks=0, heart_claim_ticks=3,
                        heart_accepted_free_slots=0, prepared_free_slots=-6,
                        defeated_free_slots=-2, claimed_free_slots=-3,
                        defeated_health=-19, claimed_health=-15,
                        tonics_used=1, meat_used=-1)
        for key, value in expected.items():
            with self.subTest(metric=key):
                self.assertEqual(delta[key], value)

    def test_missing_mara_reward_in_both_repeats_is_rejected(self):
        self.write_route('copper', 'Torren', 0)
        self.refresh_receipt('copper')
        with self.assertRaisesRegex(ValueError, 'Torren.*Heart coin reward'):
            self.compare()

    def test_duplicate_mara_reward_in_both_repeats_is_rejected(self):
        self.write_route('shields', 'Torren', 150)
        self.refresh_receipt('shields')
        with self.assertRaisesRegex(ValueError, 'Torren.*Heart coin reward'):
            self.compare()

    def test_brann_coin_reward_in_both_repeats_is_rejected(self):
        self.write_route('shields', 'Nessa', 75)
        self.refresh_receipt('shields')
        with self.assertRaisesRegex(ValueError, 'Nessa.*Heart coin reward'):
            self.compare()

    def test_matching_wrong_rewards_across_both_arms_are_rejected(self):
        for policy in ('copper', 'shields'):
            self.write_route(policy, 'Torren', 1)
            self.refresh_receipt(policy)
        with self.assertRaisesRegex(ValueError, 'Torren.*Heart coin reward'):
            self.compare()

    def add_steel(self, policy, route, marker):
        for attempt in (1, 2):
            path = self.root / policy / f'{route}-{attempt}.log'
            log = path.read_text(encoding='utf-8')
            path.write_text(log.replace('continuous_heart_reward_contact=',
                                        marker + '\ncontinuous_heart_reward_contact='), encoding='utf-8')

    def test_new_steel_reward_evidence_for_both_arms(self):
        for policy in ('copper', 'shields'):
            for route in ('Torren', 'Nessa'):
                end = 5 if route == 'Nessa' else 3
                self.add_steel(policy, route, 'continuous_heart_steel=before_fight:0 before_claim:3 '
                               f'after_claim:{end} after_duplicate:{end}')
            self.refresh_receipt(policy)
        result = self.compare()
        for route in ('Torren', 'Nessa'):
            for arm in ('copper', 'shields'):
                steel = result['routes'][route]['steel_reward_evidence'][arm]
                self.assertEqual(steel['fight_steel_delta'], 3)
                self.assertEqual(steel['heart_reward_steel'], 2 if route == 'Nessa' else 0)

    def test_pre_fight_steel_must_match_but_fight_loot_can_differ(self):
        for policy in ('copper', 'shields'):
            for route in ('Torren', 'Nessa'):
                before = 2
                loot = 3 if policy == 'copper' else 4
                reward = 2 if route == 'Nessa' else 0
                claim = before + loot
                end = claim + reward
                self.add_steel(policy, route, f'continuous_heart_steel=before_fight:{before} '
                               f'before_claim:{claim} after_claim:{end} after_duplicate:{end}')
            self.refresh_receipt(policy)
        result = self.compare()
        self.assertTrue(result['steel_inventory_evidence_present'])
        for route in ('Torren', 'Nessa'):
            evidence = result['routes'][route]['steel_reward_evidence']
            self.assertEqual(evidence['copper']['fight_steel_delta'], 3)
            self.assertEqual(evidence['shields']['fight_steel_delta'], 4)
        # Internally valid rewards do not compensate for an unmatched start.
        for attempt in (1, 2):
            path = self.root / 'shields' / f'Nessa-{attempt}.log'
            log = path.read_text(encoding='utf-8')
            path.write_text(log.replace('before_fight:2 before_claim:6 after_claim:8 after_duplicate:8',
                                        'before_fight:3 before_claim:7 after_claim:9 after_duplicate:9'),
                            encoding='utf-8')
        self.refresh_receipt('shields')
        with self.assertRaisesRegex(ValueError, 'Nessa.*pre-fight steel inventories differ'):
            self.compare()

    def test_wrong_steel_reward_in_both_repeats_is_rejected(self):
        self.add_steel('shields', 'Nessa',
                       'continuous_heart_steel=before_fight:0 before_claim:3 after_claim:3 after_duplicate:3')
        with self.assertRaisesRegex(ValueError, 'inconsistent steel reward'):
            self.refresh_receipt('shields')

    def test_mixed_steel_evidence_is_rejected(self):
        self.add_steel('copper', 'Nessa',
                       'continuous_heart_steel=before_fight:0 before_claim:3 after_claim:5 after_duplicate:5')
        with self.assertRaisesRegex(ValueError, 'mixed steel reward'):
            self.refresh_receipt('copper')
        self.add_steel('copper', 'Torren',
                       'continuous_heart_steel=before_fight:0 before_claim:3 after_claim:3 after_duplicate:3')
        self.refresh_receipt('copper')
        with self.assertRaisesRegex(ValueError, 'mixed steel reward'):
            self.compare()

    def test_duplicate_steel_marker_is_rejected(self):
        marker = 'continuous_heart_steel=before_fight:0 before_claim:3 after_claim:5 after_duplicate:5'
        self.add_steel('copper', 'Nessa', marker)
        self.add_steel('copper', 'Nessa', marker)
        with self.assertRaisesRegex(ValueError, 'out-of-order markers'):
            self.refresh_receipt('copper')

    def test_single_changed_raw_attempt_is_rejected(self):
        path = self.root / 'copper' / 'Torren-2.log'
        path.write_text(fixture('Torren', 'copper', 0), encoding='utf-8')
        with self.assertRaisesRegex(ValueError, 'repeated records differ'):
            self.compare()


    def test_duplicate_manifest_target_is_rejected(self):
        path = self.root / 'shields' / 'inputs.json'
        raw = path.read_text(encoding='utf-8')
        path.write_text(raw.replace('"target_tonics": 28',
                                    '"target_tonics": 12, "target_tonics": 28'), encoding='utf-8')
        with self.assertRaisesRegex(ValueError, 'duplicate JSON member'):
            self.compare()

    def test_duplicate_nested_receipt_member_is_rejected(self):
        path = self.root / 'copper' / 'warden-receipt.json'
        raw = path.read_text(encoding='utf-8')
        path.write_text(raw.replace('"coins": 5', '"coins": 99, "coins": 5', 1),
                        encoding='utf-8')
        with self.assertRaisesRegex(ValueError, 'duplicate JSON member'):
            self.compare()

    def test_receipt_boolean_integer_substitution_is_rejected(self):
        path = self.root / 'copper' / 'warden-receipt.json'
        raw = path.read_text(encoding='utf-8')
        for old, new in (('"warden_kills": 1', '"warden_kills": true'),
                         ('"log_checks_passed": true', '"log_checks_passed": 1')):
            with self.subTest(new=new):
                path.write_text(raw.replace(old, new, 1), encoding='utf-8')
                with self.assertRaisesRegex(ValueError, 'saved receipt differs'):
                    self.compare()

    def test_noninteger_receipt_numbers_are_rejected(self):
        path = self.root / 'copper' / 'warden-receipt.json'
        raw = path.read_text(encoding='utf-8')
        for number in ('1.0', '1e0', 'NaN', 'Infinity', '-Infinity', '1e999'):
            with self.subTest(number=number):
                path.write_text(raw.replace('"warden_kills": 1', '"warden_kills": ' + number, 1),
                                encoding='utf-8')
                with self.assertRaisesRegex(ValueError, 'non-integer JSON number'):
                    self.compare()

    def test_reformatted_receipt_still_matches(self):
        path = self.root / 'copper' / 'warden-receipt.json'
        path.write_text(json.dumps(json.loads(path.read_text(encoding='utf-8')),
                                   sort_keys=True, indent=4), encoding='utf-8')
        self.assertTrue(self.compare()['log_comparison_passed'])


if __name__ == '__main__':
    unittest.main()
