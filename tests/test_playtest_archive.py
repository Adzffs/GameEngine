"""Exercise final ZIP verification without SDL, Windows or real game assets."""
from pathlib import Path
import stat
import sys
import tempfile
import unittest
import warnings
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from playtest_archive import verify_archive


class PlaytestArchiveTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.stage = Path(temp.name) / 'stage'
        self.stage.mkdir()
        self.archive = Path(temp.name) / 'candidate.zip'
        self.files = {'GameEngine.exe': b'exe', 'assets/atlas.png': b'abc',
                      'licenses/zlib/notice.txt': b'', 'SDL3.dll': b'x' * (1024 * 1024 + 1)}
        for name, data in self.files.items():
            path = self.stage / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)

    def write_archive(self, files):
        with ZipFile(self.archive, 'w', ZIP_DEFLATED) as zipped:
            for name, data in files:
                zipped.writestr(name, data)

    def test_exact_archive(self):
        self.write_archive(self.files.items())
        verify_archive(self.archive, self.stage)

    def test_missing_and_extra_entries(self):
        for files in ({k: v for k, v in self.files.items() if k != 'assets/atlas.png'},
                      {**self.files, 'saves/private.save': b'private'}):
            with self.subTest(files=len(files)):
                self.write_archive(files.items())
                with self.assertRaisesRegex(RuntimeError, 'inventory'):
                    verify_archive(self.archive, self.stage)

    def test_equal_count_substitution(self):
        files = dict(self.files)
        files['assets/old.png'] = files.pop('assets/atlas.png')
        self.write_archive(files.items())
        with self.assertRaisesRegex(RuntimeError, 'inventory'):
            verify_archive(self.archive, self.stage)

    def test_valid_crc_but_changed_bytes(self):
        for data in (b'xyz', b'longer'):
            with self.subTest(data=data):
                self.write_archive({**self.files, 'assets/atlas.png': data}.items())
                with ZipFile(self.archive) as zipped:
                    self.assertIsNone(zipped.testzip())
                with self.assertRaisesRegex(RuntimeError, 'bytes differ: assets/atlas.png'):
                    verify_archive(self.archive, self.stage)

    def test_duplicate_or_case_alias(self):
        for name in ('SDL3.dll', 'sdl3.DLL'):
            with self.subTest(name=name), warnings.catch_warnings():
                warnings.simplefilter('ignore', UserWarning)
                self.write_archive([*self.files.items(), (name, b'duplicate')])
                with self.assertRaisesRegex(RuntimeError, 'Duplicate or case-colliding'):
                    verify_archive(self.archive, self.stage)

    def test_unexpected_directory(self):
        self.write_archive([*self.files.items(), ('extra/', b'')])
        with self.assertRaisesRegex(RuntimeError, 'inventory'):
            verify_archive(self.archive, self.stage)

    def test_nonregular_member_metadata_with_matching_bytes(self):
        name = 'assets/atlas.png'
        cases = [(3, mode << 16) for mode in
                 (stat.S_IFLNK, stat.S_IFDIR, stat.S_IFIFO, stat.S_IFCHR,
                  stat.S_IFBLK, stat.S_IFSOCK)]
        cases += [(host, flag) for host in (0, 3) for flag in (0x08, 0x10)]
        cases += [(7, 0)]
        for host, attributes in cases:
            with self.subTest(host=host, attributes=attributes):
                info = ZipInfo(name)
                info.create_system = host
                info.external_attr = attributes
                self.write_archive([(info if key == name else key, data)
                                    for key, data in self.files.items()])
                with ZipFile(self.archive) as zipped:
                    self.assertIsNone(zipped.testzip())
                    self.assertFalse(zipped.getinfo(name).is_dir())
                with self.assertRaisesRegex(RuntimeError, 'Nonregular archive member'):
                    verify_archive(self.archive, self.stage)

    def test_normal_file_metadata(self):
        name = 'assets/atlas.png'
        for host, attributes in ((0, 0x20), (0, (stat.S_IFREG | 0o644) << 16),
                                 (3, 0o600 << 16), (3, (stat.S_IFREG | 0o644) << 16)):
            with self.subTest(host=host, attributes=attributes):
                info = ZipInfo(name)
                info.create_system = host
                info.external_attr = attributes
                self.write_archive([(info if key == name else key, data)
                                    for key, data in self.files.items()])
                verify_archive(self.archive, self.stage)
        with ZipFile(self.archive, 'w', ZIP_DEFLATED) as zipped:
            for name in self.files:
                zipped.write(self.stage / name, name)
        verify_archive(self.archive, self.stage)

    def test_late_stage_change(self):
        self.write_archive(self.files.items())
        (self.stage / 'SDL3.dll').write_bytes(b'x' * (1024 * 1024) + b'y')
        with self.assertRaisesRegex(RuntimeError, 'bytes differ: SDL3.dll'):
            verify_archive(self.archive, self.stage)


if __name__ == '__main__':
    unittest.main()
