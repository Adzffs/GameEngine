import sys
from pathlib import Path
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
try:
    from story_review_metrics import collect_metrics, METRIC_KEYS
finally:
    sys.path.pop(0)


def fixture(mode):
    keys = METRIC_KEYS['opening']
    if mode != 'opening':
        keys += METRIC_KEYS['fangs']
    if mode == 'heart':
        keys += METRIC_KEYS['heart']
    values = {'warden_supply_target': 32, 'warden_tonics_purchased': 30,
              'warden_supply_coins': 600, 'fangs_food_used': 0}
    lines = ['ready_ticks=120']
    for route, number in [('Torren', 3), ('Nessa', 4)]:
        lines.append('reward_contact=' + route)
        lines.extend(f'{key}={values.get(key, number)}' for key in keys)
    return '\n'.join(lines) + '\n'


class MetricTests(unittest.TestCase):
    def test_modes_and_route_values(self):
        for mode in METRIC_KEYS:
            with self.subTest(mode=mode):
                data, errors = collect_metrics(mode, fixture(mode))
                self.assertEqual(errors, [])
                self.assertEqual(data['ready_ticks'], 120)
                self.assertEqual(data['routes']['Torren']['claim_ticks'], 3)
                self.assertEqual(data['routes']['Nessa']['claim_ticks'], 4)

    def test_missing_and_duplicate(self):
        source = fixture('heart')
        for bad in [source.replace('ready_ticks=120\n', ''),
                    source.replace('warden_damage_dealt=3\n', ''),
                    source.replace('claim_ticks=3', 'claim_ticks=3\nclaim_ticks=3')]:
            self.assertTrue(collect_metrics('heart', bad)[1])

    def test_invalid_numbers_and_budget(self):
        source = fixture('heart')
        for value in ['-1', '1.5', 'NaN', '１２', '2147483648', '9' * 5000]:
            self.assertTrue(collect_metrics('heart', source.replace('claim_ticks=3', 'claim_ticks=' + value))[1])
        for old, new in [('warden_supply_coins=600', 'warden_supply_coins=601'),
                         ('warden_supply_target=32', 'warden_supply_target=31'),
                         ('warden_tonics_purchased=30', 'warden_tonics_purchased=33')]:
            self.assertTrue(collect_metrics('heart', source.replace(old, new))[1])

    def test_out_of_scope_and_partial_data(self):
        source = fixture('opening')
        for bad in ['claim_ticks=1\n' + source, source + 'ready_ticks=1\n',
                    source + 'warden_food_used=0\n']:
            self.assertTrue(collect_metrics('opening', bad)[1])
        data, errors = collect_metrics('heart', 'ready_ticks=120\nreward_contact=Torren\nclaim_ticks=3\n')
        self.assertTrue(errors)
        self.assertEqual(data['routes']['Torren'], {'claim_ticks': 3})
        self.assertEqual(data['routes']['Nessa'], {})
        self.assertTrue(collect_metrics('unknown', source)[1])


if __name__ == '__main__':
    unittest.main()
