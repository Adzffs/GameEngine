"""Exercise late parent updates against a diverged serial review stack."""
from pathlib import Path
import shutil
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from prepare_integration import git, prepare


@unittest.skipUnless(shutil.which('git'), 'Git unavailable')
class PrepareIntegrationStackTests(unittest.TestCase):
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
        self.original = {'audio.txt': 'old audio', 'studio.txt': 'old studio',
                         'reward.txt': 'old reward', 'keep.txt': 'keep'}
        self.base = self.commit(self.original, 'base')

    def commit(self, files, message):
        for name, content in files.items():
            (self.repo / name).write_text(content, encoding='utf-8')
        git(self.repo, 'add', '--', *files)
        git(self.repo, 'commit', '-qm', message)
        return git(self.repo, 'rev-parse', 'HEAD')

    def branch(self, parent, files, message):
        git(self.repo, 'checkout', '--detach', parent)
        return self.commit(files, message)

    def test_late_parent_updates_preserve_leaf_and_histories(self):
        audio_parent = self.branch(self.base, {'catalogue.txt': 'catalogue'}, 'audio parent')
        studio_parent = self.branch(audio_parent, {'editor.txt': 'editor'}, 'studio parent')
        leaf = self.branch(studio_parent, {'map.txt': 'bounds'}, 'serial leaf')
        audio = self.branch(audio_parent, {'audio.txt': 'new audio'}, 'late audio')
        studio = self.branch(studio_parent, {'studio.txt': 'new studio'}, 'late studio')
        reward = self.branch(self.base, {'reward.txt': 'new reward'}, 'independent reward')
        # Independently author the expected complete tree; do not derive it by
        # invoking the merge algorithm under test.
        expected = dict(self.original, **{'audio.txt': 'new audio',
                        'studio.txt': 'new studio', 'reward.txt': 'new reward',
                        'catalogue.txt': 'catalogue', 'editor.txt': 'editor',
                        'map.txt': 'bounds'})
        exact = self.branch(self.base, expected, 'expected content')
        expected_tree = git(self.repo, 'rev-parse', exact + '^{tree}')
        git(self.repo, 'checkout', '--detach', leaf)
        (self.repo / 'keep.txt').write_text('dirty', encoding='utf-8')
        (self.repo / 'local.txt').write_text('untracked', encoding='utf-8')
        refs = git(self.repo, 'show-ref')
        status = git(self.repo, 'status', '--porcelain')
        pins = [leaf, audio, studio, reward]
        receipt = prepare(self.repo, self.dest, self.base, pins, expected_tree)
        self.assertEqual(expected_tree, receipt['tree'])
        self.assertEqual(pins, receipt['children'])
        self.assertEqual(expected_tree, git(self.dest, 'rev-parse', 'HEAD^{tree}'))
        self.assertEqual(receipt['commit'], git(self.dest, 'rev-parse', 'HEAD'))
        self.assertEqual('', git(self.dest, 'status', '--porcelain'))
        self.assertEqual(sorted(expected), sorted(git(self.dest, 'ls-files').splitlines()))
        for name, content in expected.items():
            self.assertEqual(content, (self.dest / name).read_text(encoding='utf-8'))
        for pin in pins:
            git(self.dest, 'merge-base', '--is-ancestor', pin, receipt['commit'])
        self.assertEqual(leaf, git(self.repo, 'rev-parse', 'HEAD'))
        self.assertEqual(refs, git(self.repo, 'show-ref'))
        self.assertEqual(status, git(self.repo, 'status', '--porcelain'))
        self.assertEqual('dirty', (self.repo / 'keep.txt').read_text(encoding='utf-8'))
        self.assertEqual('untracked', (self.repo / 'local.txt').read_text(encoding='utf-8'))

    def test_stale_expected_tree_creates_no_worktree(self):
        parent = self.branch(self.base, {'catalogue.txt': 'catalogue'}, 'parent')
        leaf = self.branch(parent, {'map.txt': 'bounds'}, 'leaf')
        late = self.branch(parent, {'audio.txt': 'new audio'}, 'late update')
        stale_tree = git(self.repo, 'rev-parse', leaf + '^{tree}')
        before = git(self.repo, 'worktree', 'list', '--porcelain')
        refs = git(self.repo, 'show-ref')
        with self.assertRaisesRegex(RuntimeError, 'Combined tree mismatch'):
            prepare(self.repo, self.dest, self.base, [leaf, late], stale_tree)
        self.assertFalse(self.dest.exists())
        self.assertEqual(before, git(self.repo, 'worktree', 'list', '--porcelain'))
        self.assertEqual(refs, git(self.repo, 'show-ref'))
        self.assertEqual(late, git(self.repo, 'rev-parse', 'HEAD'))

    def test_late_conflict_creates_no_worktree(self):
        parent = self.branch(self.base, {'catalogue.txt': 'catalogue'}, 'parent')
        leaf = self.branch(parent, {'audio.txt': 'leaf audio'}, 'leaf')
        late = self.branch(parent, {'audio.txt': 'parent audio'}, 'late update')
        before = git(self.repo, 'worktree', 'list', '--porcelain')
        refs = git(self.repo, 'show-ref')
        with self.assertRaisesRegex(RuntimeError, 'merge-tree failed'):
            prepare(self.repo, self.dest, self.base, [leaf, late])
        self.assertFalse(self.dest.exists())
        self.assertEqual(before, git(self.repo, 'worktree', 'list', '--porcelain'))
        self.assertEqual(refs, git(self.repo, 'show-ref'))
        self.assertEqual(late, git(self.repo, 'rev-parse', 'HEAD'))


if __name__ == '__main__':
    unittest.main()
