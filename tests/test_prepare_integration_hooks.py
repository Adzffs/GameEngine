"""A review checkout must not execute the source repository's checkout hooks."""
from pathlib import Path
import shutil
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from prepare_integration import git, prepare


@unittest.skipUnless(shutil.which('git'), 'Git unavailable')
class PrepareIntegrationHookTests(unittest.TestCase):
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
        (self.repo / 'candidate.txt').write_text('candidate', encoding='utf-8')
        git(self.repo, 'add', 'candidate.txt')
        git(self.repo, 'commit', '-qm', 'child')
        self.child = git(self.repo, 'rev-parse', 'HEAD')

    def check_hook(self, custom, failing):
        hooks = self.root / 'custom hooks' if custom else self.repo / '.git' / 'hooks'
        hooks.mkdir(exist_ok=True)
        if custom:
            git(self.repo, 'config', 'core.hooksPath', str(hooks))
        hook = hooks / 'post-checkout'
        hook.write_bytes(b'#!/bin/sh\nprintf ran > hook-ran\n' +
                         (b'exit 17\n' if failing else b'exit 0\n'))
        hook.chmod(0o755)
        before_config = (self.repo / '.git' / 'config').read_bytes()
        before_refs = git(self.repo, 'show-ref')
        # Positive control: ordinary checkout actually invokes this hook.
        control = self.root / 'ordinary checkout'
        if failing:
            with self.assertRaisesRegex(RuntimeError, 'worktree failed'):
                git(self.repo, 'worktree', 'add', '--detach', str(control), self.child)
        else:
            git(self.repo, 'worktree', 'add', '--detach', str(control), self.child)
        self.assertEqual('ran', (control / 'hook-ran').read_text(encoding='utf-8'))
        git(self.repo, 'worktree', 'remove', '--force', str(control))
        destination = self.root / 'review checkout'
        receipt = prepare(self.repo, destination, self.base, [self.child],
                          git(self.repo, 'rev-parse', self.child + '^{tree}'))
        self.assertFalse((destination / 'hook-ran').exists())
        self.assertEqual('', git(destination, 'status', '--porcelain'))
        self.assertEqual(receipt['tree'], git(destination, 'rev-parse', 'HEAD^{tree}'))
        self.assertEqual('candidate', (destination / 'candidate.txt').read_text(encoding='utf-8'))
        self.assertEqual(before_config, (self.repo / '.git' / 'config').read_bytes())
        self.assertEqual(before_refs, git(self.repo, 'show-ref'))
        self.assertEqual('', git(self.repo, 'status', '--porcelain'))
        self.assertTrue(hook.exists())

    def test_default_checkout_hook_is_not_run(self):
        self.check_hook(custom=False, failing=False)

    def test_custom_checkout_hook_is_not_run(self):
        self.check_hook(custom=True, failing=False)

    def test_failing_checkout_hook_cannot_abort_review(self):
        self.check_hook(custom=True, failing=True)


if __name__ == '__main__':
    unittest.main()
