"""Read-only art validation must reject special and substituted input files."""
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/art'))
import world_art_resources as art


class ArtRegularReadTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.path = Path(temporary.name) / 'asset.png'
        self.path.write_bytes(b'original')

    def substitute_at_open(self, replacement):
        real_open = os.open
        def swap(path, flags):
            self.path.rename(self.path.with_suffix('.old'))
            replacement()
            return real_open(path, flags)
        return mock.patch.object(art.os, 'open', side_effect=swap)

    def test_exact_limit_read_is_unchanged(self):
        self.assertEqual(art.read_regular(self.path, 8), b'original')
        self.assertEqual(self.path.read_bytes(), b'original')

    def test_oversize_missing_and_directory_rejected(self):
        for path, limit in ((self.path, 7), (self.path.with_suffix('.missing'), 8), (self.path.parent, 8)):
            with self.subTest(path=path, limit=limit), self.assertRaises(art.ArtError):
                art.read_regular(path, limit)

    def test_static_symlink_rejected(self):
        link = self.path.with_suffix('.link')
        try:
            link.symlink_to(self.path)
        except OSError:
            self.skipTest('Symbolic links unavailable')
        with self.assertRaises(art.ArtError):
            art.read_regular(link, 8)

    def test_replacement_regular_file_rejected_when_identity_available(self):
        with self.path.open('rb') as stream:
            if not self.path.stat().st_ino or not os.fstat(stream.fileno()).st_ino:
                self.skipTest('File identity unavailable')
        with self.substitute_at_open(lambda: self.path.write_bytes(b'changed!')):
            with self.assertRaisesRegex(art.ArtError, 'replaced'):
                art.read_regular(self.path, 8)
        self.assertEqual(self.path.read_bytes(), b'changed!')
        self.assertEqual(self.path.with_suffix('.old').read_bytes(), b'original')

    @unittest.skipUnless(hasattr(os, 'mkfifo') and hasattr(os, 'O_NONBLOCK'), 'POSIX FIFO required')
    def test_fifo_substitution_rejected_before_read(self):
        with self.substitute_at_open(lambda: os.mkfifo(self.path)):
            with self.assertRaises(art.ArtError):
                art.read_regular(self.path, 8)

    def test_symlink_substitution_rejected(self):
        probe = self.path.with_suffix('.probe')
        try:
            probe.symlink_to(self.path)
        except OSError:
            self.skipTest('Symbolic links unavailable')
        probe.unlink()
        with self.substitute_at_open(lambda: self.path.symlink_to(self.path.with_suffix('.old'))):
            with self.assertRaises(art.ArtError):
                art.read_regular(self.path, 8)

    def test_size_rechecked_on_opened_descriptor(self):
        real_open = os.open
        def grow(path, flags):
            self.path.write_bytes(b'oversized')
            return real_open(path, flags)
        with mock.patch.object(art.os, 'open', side_effect=grow):
            with self.assertRaisesRegex(art.ArtError, 'exceeds'):
                art.read_regular(self.path, 8)


if __name__ == '__main__':
    unittest.main()
