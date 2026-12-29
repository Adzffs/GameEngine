"""Reject invalid authored delays before generating headers or previews."""
import copy
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/art'))
import animation_common as art


class AnimationTimingTests(unittest.TestCase):
    def setUp(self):
        self.valid = art.load_timing()
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.manifest = self.root / 'assets/embervale/player-animation.json'
        self.manifest.parent.mkdir(parents=True)
        self.header = self.root / 'src/Animation/PlayerAnimationTiming.h'
        self.header.parent.mkdir(parents=True)
        self.header.write_bytes(b'previous header')
        patcher = mock.patch.object(art, 'REPO', self.root)
        patcher.start()
        self.addCleanup(patcher.stop)

    def write(self, timing):
        self.manifest.write_text(json.dumps(timing), encoding='utf-8')

    def reject(self, timing):
        self.write(timing)
        with self.assertRaises(ValueError):
            art.write_timing_header()
        self.assertEqual(self.header.read_bytes(), b'previous header')

    def test_current_header_is_reproducible(self):
        self.write(self.valid)
        art.write_timing_header()
        expected = Path(__file__).resolve().parents[1] / 'src/Animation/PlayerAnimationTiming.h'
        self.assertEqual(self.header.read_bytes(), expected.read_bytes())

    def test_walk_and_recovery_delays_reject_invalid_numbers(self):
        for value in (100.0, True, 0, -10, 11, 655360, '100', None):
            for field in ('walk', 'recovery'):
                with self.subTest(value=value, field=field):
                    bad = copy.deepcopy(self.valid)
                    target = bad['walk_preview_ms'] if field == 'walk' else bad['profiles'][0]['recovery_ms']
                    target[0] = value
                    self.reject(bad)

    def test_windup_delays_use_same_contract(self):
        for value in (150.0, True, 0, -10, 11, 655360, '150', None):
            with self.subTest(value=value):
                bad = copy.deepcopy(self.valid)
                bad['profiles'][0]['windup_ms'] = value
                self.reject(bad)

    def test_pose_counts_are_integers(self):
        for key in ('walk_poses', 'melee_poses', 'chopping_poses', 'mining_poses'):
            with self.subTest(key=key):
                bad = copy.deepcopy(self.valid)
                bad[key] = float(bad[key])
                self.reject(bad)

    def test_gathering_rhythm_is_preserved(self):
        for key in ('chopping_ms', 'mining_ms'):
            with self.subTest(key=key):
                bad = copy.deepcopy(self.valid)
                bad[key][0] += 10
                self.reject(bad)

    def test_gif_delay_bounds_and_pixel_bytes(self):
        # One 1x1 GIF89a image with one graphic control extension.
        original = bytes.fromhex('47494638396101000100800000000000ffffff21f904000a0000002c00000000010001000002024401003b')
        path = self.root / 'preview.gif'
        for value in (10.0, True, 0, -10, 11, 655360, '10', None):
            with self.subTest(value=value):
                path.write_bytes(original)
                with self.assertRaises(ValueError):
                    art.retime_gif(path, [value])
                self.assertEqual(path.read_bytes(), original)
        for value, encoded in ((10, b'\x01\x00'), (655350, b'\xff\xff')):
            path.write_bytes(original)
            art.retime_gif(path, [value])
            self.assertEqual(path.read_bytes(), original[:23] + encoded + original[25:])


if __name__ == '__main__':
    unittest.main()
