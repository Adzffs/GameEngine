"""Release packaging checks without Windows, SDL or a compiled executable."""
from pathlib import Path
import shutil
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from package_character_playtest import checked_build_assets, expected_runtime_assets


class PlaytestPackageAssetsTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.expected = expected_runtime_assets(ROOT)

    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.build = Path(self.temp.name)
        for relative in self.expected:
            target = self.build / relative
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(ROOT / relative, target)

    def test_clean_build(self):
        self.assertEqual(80, len(self.expected))
        self.assertEqual(sorted(self.expected), checked_build_assets(self.build, ROOT))

    def test_stage_uses_verified_bytes(self):
        victim = next(p for p in self.expected if p.name == 'shapes.png')
        original = (ROOT / victim).read_bytes()
        stage = self.build / 'staged'
        read_bytes = Path.read_bytes

        def read_then_change(path):
            data = read_bytes(path)
            if path == self.build / victim:
                path.write_bytes(b'changed after verification read')
            return data

        with patch.object(Path, 'read_bytes', read_then_change):
            self.assertEqual(sorted(self.expected),
                             checked_build_assets(self.build, ROOT, stage))
        self.assertEqual(original, (stage / victim).read_bytes())
        self.assertNotEqual(original, (self.build / victim).read_bytes())
        retired = {p for p in self.expected if p.name in {'player.png', 'axes.png', 'pickaxes.png', 'equipment.png', 'bank.png'}}
        self.assertEqual(len(retired), 8)
        for relative in retired:
            self.assertFalse((stage / relative).exists())
        for relative in self.expected - retired:
            self.assertEqual((ROOT / relative).read_bytes(), (stage / relative).read_bytes())

    def test_stage_rejects_bad_bytes(self):
        victim = next(p for p in self.expected if p.name == 'shapes.png')
        (self.build / victim).write_bytes(b'corrupt before verification')
        stage = self.build / 'staged'
        with self.assertRaisesRegex(RuntimeError, 'Output differs from source:'):
            checked_build_assets(self.build, ROOT, stage)
        self.assertFalse((stage / victim).exists())

    def test_missing_layer(self):
        victim = next(p for p in self.expected if p.name == 'shapes.png')
        (self.build / victim).unlink()
        with self.assertRaisesRegex(RuntimeError, 'Missing:.*shapes.png'):
            checked_build_assets(self.build, ROOT)

    def test_equal_count_historical_substitution(self):
        # Both files exist in the source tree; the old count-and-byte check
        # accepted this substitution even though the client needs the atlas.
        victim = next(p for p in self.expected if p.name == 'shapes.png')
        historical = next(p.relative_to(ROOT) for p in sorted(
            (ROOT / 'assets/embervale/custom-character-pilot').rglob('*.png'))
            if p.relative_to(ROOT) not in self.expected)
        (self.build / victim).unlink()
        target = self.build / historical
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT / historical, target)
        self.assertEqual(80, len(list(self.build.rglob('*.png'))) +
                         len(list(self.build.rglob('*.wav'))))
        with self.assertRaisesRegex(RuntimeError, 'Missing:.*Extra:'):
            checked_build_assets(self.build, ROOT)

    def test_unexpected_file(self):
        (self.build / 'assets/embervale/private.txt').write_text('not runtime data')
        with self.assertRaisesRegex(RuntimeError, 'Extra:.*private.txt'):
            checked_build_assets(self.build, ROOT)

    def test_changed_bytes(self):
        victim = next(p for p in self.expected if p.name == 'shapes.png')
        (self.build / victim).write_bytes(b'corrupt')
        with self.assertRaisesRegex(RuntimeError, 'Output differs from source:'):
            checked_build_assets(self.build, ROOT)

    def test_symlink(self):
        link = self.build / 'assets/embervale/link.png'
        try:
            link.symlink_to(ROOT / next(iter(self.expected)))
        except (OSError, NotImplementedError):
            self.skipTest('Symlinks unavailable on this platform')
        with self.assertRaisesRegex(RuntimeError, 'Unexpected symlink'):
            checked_build_assets(self.build, ROOT)


    def redirect_directory(self, relative):
        link = self.build / relative
        target = self.build / 'redirected-assets'
        link.rename(target)
        try:
            link.symlink_to(target, target_is_directory=True)
        except (OSError, NotImplementedError):
            self.skipTest('Directory symlinks unavailable on this platform')
        return target

    def test_linked_asset_parent(self):
        self.redirect_directory('assets')
        with self.assertRaisesRegex(RuntimeError, 'Unexpected symlink or reparse point'):
            checked_build_assets(self.build, ROOT)

    def test_linked_asset_root(self):
        self.redirect_directory('assets/embervale')
        with self.assertRaisesRegex(RuntimeError, 'Unexpected symlink or reparse point'):
            checked_build_assets(self.build, ROOT)

    def test_broken_asset_parent_link(self):
        target = self.redirect_directory('assets')
        shutil.rmtree(target)
        with self.assertRaisesRegex(RuntimeError, 'Unexpected symlink or reparse point'):
            checked_build_assets(self.build, ROOT)


if __name__ == '__main__':
    unittest.main()
