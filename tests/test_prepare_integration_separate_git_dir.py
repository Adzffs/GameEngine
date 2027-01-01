"""Protect a main checkout whose Git metadata lives elsewhere."""
from pathlib import Path
import shutil
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from prepare_integration import git, prepare


@unittest.skipUnless(shutil.which('git'), 'Git unavailable')
class PrepareIntegrationSeparateGitDirTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.repo = self.root / 'source'
        self.metadata = self.root / 'metadata'
        self.repo.mkdir()
        git(self.repo, 'init', '-q', '--separate-git-dir', str(self.metadata))
        git(self.repo, 'config', 'user.name', 'Test')
        git(self.repo, 'config', 'user.email', 'test@example.invalid')
        git(self.repo, 'config', 'commit.gpgsign', 'false')
        git(self.repo, 'commit', '--allow-empty', '-qm', 'base')
        self.base = git(self.repo, 'rev-parse', 'HEAD')
        (self.repo / 'new.txt').write_text('candidate', encoding='utf-8')
        git(self.repo, 'add', 'new.txt')
        git(self.repo, 'commit', '-qm', 'child')
        self.child = git(self.repo, 'rev-parse', 'HEAD')
        self.linked = self.root / 'linked'
        git(self.repo, 'worktree', 'add', '--detach', str(self.linked), self.base)

    def test_linked_source_cannot_nest_in_unidentified_main(self):
        destination = self.repo / 'nested'
        before = git(self.repo, 'worktree', 'list', '--porcelain', '-z')
        refs = git(self.repo, 'show-ref')
        with self.assertRaisesRegex(RuntimeError, 'Cannot identify main Git worktree'):
            prepare(self.linked, destination, self.base, [self.child])
        self.assertFalse(destination.exists())
        self.assertEqual('', git(self.repo, 'status', '--porcelain'))
        self.assertEqual(before, git(self.repo, 'worktree', 'list', '--porcelain', '-z'))
        self.assertEqual(refs, git(self.repo, 'show-ref'))

    def test_linked_source_requires_known_main_even_for_external_destination(self):
        destination = self.root / 'external'
        with self.assertRaisesRegex(RuntimeError, 'Cannot identify main Git worktree'):
            prepare(self.linked, destination, self.base, [self.child])
        self.assertFalse(destination.exists())

    def test_explicit_main_source_allows_external_destination(self):
        destination = self.root / 'external'
        receipt = prepare(self.repo, destination, self.base, [self.child])
        self.assertEqual(receipt['tree'], git(destination, 'rev-parse', 'HEAD^{tree}'))
        self.assertEqual('candidate', (destination / 'new.txt').read_text(encoding='utf-8'))
        self.assertEqual('', git(self.repo, 'status', '--porcelain'))

    def test_metadata_destination_rejected(self):
        destination = self.metadata / 'nested'
        with self.assertRaisesRegex(RuntimeError, 'outside'):
            prepare(self.repo, destination, self.base, [self.child])
        self.assertFalse(destination.exists())


if __name__ == '__main__':
    unittest.main()
