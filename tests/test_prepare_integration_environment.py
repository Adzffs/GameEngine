"""Check the integration preparer's repository environment boundary with real Git."""
import os
from pathlib import Path
import shutil
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from prepare_integration import git, prepare


@unittest.skipUnless(shutil.which('git'), 'Git unavailable')
class PrepareIntegrationEnvironmentTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.repo = self.root / 'source'
        self.repo.mkdir()
        self.dest = self.root / 'candidate'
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

    def test_redirected_repository_rejected_before_worktree_creation(self):
        other = self.root / 'other'
        git(self.root, 'clone', '-q', str(self.repo), str(other))
        before = git(other, 'worktree', 'list', '--porcelain')
        with patch.dict(os.environ, {'GIT_DIR': str(other / '.git'),
                                     'GIT_WORK_TREE': str(other)}):
            with self.assertRaisesRegex(RuntimeError, 'repository-local Git environment.*GIT_DIR.*GIT_WORK_TREE'):
                prepare(self.repo, self.dest, self.base, [self.child])
        self.assertFalse(self.dest.exists())
        self.assertEqual(before, git(other, 'worktree', 'list', '--porcelain'))

    def test_alternate_index_rejected_even_when_empty(self):
        for value in ('', str(self.root / 'alternate-index')):
            with self.subTest(value=value), patch.dict(os.environ, {'GIT_INDEX_FILE': value}):
                with self.assertRaisesRegex(RuntimeError, 'repository-local Git environment.*GIT_INDEX_FILE'):
                    prepare(self.repo, self.dest, self.base, [self.child])
                self.assertFalse(self.dest.exists())

    def test_nonlocal_editor_setting_preserved(self):
        with patch.dict(os.environ, {'GIT_EDITOR': 'false'}):
            receipt = prepare(self.repo, self.dest, self.base, [self.child])
            self.assertEqual('false', os.environ['GIT_EDITOR'])
        self.assertEqual(receipt['tree'], git(self.dest, 'rev-parse', 'HEAD^{tree}'))
        self.assertEqual('candidate', (self.dest / 'new.txt').read_text(encoding='utf-8'))


if __name__ == '__main__':
    unittest.main()
