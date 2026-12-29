import tempfile, sys, unittest, subprocess, json
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from prepare_integration import git, prepare

class TreeChecks(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.repo = self.root / 'source'
        self.repo.mkdir()
        git(self.repo, 'init', '-q')
        git(self.repo, 'config', 'user.name', 'Test')
        git(self.repo, 'config', 'user.email', 'test@example.invalid')
        self.base = self.commit('shared.txt', 'base')
        self.first = self.sibling('first.txt', 'one')
        self.second = self.sibling('second.txt', 'two')
        self.dest = self.root / 'candidate'
    def commit(self, name, content):
        (self.repo / name).write_text(content, encoding='utf-8')
        git(self.repo, 'add', name)
        git(self.repo, 'commit', '-qm', name)
        return git(self.repo, 'rev-parse', 'HEAD')
    def sibling(self, name, content):
        git(self.repo, 'checkout', '--detach', self.base)
        return self.commit(name, content)
    def test_expected_tree_matches_disjoint_siblings(self):
        # Independently construct the expected tree from both files, not prepare().
        git(self.repo, 'checkout', '--detach', self.first)
        combined = self.commit('second.txt', 'two')
        expected = git(self.repo, 'rev-parse', combined + '^{tree}')
        receipt = prepare(self.repo, self.dest, self.base, [self.first, self.second], expected)
        self.assertEqual(expected, receipt['tree'])
        self.assertEqual(expected, git(self.dest, 'rev-parse', 'HEAD^{tree}'))
    def test_expected_tree_mismatch_preserves_source_and_destination(self):
        expected = git(self.repo, 'rev-parse', self.base + '^{tree}')
        refs = git(self.repo, 'show-ref')
        with self.assertRaisesRegex(RuntimeError, 'Combined tree mismatch'):
            prepare(self.repo, self.dest, self.base, [self.first, self.second], expected)
        self.assertFalse(self.dest.exists())
        self.assertEqual(self.second, git(self.repo, 'rev-parse', 'HEAD'))
        self.assertEqual(refs, git(self.repo, 'show-ref'))
    def test_malformed_expected_tree_rejected(self):
        with self.assertRaisesRegex(RuntimeError, 'full SHA-1 tree ID'):
            prepare(self.repo, self.dest, self.base, [self.first], 'HEAD')
        self.assertFalse(self.dest.exists())
    def test_cli_expected_tree(self):
        expected = git(self.repo, 'rev-parse', self.first + '^{tree}')
        run = subprocess.run([sys.executable, str(Path(__file__).resolve().parents[1] / 'tools' / 'prepare_integration.py'), str(self.repo), str(self.dest), self.base, self.first, '--expected-tree', expected], check=True, capture_output=True, text=True)
        self.assertEqual(expected, json.loads(run.stdout)['tree'])
