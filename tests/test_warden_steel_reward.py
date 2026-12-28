import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/continuous_story'))
from warden_steel_reward import check_steel_reward


def marker(a, b, c, d):
    return f'continuous_heart_steel=before_fight:{a} before_claim:{b} after_claim:{c} after_duplicate:{d}'


class SteelRewardTests(unittest.TestCase):
    def test_torren(self):
        value = check_steel_reward(marker(4,7,7,7), 'Torren')
        self.assertEqual((value['fight_steel_delta'], value['heart_reward_steel']), (3,0))

    def test_nessa(self):
        value = check_steel_reward(marker(4,7,9,9), 'Nessa')
        self.assertEqual((value['fight_steel_delta'], value['heart_reward_steel']), (3,2))

    def test_no_loot(self):
        self.assertEqual(check_steel_reward(marker(0,0,2,2), 'Nessa')['fight_steel_delta'], 0)

    def test_invalid_counts(self):
        for route, counts in [('Nessa',(4,3,5,5)), ('Nessa',(0,3,3,3)), ('Nessa',(0,3,7,7)), ('Nessa',(0,3,5,7)), ('Torren',(0,3,5,5)), ('Torren',(0,3,3,2)), ('Nessa',(-1,3,5,5))]:
            with self.subTest(route=route,counts=counts), self.assertRaises(ValueError):
                check_steel_reward(marker(*counts), route)

    def test_malformed(self):
        for trace in ('', marker(0,3,5,5)+' extra=1', ' '+marker(0,3,5,5), marker(0,3,5,5).replace('after_claim:', 'before_claim:'), marker(0,3,5,5).replace('after_duplicate:5','after_duplicate:５')):
            with self.subTest(trace=trace), self.assertRaises(ValueError):
                check_steel_reward(trace, 'Nessa')
