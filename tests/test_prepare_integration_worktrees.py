"""Keep review destinations outside every registered checkout."""
import os
from pathlib import Path
import shutil
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from prepare_integration import git, prepare


@unittest.skipUnless(shutil.which('git'), 'Git unavailable')
class PrepareIntegrationWorktreeTests(unittest.TestCase):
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
        self.linked = self.root / 'linked checkout'
        git(self.repo, 'worktree', 'add', '--detach', str(self.linked), self.base)
        (self.linked / 'local.txt').write_text('untracked', encoding='utf-8')

    def reject_nested(self, source, destination):
        before = git(self.repo, 'worktree', 'list', '--porcelain', '-z')
        refs = git(self.repo, 'show-ref')
        status = git(self.linked, 'status', '--porcelain')
        with self.assertRaisesRegex(RuntimeError, 'outside'):
            prepare(source, destination, self.base, [self.child])
        self.assertFalse(destination.exists())
        self.assertEqual(before, git(self.repo, 'worktree', 'list', '--porcelain', '-z'))
        self.assertEqual(refs, git(self.repo, 'show-ref'))
        self.assertEqual(status, git(self.linked, 'status', '--porcelain'))
        self.assertEqual('untracked', (self.linked / 'local.txt').read_text(encoding='utf-8'))

    def test_main_to_linked_checkout_rejected(self):
        self.reject_nested(self.repo, self.linked / 'nested')

    def test_linked_to_main_checkout_rejected(self):
        self.reject_nested(self.linked, self.repo / 'nested')

    def test_symlink_into_linked_checkout_rejected(self):
        alias = self.root / 'alias'
        try:
            alias.symlink_to(self.linked, target_is_directory=True)
        except (OSError, NotImplementedError):
            self.skipTest('Directory symlinks unavailable')
        self.reject_nested(self.repo, alias / 'nested')

    @unittest.skipIf(os.name == 'nt', 'Windows disallows control characters in paths')
    def test_control_characters_in_worktree_path(self):
        unusual = self.root / 'line\nwith\rreturn'
        git(self.repo, 'worktree', 'add', '--detach', str(unusual), self.base)
        self.reject_nested(self.repo, unusual / 'nested')

    def test_external_destination_still_works_from_linked_checkout(self):
        destination = self.root / 'external candidate'
        receipt = prepare(self.linked, destination, self.base, [self.child])
        self.assertEqual(receipt['tree'], git(destination, 'rev-parse', 'HEAD^{tree}'))
        self.assertEqual('candidate', (destination / 'new.txt').read_text(encoding='utf-8'))
        self.assertEqual('', git(destination, 'status', '--porcelain'))
        self.assertEqual(self.base, git(self.linked, 'rev-parse', 'HEAD'))
        self.assertEqual(self.child, git(self.repo, 'rev-parse', 'HEAD'))
        self.assertEqual('untracked', (self.linked / 'local.txt').read_text(encoding='utf-8'))


if __name__ == '__main__':
    unittest.main()
