"""Preserve repository path identity during integration preparation."""
import os
from pathlib import Path
import shutil
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from prepare_integration import git, prepare


@unittest.skipUnless(shutil.which('git'), 'Git unavailable')
class PrepareIntegrationPathTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.repo = self.root / 'source'
        self.repo.mkdir()
        git(self.repo, 'init', '-q')
        git(self.repo, 'config', 'user.name', 'Test')
        git(self.repo, 'config', 'user.email', 'test@example.invalid')
        git(self.repo, 'config', 'commit.gpgsign', 'false')
        git(self.repo, 'commit', '--allow-empty', '-qm', 'base')
        self.base = git(self.repo, 'rev-parse', 'HEAD')
        (self.repo / 'new.txt').write_text('candidate', encoding='utf-8')
        git(self.repo, 'add', 'new.txt')
        git(self.repo, 'commit', '-qm', 'child')
        self.child = git(self.repo, 'rev-parse', 'HEAD')

    def verify_candidate(self, source):
        destination = self.root / 'candidate'
        receipt = prepare(source, destination, self.base, [self.child])
        self.assertEqual(receipt['tree'], git(destination, 'rev-parse', 'HEAD^{tree}'))
        self.assertEqual('candidate', (destination / 'new.txt').read_text(encoding='utf-8'))
        # Read the administrative pointer without stripping path whitespace.
        pointer = (destination / '.git').read_bytes()
        self.assertTrue(pointer.startswith(b'gitdir: '))
        admin = Path(os.fsdecode(pointer[len(b'gitdir: '):].removesuffix(b'\n')))
        self.assertTrue(admin.resolve().is_relative_to((source / '.git').resolve()))
        self.assertEqual(self.child, git(source, 'rev-parse', 'HEAD'))

    @unittest.skipIf(os.name == 'nt', 'Windows disallows trailing spaces in ordinary paths')
    def test_trailing_space_does_not_select_identical_neighbor(self):
        source = self.root / 'source '
        shutil.copytree(self.repo, source)
        before = git(self.repo, 'worktree', 'list', '--porcelain', '-z')
        self.verify_candidate(source)
        self.assertEqual(before, git(self.repo, 'worktree', 'list', '--porcelain', '-z'))

    @unittest.skipIf(os.name == 'nt', 'Windows disallows control characters in paths')
    def test_carriage_return_and_trailing_newline_in_source(self):
        source = self.root / 'source\rwith\nnewline\n'
        self.repo.rename(source)
        self.verify_candidate(source)

    @unittest.skipIf(os.name == 'nt', 'POSIX byte paths only')
    def test_non_utf8_source_path(self):
        source = self.root / os.fsdecode(b'source-\xff')
        self.repo.rename(source)
        self.verify_candidate(source)

    def test_ordinary_source_path(self):
        self.verify_candidate(self.repo)


if __name__ == '__main__':
    unittest.main()
