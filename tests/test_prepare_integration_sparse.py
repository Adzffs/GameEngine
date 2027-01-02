"""Prevent a full review receipt from describing a sparse checkout."""
from pathlib import Path
import shutil
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from prepare_integration import git, prepare


@unittest.skipUnless(shutil.which('git'), 'Git unavailable')
class PrepareIntegrationSparseTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.repo = self.root / 'source'
        self.dest = self.root / 'candidate'
        self.repo.mkdir()
        git(self.repo, 'init', '-q')
        git(self.repo, 'config', 'user.name', 'Test')
        git(self.repo, 'config', 'user.email', 'test@example.invalid')
        git(self.repo, 'config', 'commit.gpgsign', 'false')
        git(self.repo, 'commit', '--allow-empty', '-qm', 'base')
        self.base = git(self.repo, 'rev-parse', 'HEAD')
        for name in ('src', 'tests'):
            (self.repo / name).mkdir()
            (self.repo / name / 'fixture.txt').write_text(name, encoding='utf-8')
        git(self.repo, 'add', '.')
        git(self.repo, 'commit', '-qm', 'child')
        self.child = git(self.repo, 'rev-parse', 'HEAD')

    def reject_sparse(self, source):
        before = git(self.repo, 'worktree', 'list', '--porcelain', '-z')
        refs = git(self.repo, 'show-ref')
        index = git(source, 'ls-files', '-v', '-z')
        config = git(source, 'config', '--list', '--show-origin')
        with self.assertRaisesRegex(RuntimeError, 'sparse checkout'):
            prepare(source, self.dest, self.base, [self.child])
        self.assertFalse(self.dest.exists())
        self.assertEqual(before, git(self.repo, 'worktree', 'list', '--porcelain', '-z'))
        self.assertEqual(refs, git(self.repo, 'show-ref'))
        self.assertEqual(index, git(source, 'ls-files', '-v', '-z'))
        self.assertEqual(config, git(source, 'config', '--list', '--show-origin'))
        self.assertFalse((source / 'tests' / 'fixture.txt').exists())

    def test_sparse_main_checkout_rejected(self):
        git(self.repo, 'sparse-checkout', 'set', '--cone', 'src')
        self.reject_sparse(self.repo)

    def test_sparse_linked_checkout_rejected(self):
        linked = self.root / 'linked'
        git(self.repo, 'worktree', 'add', '--detach', str(linked), self.child)
        git(linked, 'sparse-checkout', 'set', '--cone', 'src')
        self.reject_sparse(linked)
        self.assertTrue((self.repo / 'tests' / 'fixture.txt').is_file())

    def test_full_checkout_with_sparse_sibling_still_works(self):
        linked = self.root / 'linked'
        git(self.repo, 'worktree', 'add', '--detach', str(linked), self.child)
        git(linked, 'sparse-checkout', 'set', '--cone', 'src')
        receipt = prepare(self.repo, self.dest, self.base, [self.child])
        self.assertEqual(receipt['tree'], git(self.dest, 'rev-parse', 'HEAD^{tree}'))
        self.assertEqual('tests', (self.dest / 'tests' / 'fixture.txt').read_text())
        self.assertFalse((linked / 'tests' / 'fixture.txt').exists())

    def test_explicitly_disabled_sparse_checkout_still_works(self):
        git(self.repo, 'sparse-checkout', 'set', '--cone', 'src')
        git(self.repo, 'sparse-checkout', 'disable')
        receipt = prepare(self.repo, self.dest, self.base, [self.child])
        self.assertEqual(receipt['tree'], git(self.dest, 'rev-parse', 'HEAD^{tree}'))
        self.assertEqual('tests', (self.dest / 'tests' / 'fixture.txt').read_text())


if __name__ == '__main__':
    unittest.main()
