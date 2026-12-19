"""Exercise local integration preparation against disposable Git repositories."""
from pathlib import Path
import shutil
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from prepare_integration import git, prepare


@unittest.skipUnless(shutil.which('git'), 'Git unavailable')
class PrepareIntegrationTests(unittest.TestCase):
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
        self.base = self.commit('shared.txt', 'base')

    def commit(self, name, content):
        (self.repo / name).write_text(content, encoding='utf-8')
        git(self.repo, 'add', name)
        git(self.repo, 'commit', '-qm', name)
        return git(self.repo, 'rev-parse', 'HEAD')

    def sibling(self, name, content):
        git(self.repo, 'checkout', '--detach', self.base)
        return self.commit(name, content)

    def test_two_siblings_leave_dirty_checkout_and_refs_unchanged(self):
        first = self.sibling('first.txt', 'one')
        second = self.sibling('second.txt', 'two')
        (self.repo / 'shared.txt').write_text('dirty', encoding='utf-8')
        refs = git(self.repo, 'show-ref')
        receipt = prepare(self.repo, self.dest, self.base, [first, second])
        self.assertEqual('one', (self.dest / 'first.txt').read_text())
        self.assertEqual('two', (self.dest / 'second.txt').read_text())
        self.assertEqual('base', (self.dest / 'shared.txt').read_text())
        self.assertEqual('dirty', (self.repo / 'shared.txt').read_text())
        self.assertEqual(second, git(self.repo, 'rev-parse', 'HEAD'))
        self.assertEqual(refs, git(self.repo, 'show-ref'))
        self.assertEqual(receipt['commit'], git(self.dest, 'rev-parse', 'HEAD'))
        for pin in (first, second):
            git(self.dest, 'merge-base', '--is-ancestor', pin, receipt['commit'])

    def test_conflict_creates_no_worktree(self):
        first = self.sibling('shared.txt', 'one')
        second = self.sibling('shared.txt', 'two')
        with self.assertRaisesRegex(RuntimeError, 'merge-tree failed'):
            prepare(self.repo, self.dest, self.base, [first, second])
        self.assertFalse(self.dest.exists())
        self.assertEqual(second, git(self.repo, 'rev-parse', 'HEAD'))

    def test_existing_destination_preserved(self):
        first = self.sibling('first.txt', 'one')
        self.dest.mkdir()
        (self.dest / 'keep').write_text('keep')
        with self.assertRaisesRegex(RuntimeError, 'already exists'):
            prepare(self.repo, self.dest, self.base, [first])
        self.assertEqual('keep', (self.dest / 'keep').read_text())

    def test_missing_or_symbolic_pin_rejected(self):
        for pin in ('HEAD', '0' * 40):
            with self.subTest(pin=pin), self.assertRaises(RuntimeError):
                prepare(self.repo, self.dest, self.base, [pin])
        self.assertFalse(self.dest.exists())

    def test_replaced_commit_rejected_without_changing_refs(self):
        first = self.sibling('first.txt', 'reviewed')
        alternate = self.sibling('first.txt', 'substituted')
        git(self.repo, 'replace', first, alternate)
        refs = git(self.repo, 'show-ref')
        with self.assertRaisesRegex(RuntimeError, 'replacement refs'):
            prepare(self.repo, self.dest, self.base, [first])
        self.assertFalse(self.dest.exists())
        self.assertEqual(refs, git(self.repo, 'show-ref'))
        git(self.repo, 'replace', '-d', first)
        prepare(self.repo, self.dest, self.base, [first])
        self.assertEqual('reviewed', (self.dest / 'first.txt').read_text())

    def test_replaced_blob_rejected_even_without_commit_replacement(self):
        first = self.sibling('first.txt', 'reviewed')
        alternate = self.sibling('first.txt', 'substituted')
        original_blob = git(self.repo, 'rev-parse', first + ':first.txt')
        other_blob = git(self.repo, 'rev-parse', alternate + ':first.txt')
        git(self.repo, 'replace', original_blob, other_blob)
        with self.assertRaisesRegex(RuntimeError, 'replacement refs'):
            prepare(self.repo, self.dest, self.base, [first])
        self.assertFalse(self.dest.exists())

    def test_legacy_graft_file_rejected(self):
        first = self.sibling('first.txt', 'reviewed')
        graft = Path(git(self.repo, 'rev-parse', '--path-format=absolute',
                         '--git-path', 'info/grafts'))
        graft.parent.mkdir(parents=True, exist_ok=True)
        graft.write_text(first + '\n', encoding='utf-8')
        with self.assertRaisesRegex(RuntimeError, 'graft file'):
            prepare(self.repo, self.dest, self.base, [first])
        self.assertFalse(self.dest.exists())
        self.assertEqual(first + '\n', graft.read_text())

    def test_wrong_base_rejected(self):
        first = self.sibling('first.txt', 'one')
        second = self.sibling('second.txt', 'two')
        with self.assertRaisesRegex(RuntimeError, 'not descended'):
            prepare(self.repo, self.dest, first, [second])
        self.assertFalse(self.dest.exists())

    def test_alias_into_source_rejected(self):
        first = self.sibling('first.txt', 'one')
        alias = self.root / 'alias'
        try:
            alias.symlink_to(self.repo, target_is_directory=True)
        except (OSError, NotImplementedError):
            self.skipTest('Directory symlinks unavailable')
        with self.assertRaisesRegex(RuntimeError, 'outside'):
            prepare(self.repo, alias / 'nested', self.base, [first])
        self.assertFalse((self.repo / 'nested').exists())

    def test_duplicate_and_nested_destination_rejected(self):
        first = self.sibling('first.txt', 'one')
        with self.assertRaisesRegex(RuntimeError, 'distinct'):
            prepare(self.repo, self.dest, self.base, [first, first])
        with self.assertRaisesRegex(RuntimeError, 'outside'):
            prepare(self.repo, self.repo / 'nested', self.base, [first])


if __name__ == '__main__':
    unittest.main()
