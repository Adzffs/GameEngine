import sys
import tempfile
import unittest
from pathlib import Path
TOOL = Path(__file__).resolve().parents[1] / 'tools/continuous_story'
sys.path.insert(0, str(TOOL))
import check_warden_receipt as c

MARKER = 'continuous_warden_supplies=tonics_before:24 meat_before:3 tonics_after:23 meat_after:2'

def fixture(route, marker=MARKER):
    lines = [f'continuous_route={route}']
    for i, stage in enumerate(c.STAGES):
        if i == 8:
            lines.extend(('continuous_warden_target_tonics=24', 'continuous_warden_sales=8 continuous_warden_prep_ticks=10 continuous_warden_tonics_purchased=24'))
        if i == 9:
            lines.extend(f'{k}={v}' for k, v in zip(c.FIGHT, (10, 30, 100, 12, 2, 1)))
            if marker is not None:
                lines.append(marker)
        if i == 10:
            lines.append('continuous_heart_reward_contact=' + ('Mara' if route == 'Torren' else 'Brann'))
        lines.append(f'{stage}_ticks={100+i*10} world={97+i*10} hp=50 coins=5 free=18')
    return '\n'.join(lines + ['post_clock_warden_reload_pass=1'])

class SupplyTests(unittest.TestCase):
    def test_counts_and_legacy(self):
        for route in ('Torren', 'Nessa'):
            self.assertEqual(c.check_log(fixture(route), '0', route, 24)['supplies'], dict(tonics_before=24, meat_before=3, tonics_after=23, meat_after=2))
            self.assertIsNone(c.check_log(fixture(route, None), '0', route, 24)['supplies'])

    def test_invalid_marker(self):
        for marker in (MARKER.replace('before:24', 'before:23'), MARKER.replace('tonics_after:23', 'tonics_after:-1'), MARKER + '\n' + MARKER, MARKER + ' extra=1'):
            with self.subTest(marker=marker), self.assertRaises(ValueError):
                c.check_log(fixture('Torren', marker), '0', 'Torren', 24)
        bad = fixture('Torren').replace(MARKER + '\n', '').replace('warden_kills=1', MARKER + '\nwarden_kills=1')
        with self.assertRaises(ValueError):
            c.check_log(bad, '0', 'Torren', 24)

    def test_mixed_and_differing_repeats(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            for route in ('Torren', 'Nessa'):
                for attempt in (1, 2):
                    (root / f'{route}-{attempt}.log').write_text(fixture(route, MARKER if route == 'Torren' else None), encoding='utf-8')
                    (root / f'{route}-{attempt}.exit').write_text('0', encoding='utf-8')
            with self.assertRaisesRegex(ValueError, 'mixed supply'):
                c.check_directory(root, 24)
            for attempt in (1, 2):
                (root / f'Nessa-{attempt}.log').write_text(fixture('Nessa'), encoding='utf-8')
            self.assertTrue(c.check_directory(root, 24)['log_checks_passed'])
            (root / 'Nessa-2.log').write_text(fixture('Nessa', MARKER.replace('tonics_after:23 meat_after:2', 'tonics_after:24 meat_after:1')), encoding='utf-8')
            with self.assertRaisesRegex(ValueError, 'repeated records differ'):
                c.check_directory(root, 24)

    def test_uniformly_inconsistent_inventory(self):
        # Matching repeated logs alone cannot establish conservation.
        for after, meat_after in ((25, 2), (25, 0), (21, 4), (22, 2), (24, 2)):
            with self.subTest(after=after, meat_after=meat_after), tempfile.TemporaryDirectory() as temp:
                root = Path(temp)
                marker = MARKER.replace('tonics_after:23 meat_after:2',
                                        f'tonics_after:{after} meat_after:{meat_after}')
                for route in ('Torren', 'Nessa'):
                    for attempt in (1, 2):
                        (root / f'{route}-{attempt}.log').write_text(fixture(route, marker), encoding='utf-8')
                        (root / f'{route}-{attempt}.exit').write_text('0', encoding='utf-8')
                with self.assertRaisesRegex(ValueError, 'inconsistent healing consumption'):
                    c.check_directory(root, 24)

    def test_valid_consumption_boundaries(self):
        for after, meat_after, used in ((24, 3, 0), (22, 3, 2), (24, 1, 2), (0, 0, 27)):
            with self.subTest(after=after, meat_after=meat_after, used=used):
                marker = MARKER.replace('tonics_after:23 meat_after:2',
                                        f'tonics_after:{after} meat_after:{meat_after}')
                log = fixture('Torren', marker).replace('warden_food_used=2', f'warden_food_used={used}')
                self.assertEqual(c.check_log(log, '0', 'Torren', 24)['supplies']['tonics_after'], after)
