"""Check the Windows extraction namespace independently of the host OS."""
from pathlib import Path
import sys
import tempfile
import unittest
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from playtest_archive import validate_windows_paths, verify_archive


class PlaytestWindowsPathsTests(unittest.TestCase):
    def test_normal_paths(self):
        validate_windows_paths(['GameEngine.exe', 'Play Embervale.cmd',
                                'licenses/zlib/NOTICE.txt', 'licenses/zlib/LICENSE',
                                'assets/embervale/forest-pilot/atlas.png',
                                'libstdc++-6.dll'])

    def test_invalid_components(self):
        for name in ('/absolute', 'a//b', 'a/../b', 'a/./b', 'a/ends.',
                     'a/ends ', 'a/NUL.txt', 'a/Con.tar.gz', 'a/COM¹.txt',
                     'a/LPT9', 'a/CONIN$.txt', 'a/PRN .txt', 'a/foo:bar',
                     'a/foo\\bar', 'a/q?mark', 'a/control\x01', 'a/b*'):
            with self.subTest(name=name):
                with self.assertRaisesRegex(RuntimeError, 'Invalid Windows package path'):
                    validate_windows_paths([name])

    def test_namespace_collisions(self):
        for names in (['licenses/Notice/a.txt', 'licenses/notice/b.txt'],
                      ['licenses/notice', 'licenses/NOTICE/a.txt'],
                      ['licenses/notice', 'licenses/notice/a.txt'],
                      ['SDL3.dll', 'sdl3.DLL']):
            with self.subTest(names=names):
                with self.assertRaisesRegex(RuntimeError, 'Case-colliding Windows package path'):
                    validate_windows_paths(names)

    def test_matching_archive_cannot_bypass_stage_validation(self):
        with tempfile.TemporaryDirectory() as temp:
            stage = Path(temp) / 'stage'
            upper = stage / 'Notice'
            lower = stage / 'notice'
            upper.mkdir(parents=True)
            lower.mkdir(exist_ok=True)
            if upper.samefile(lower):
                self.skipTest('Case-sensitive filesystem required for this fixture')
            (upper / 'a.txt').write_bytes(b'a')
            (lower / 'b.txt').write_bytes(b'b')
            archive = Path(temp) / 'candidate.zip'
            with ZipFile(archive, 'w') as zipped:
                zipped.write(upper / 'a.txt', 'Notice/a.txt')
                zipped.write(lower / 'b.txt', 'notice/b.txt')
            with self.assertRaisesRegex(RuntimeError, 'Case-colliding Windows package path'):
                verify_archive(archive, stage)


if __name__ == '__main__':
    unittest.main()
