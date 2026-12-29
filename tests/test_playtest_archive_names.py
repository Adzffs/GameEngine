"""Exercise archive member name identity using real ZIP bytes."""
from pathlib import Path
import sys
import tempfile
import unittest
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from playtest_archive import verify_archive


class PlaytestArchiveNameTests(unittest.TestCase):
    def test_exact_and_nul_truncated_member(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            stage = root / 'stage'
            stage.mkdir()
            name = 'GameEngine.exe'
            payload = b'executable fixture'
            (stage / name).write_bytes(payload)
            archive = root / 'candidate.zip'
            with ZipFile(archive, 'w') as zipped:
                zipped.writestr(name, payload)
            verify_archive(archive, stage)

            # Patch equal-length names in both local and central headers;
            # ZipFile's own writer would silently truncate the NUL.
            alias = name + '!suffix'
            with ZipFile(archive, 'w') as zipped:
                zipped.writestr(alias, payload)
            data = archive.read_bytes()
            self.assertEqual(data.count(alias.encode('ascii')), 2)
            archive.write_bytes(data.replace(alias.encode('ascii'),
                                             (name + '\0suffix').encode('ascii')))
            with ZipFile(archive) as zipped:
                self.assertEqual(zipped.namelist(), [name])
                self.assertIsNone(zipped.testzip())
            with self.assertRaisesRegex(RuntimeError, 'Noncanonical archive member name'):
                verify_archive(archive, stage)


if __name__ == '__main__':
    unittest.main()
