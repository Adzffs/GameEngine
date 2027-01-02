"""Exercise package publication with a synthetic build and dependency listing."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import package_character_playtest as packager


class PlaytestPackageTransactionTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.source = self.root / 'source'
        self.build = self.root / 'build'
        self.prefix = self.root / 'prefix'
        self.system = self.root / 'Windows'
        self.output = self.root / 'candidate.zip'
        self.asset = Path('assets/embervale/test.png')
        self.write(self.source / self.asset, b'asset')
        self.write(self.build / self.asset, b'asset')
        self.write(self.source / packager.WORLD, b'world')
        self.write(self.build / 'GameEngine.exe', b'exe')
        self.write(self.build / 'saves/private.save', b'private')
        self.write(self.build / 'debug.log', b'private log')
        self.write(self.prefix / 'bin/SDL3.dll', b'sdl')
        self.write(self.prefix / 'bin/zlib1.dll', b'zlib')
        self.write(self.system / 'System32/KERNEL32.dll', b'system')
        for name in ('SDL3', 'gcc-libs', 'libwinpthread', 'zlib'):
            self.write(self.prefix / 'share/licenses' / name / 'NOTICE', name.encode())
        self.dependencies = {
            'GameEngine.exe': ['SDL3.dll', 'KERNEL32.dll', 'api-ms-win-test.dll'],
            'SDL3.dll': ['zlib1.dll', 'KERNEL32.dll'],
            'zlib1.dll': ['SDL3.dll'],
        }
        self.scanned = []

    @staticmethod
    def write(path, data):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)

    def dependency_listing(self, command, **kwargs):
        binary = Path(command[-1]).name
        self.scanned.append(binary)
        return ''.join(f' DLL Name: {name}\n' for name in self.dependencies[binary])

    def package(self):
        with patch.object(packager, 'ROOT', self.source), \
                patch.object(packager, 'expected_runtime_assets', return_value={self.asset}), \
                patch.object(packager.subprocess, 'check_output', side_effect=self.dependency_listing), \
                patch.dict(packager.os.environ, {'SystemRoot': str(self.system)}), \
                redirect_stdout(StringIO()):
            packager.package(self.build, self.prefix, self.output)

    def test_complete_publication_and_dependency_cycle(self):
        self.package()
        self.assertCountEqual(self.scanned, ['GameEngine.exe', 'SDL3.dll', 'zlib1.dll'])
        expected = {'GameEngine.exe': b'exe', 'SDL3.dll': b'sdl', 'zlib1.dll': b'zlib',
                    self.asset.as_posix(): b'asset', packager.WORLD.as_posix(): b'world',
                    'Embervale.playtest': b'River Crossing\r\n',
                    'Play Embervale.cmd': packager.launcher('--launcher'),
                    'Fresh playtest.cmd': packager.launcher(
                        f'--world "{packager.WORLD.as_posix()}" --profile fresh --custom-character --no-save'),
                    'Try without saving.cmd': packager.launcher(
                        f'--world "{packager.WORLD.as_posix()}" --character-playtest'),
                    'Recover Embervale.cmd': packager.launcher('--launcher-recovery'),
                    'READ ME.txt': packager.GUIDE.replace('\n', '\r\n').encode('ascii')}
        expected.update({f'licenses/{name}/NOTICE': name.encode() for name in
                         ('SDL3', 'gcc-libs', 'libwinpthread', 'zlib')})
        with ZipFile(self.output) as archive:
            self.assertCountEqual(archive.namelist(), expected.keys())
            for name, data in expected.items():
                self.assertEqual(archive.read(name), data, name)
            # Independent literal contract: ordinary profile, appearance enabled,
            # explicitly no save, and no sample equipment mode.
            self.assertEqual(archive.read('Fresh playtest.cmd').split(b'\r\n')[3],
                             b'"%~dp0GameEngine.exe" --world "content/worlds/river-crossing.blockout.json" '
                             b'--profile fresh --custom-character --no-save')
        self.assertEqual((self.build / 'saves/private.save').read_bytes(), b'private')

    def test_existing_candidate_is_preserved(self):
        self.output.write_bytes(b'previous candidate')
        with self.assertRaises(FileExistsError):
            self.package()
        self.assertEqual(self.output.read_bytes(), b'previous candidate')
        self.assertEqual(self.scanned, [])

    def test_competing_candidate_created_after_verification_is_preserved(self):
        verify = packager.verify_archive

        def publish_competitor(archive, stage):
            verify(archive, stage)
            self.output.write_bytes(b'competing candidate')

        with patch.object(packager, 'verify_archive', side_effect=publish_competitor):
            with self.assertRaises(FileExistsError):
                self.package()
        self.assertEqual(self.output.read_bytes(), b'competing candidate')
        self.assertEqual(list(self.root.glob('tmp*')), [])

    def test_dangling_output_link_is_preserved(self):
        target = self.root / 'absent.zip'
        try:
            self.output.symlink_to(target)
        except (OSError, NotImplementedError):
            self.skipTest('Creating symlinks is unavailable on this platform')
        with self.assertRaises(FileExistsError):
            self.package()
        self.assertTrue(self.output.is_symlink())
        self.assertFalse(target.exists())
        self.assertEqual(self.scanned, [])

    def test_invalid_dependency_names_prevent_publication(self):
        # A non-DLL import can otherwise overwrite staged package metadata.
        self.write(self.prefix / 'bin/READ ME.txt', b'unrelated file')
        for name in ('', 'READ ME.txt', 'GameEngine.exe', 'folder/x.dll',
                     r'folder\x.dll', 'C:x.dll', 'x:stream.dll', 'NUL.dll',
                     'COM¹.dll', 'api-ms-win-test.dll ', 'api-ms-win-test?.dll',
                     '.dll', 'x\x00.dll'):
            with self.subTest(name=name):
                self.dependencies['GameEngine.exe'] = [name, 'SDL3.dll']
                self.scanned.clear()
                with self.assertRaisesRegex(RuntimeError, 'Invalid (DLL dependency name|Windows package path)'):
                    self.package()
                self.assertFalse(self.output.exists())
                self.assertEqual(self.scanned, ['GameEngine.exe'])

    def test_dependency_names_preserve_case_and_line_boundaries(self):
        listing = ('header\r\n\tDLL Name: SDL3.dll\r\n'
                   ' DLL Name: KERNEL32.DLL\n DLL Name: api-ms-win-test.dll\n')
        self.assertEqual(list(packager.dependency_names(listing)),
                         ['SDL3.dll', 'KERNEL32.DLL', 'api-ms-win-test.dll'])

    def test_missing_transitive_dependency_prevents_publication(self):
        (self.prefix / 'bin/zlib1.dll').unlink()
        with self.assertRaisesRegex(RuntimeError, 'Missing dependency: zlib1.dll'):
            self.package()
        self.assertFalse(self.output.exists())

    def test_missing_notice_prevents_publication(self):
        (self.prefix / 'share/licenses/zlib/NOTICE').unlink()
        (self.prefix / 'share/licenses/zlib').rmdir()
        with self.assertRaises(FileNotFoundError):
            self.package()
        self.assertFalse(self.output.exists())

    def test_empty_notice_tree_prevents_publication(self):
        (self.prefix / 'share/licenses/zlib/NOTICE').unlink()
        with self.assertRaisesRegex(RuntimeError, 'Missing nonempty licence notice: zlib'):
            self.package()
        self.assertFalse(self.output.exists())

    def test_zero_byte_notice_prevents_publication(self):
        (self.prefix / 'share/licenses/zlib/NOTICE').write_bytes(b'')
        with self.assertRaisesRegex(RuntimeError, 'Missing nonempty licence notice: zlib'):
            self.package()
        self.assertFalse(self.output.exists())

    def test_nested_nonempty_notice_is_packaged(self):
        notice = self.prefix / 'share/licenses/zlib/NOTICE'
        notice.unlink()
        self.write(notice.parent / 'nested/LICENSE', b'notice')
        self.package()
        with ZipFile(self.output) as archive:
            self.assertEqual(archive.read('licenses/zlib/nested/LICENSE'), b'notice')

    def link_notice(self, path, target, directory=False):
        try:
            path.symlink_to(target, target_is_directory=directory)
        except (OSError, NotImplementedError):
            self.skipTest('Creating symlinks is unavailable on this platform')

    def test_linked_notice_file_prevents_publication(self):
        outside = self.root / 'private.txt'
        self.write(outside, b'outside fixture')
        alias = self.prefix / 'share/licenses/zlib/alias'
        self.link_notice(alias, outside)
        with self.assertRaisesRegex(RuntimeError, 'Linked licence notice path'):
            self.package()
        self.assertFalse(self.output.exists())
        self.assertEqual(outside.read_bytes(), b'outside fixture')

    def test_linked_notice_subdirectory_prevents_publication(self):
        outside = self.root / 'unrelated'
        self.write(outside / 'private.txt', b'outside fixture')
        self.link_notice(self.prefix / 'share/licenses/zlib/alias', outside, True)
        with self.assertRaisesRegex(RuntimeError, 'Linked licence notice path'):
            self.package()
        self.assertFalse(self.output.exists())

    def test_linked_notice_root_prevents_publication(self):
        notice = self.prefix / 'share/licenses/zlib'
        outside = self.root / 'relocated-zlib'
        notice.rename(outside)
        self.link_notice(notice, outside, True)
        with self.assertRaisesRegex(RuntimeError, 'Linked licence notice path'):
            self.package()
        self.assertFalse(self.output.exists())

    def test_linked_notice_parent_prevents_publication(self):
        licenses = self.prefix / 'share/licenses'
        outside = self.root / 'relocated-licenses'
        licenses.rename(outside)
        self.link_notice(licenses, outside, True)
        with self.assertRaisesRegex(RuntimeError, 'Linked licence notice path'):
            self.package()
        self.assertFalse(self.output.exists())

    def test_dangling_notice_link_prevents_publication(self):
        self.link_notice(self.prefix / 'share/licenses/zlib/alias',
                         self.root / 'does-not-exist')
        with self.assertRaisesRegex(RuntimeError, 'Linked licence notice path'):
            self.package()
        self.assertFalse(self.output.exists())

    def test_nonregular_notice_prevents_publication(self):
        if not hasattr(packager.os, 'mkfifo'):
            self.skipTest('Named pipes are unavailable on this platform')
        packager.os.mkfifo(self.prefix / 'share/licenses/zlib/pipe')
        with self.assertRaisesRegex(RuntimeError, 'Nonregular licence notice path'):
            self.package()
        self.assertFalse(self.output.exists())

    def test_regular_file_is_not_a_notice_directory(self):
        notice = self.prefix / 'share/licenses/zlib'
        (notice / 'NOTICE').unlink()
        notice.rmdir()
        self.write(notice, b'not a directory')
        with self.assertRaisesRegex(RuntimeError, 'Licence notice directory expected'):
            self.package()
        self.assertFalse(self.output.exists())

    def test_bad_build_asset_prevents_publication(self):
        (self.build / self.asset).write_bytes(b'wrong')
        with self.assertRaisesRegex(RuntimeError, 'Output differs from source'):
            self.package()
        self.assertFalse(self.output.exists())

    def test_archive_verification_failure_prevents_publication(self):
        verify = packager.verify_archive

        def corrupt_stage(archive, stage):
            (stage / self.asset).write_bytes(b'wrong')
            verify(archive, stage)

        with patch.object(packager, 'verify_archive', side_effect=corrupt_stage):
            with self.assertRaisesRegex(RuntimeError, 'Package archive bytes differ'):
                self.package()
        self.assertFalse(self.output.exists())

    def test_executable_change_prevents_publication(self):
        verify = packager.verify_archive

        def change_build(archive, stage):
            verify(archive, stage)
            (self.build / 'GameEngine.exe').write_bytes(b'rebuilt')

        with patch.object(packager, 'verify_archive', side_effect=change_build):
            with self.assertRaisesRegex(RuntimeError, 'Package executable differs from build'):
                self.package()
        self.assertFalse(self.output.exists())


if __name__ == '__main__':
    unittest.main()
