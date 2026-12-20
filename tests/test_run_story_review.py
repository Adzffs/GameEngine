"""Regression fixtures for the story-only receipt marker gate (not gameplay tests)."""
import sys
from pathlib import Path
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
try:
    from run_story_review import marker_errors
finally:
    sys.path.pop(0)


OPENING = ['reward_contact=Torren', 'reward_contact=Nessa']
FANGS = ['fangs_kills=3', 'heart_accepted_at_zero=1']
HEART = ['warden_kills=1', 'heart_reward_contact=Mara',
         'heart_completed_after_reload=1', 'heart_reward_contact=Brann',
         'heart_completed_after_reload=1']


def log(lines):
    return '\n'.join([*lines, 'checks_passed=100']) + '\n'


class StoryMarkerTests(unittest.TestCase):
    def test_valid_modes_with_interleaved_metrics(self):
        for mode, tail in [('opening', []), ('fangs', FANGS), ('heart', FANGS + HEART)]:
            with self.subTest(mode=mode):
                lines = [OPENING[0], 'claim_ticks=9', *tail, OPENING[1],
                         'continue_ticks=4', *tail]
                self.assertEqual(marker_errors(mode, log(lines)), [])

    def test_counts_cannot_substitute_for_route_coverage(self):
        for mode, tail in [('fangs', FANGS), ('heart', FANGS + HEART)]:
            with self.subTest(mode=mode):
                self.assertTrue(marker_errors(mode, log([OPENING[0], *tail, *tail, OPENING[1]])))

    def test_boss_reward_order_and_reload_pairing(self):
        for tail in [HEART[0:1] + HEART[3:] + HEART[1:3],
                     [HEART[0], HEART[1], HEART[3], HEART[2], HEART[4]]]:
            with self.subTest(tail=tail):
                self.assertTrue(marker_errors('heart', log([
                    OPENING[0], *FANGS, *tail, OPENING[1], *FANGS, *HEART])))

    def test_extra_or_invalid_markers(self):
        for extra in ['warden_kills=0', 'reward_contact=Other', 'fangs_kills=3',
                      'heart_completed_after_reload=0', 'heart_reward_contact=Brann']:
            with self.subTest(extra=extra):
                self.assertTrue(marker_errors('opening', log([*OPENING, extra])))

    def test_missing_duplicate_or_out_of_order_route(self):
        for lines in [OPENING[:1], [*OPENING, OPENING[0]], OPENING[::-1]]:
            with self.subTest(lines=lines):
                self.assertTrue(marker_errors('opening', log(lines)))

    def test_bad_terminal_summary(self):
        for suffix in ['', 'checks_passed=0\n', 'checks_passed=abc\n',
                       'checks_passed=1\nchecks_passed=2\n', 'checks_passed=1\ntrailing\n']:
            with self.subTest(suffix=suffix):
                self.assertTrue(marker_errors('opening', '\n'.join(OPENING) + '\n' + suffix))

    def test_explicit_failure_and_unknown_mode(self):
        for failure in ['warden_attempt_failed=1', 'story opening probe failed: bad state']:
            with self.subTest(failure=failure):
                self.assertTrue(marker_errors('opening', log([*OPENING, failure])))
        self.assertTrue(marker_errors('unknown', log(OPENING)))


if __name__ == '__main__':
    unittest.main()
