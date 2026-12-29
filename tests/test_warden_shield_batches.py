import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/continuous_story'))
from warden_shield_batches import check_shield_batches

START = 'heart_accepted_ticks=100 world=100 hp=50 coins=5 free=18'
TAG = 'continuous_warden_funding=shields'
TARGET = 'continuous_warden_target_tonics=28'
BATCH = 'shield_funding_batch=1 pairs=1 gather_ticks=2 craft_ticks=3 sale_ticks=2'


def log(*records):
    return '\n'.join((START, *records, TAG, TARGET))


class ShieldBatchTests(unittest.TestCase):
    def test_one_batch(self):
        result = check_shield_batches(log(BATCH), 'shields', 1, 10, 5, 9, 1)
        self.assertEqual(result['coins_earned'], 24)
        self.assertEqual(result['logs_gathered'], 3)
        self.assertEqual(result['shields_sold'], 2)
        self.assertEqual(result['other_prep_ticks'], 3)
        self.assertEqual(result['batches'][0]['craft_ticks'], 3)

    def test_zero_batches(self):
        self.assertEqual(check_shield_batches(log(), 'shields', 0, 3, 20, 0, 1)['batches'], [])
        self.assertIsNone(check_shield_batches('', 'copper', 8, 10, 0, 0, 1))

    def test_two_batches(self):
        second = BATCH.replace('batch=1', 'batch=2').replace('pairs=1', 'pairs=4')
        result = check_shield_batches(log(BATCH, second), 'shields', 2, 14, 0, 0, 6)
        self.assertEqual((result['pairs'], result['other_prep_ticks']), (5, 0))

    def test_bad_records(self):
        for records in ((), (BATCH, BATCH), (BATCH.replace('batch=1', 'batch=2'),),
                        (BATCH.replace('pairs=1', 'pairs=0'),),
                        (BATCH.replace('pairs=1', 'pairs=5'),),
                        (BATCH.replace('sale_ticks=2', 'sale_ticks=-2'),),
                        (BATCH + ' extra=1',), (' ' + BATCH,)):
            with self.subTest(records=records), self.assertRaises(ValueError):
                check_shield_batches(log(*records), 'shields', 1, 10, 5, 9, 1)

    def test_zero_duration_phase_is_rejected(self):
        for field, value in (('gather_ticks', 2), ('craft_ticks', 3), ('sale_ticks', 2)):
            with self.subTest(field=field), self.assertRaisesRegex(ValueError, 'positive phase duration'):
                bad = BATCH.replace(f'{field}={value}', f'{field}=0')
                check_shield_batches(log(bad), 'shields', 1, 10, 5, 9, 1)

    def test_positive_minimum_durations(self):
        minimal = BATCH.replace('gather_ticks=2', 'gather_ticks=1').replace(
            'craft_ticks=3', 'craft_ticks=1').replace('sale_ticks=2', 'sale_ticks=1')
        result = check_shield_batches(log(minimal), 'shields', 1, 3, 5, 9, 1)
        self.assertEqual(result['other_prep_ticks'], 0)

    def test_bad_placement(self):
        for trace in (BATCH + '\n' + log(), log() + '\n' + BATCH,
                      log(BATCH).replace(TARGET, ''), log(BATCH).replace(TAG, '')):
            with self.subTest(trace=trace), self.assertRaises(ValueError):
                check_shield_batches(trace, 'shields', 1, 10, 5, 9, 1)

    def test_invalid_totals_and_foreign_control(self):
        for funding, ticks, after in (('shields', 6, 9), ('shields', 10, 8), ('copper', 10, 9)):
            with self.subTest(funding=funding, ticks=ticks, after=after), self.assertRaises(ValueError):
                check_shield_batches(log(BATCH), funding, 1, ticks, 5, after, 1)
