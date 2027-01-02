"""Prepare a detached, local-only review worktree from exact Git commits."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile


def git(repo, *args):
    result = subprocess.run(['git', '--no-replace-objects', '-C', str(repo), *args], text=True,
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if result.returncode:
        raise RuntimeError(f'git {args[0]} failed ({result.returncode}):\n'
                           f'{result.stdout}{result.stderr}')
    return result.stdout.strip()


def git_path(repo, *args):
    # Git emits a single raw path followed by LF. Remove only that delimiter;
    # text mode and strip() can silently change the repository being selected.
    result = subprocess.run(['git', '--no-replace-objects', '-C', str(repo),
                             'rev-parse', *args], stdout=subprocess.PIPE,
                            stderr=subprocess.PIPE)
    if result.returncode:
        raise RuntimeError('Cannot resolve Git path: ' + os.fsdecode(result.stderr))
    if not result.stdout.endswith(b'\n'):
        raise RuntimeError('Missing Git path terminator')
    path = Path(os.fsdecode(result.stdout[:-1]))
    if not path.is_absolute():
        raise RuntimeError('Expected an absolute Git path')
    return path


def reject_git_overrides(repo):
    # Discover Git's repository-local environment keys without inheriting them.
    # In particular, GIT_DIR/GIT_WORK_TREE can redirect the requested checkout.
    env = {key: value for key, value in os.environ.items() if not key.startswith('GIT_')}
    result = subprocess.run(['git', 'rev-parse', '--local-env-vars'], cwd=repo, env=env,
                            text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if result.returncode:
        raise RuntimeError(f'Cannot discover repository-local Git environment: {result.stderr}')
    inherited = sorted(set(result.stdout.splitlines()).intersection(os.environ))
    if inherited:
        raise RuntimeError('Unset repository-local Git environment variables: ' + ', '.join(inherited))


def reject_registered_worktree_destination(repo, destination):
    # Use the NUL-delimited byte format: text-mode newline translation can
    # change legal POSIX path names, and quoted porcelain paths are ambiguous.
    result = subprocess.run(['git', '--no-replace-objects', '-C', str(repo),
                             'worktree', 'list', '--porcelain', '-z'],
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if result.returncode:
        raise RuntimeError('Cannot list registered Git worktrees: ' +
                           os.fsdecode(result.stderr))
    common_dir = git_path(repo, '--path-format=absolute', '--git-common-dir').resolve()
    source_git_dir = git_path(repo, '--absolute-git-dir').resolve()
    if destination.is_relative_to(common_dir):
        raise RuntimeError('Choose a destination outside Git metadata')
    for index, record in enumerate(result.stdout.split(b'\0\0')):
        if not record:
            continue
        fields = record.split(b'\0')
        field = fields[0]
        if not field.startswith(b'worktree '):
            raise RuntimeError('Unexpected Git worktree list record')
        root = Path(os.fsdecode(field[len(b'worktree '):]))
        if not root.is_absolute():
            raise RuntimeError('Expected an absolute registered Git worktree path')
        root = root.resolve()
        # With --separate-git-dir, Git can report the metadata directory instead
        # of the main checkout. From a linked checkout, refuse an unidentified
        # main root rather than risk writing into someone else's working tree.
        if index == 0 and b'bare' not in fields and source_git_dir != common_dir:
            message = 'Cannot identify main Git worktree; use the main checkout or a clean review clone'
            try:
                main_root = git_path(root, '--show-toplevel').resolve()
                main_git_dir = git_path(root, '--absolute-git-dir').resolve()
            except (OSError, RuntimeError) as error:
                raise RuntimeError(message) from error
            if main_root != root or main_git_dir != common_dir:
                raise RuntimeError(message)
        if destination.is_relative_to(root):
            raise RuntimeError(f'Choose a destination outside every registered worktree: {root}')


def prepare(repo, destination, base, children, expected_tree=None):
    """Merge sibling commits without touching the active checkout or remote refs."""
    reject_git_overrides(repo)
    original_git_dir = git_path(repo, '--absolute-git-dir')
    repo = git_path(repo, '--show-toplevel').resolve()
    if not original_git_dir.samefile(git_path(repo, '--absolute-git-dir')):
        raise RuntimeError('Resolved checkout has a different Git directory')
    # Exact pins must also mean the same thing to subsequent ordinary Git commands.
    # Refuse local history/object overrides rather than removing the user's refs.
    if git(repo, 'replace', '--list'):
        raise RuntimeError('Repository has replacement refs; use a clean review clone')
    graft = git_path(repo, '--path-format=absolute', '--git-path', 'info/grafts')
    if os.path.lexists(graft):
        raise RuntimeError('Repository has a legacy graft file; use a clean review clone')
    # Git copies sparse-checkout settings into newly linked worktrees.
    # An exact tree ID alone does not prove every tracked file is materialized.
    if git(repo, 'config', '--bool', '--default', 'false', '--get', 'core.sparseCheckout') == 'true':
        raise RuntimeError('Repository uses sparse checkout; use a full review clone')
    destination = Path(os.path.abspath(destination))
    if os.path.lexists(destination):
        raise RuntimeError(f'Destination already exists: {destination}')
    destination = destination.resolve()
    if destination.is_relative_to(repo):
        raise RuntimeError('Choose a destination outside the source checkout')
    reject_registered_worktree_destination(repo, destination)
    if expected_tree is not None and not re.fullmatch(r'[0-9a-f]{40}', expected_tree):
        raise RuntimeError(f'Expected a full SHA-1 tree ID: {expected_tree}')
    pins = [base, *children]
    if not children or len(set(pins)) != len(pins):
        raise RuntimeError('Supply distinct base and child commits')
    for pin in pins:
        if not re.fullmatch(r'[0-9a-f]{40}', pin):
            raise RuntimeError(f'Expected a full SHA-1 commit ID: {pin}')
        if git(repo, 'cat-file', '-t', pin) != 'commit':
            raise RuntimeError(f'Not a commit: {pin}')
    for child in children:
        if git(repo, 'merge-base', base, child) != base:
            raise RuntimeError(f'Child is not descended from pinned base: {child}')
    current = base
    for child in children:
        # Git >= 2.38: real three-way merge, with no index/worktree edits.
        tree = git(repo, 'merge-tree', '--write-tree', current, child)
        if not re.fullmatch(r'[0-9a-f]{40}', tree):
            raise RuntimeError(f'Unexpected merge-tree output: {tree}')
        current = git(repo, '-c', 'user.name=Embervale local review',
                      '-c', 'user.email=review@example.invalid',
                      '-c', 'commit.gpgsign=false', 'commit-tree', tree,
                      '-p', current, '-p', child, '-m', f'Local review: {child}')
    actual_tree = git(repo, 'rev-parse', current + '^{tree}')
    if expected_tree is not None and actual_tree != expected_tree:
        raise RuntimeError(f'Combined tree mismatch: expected {expected_tree}, got {actual_tree}')
    # Only create a worktree after every merge succeeds. Never push or merge refs.
    # worktree add runs post-checkout by default. Isolate this command from
    # local hooks without changing repository configuration or hook files.
    with tempfile.TemporaryDirectory(prefix='embervale-no-hooks-') as hooks:
        git(repo, '-c', f'core.hooksPath={Path(hooks).resolve()}',
            'worktree', 'add', '--detach', str(destination), current)
    return {'base': base, 'children': children, 'commit': current,
            'tree': actual_tree,
            'worktree': str(destination)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('repo', type=Path)
    parser.add_argument('destination', type=Path)
    parser.add_argument('base')
    parser.add_argument('children', nargs='+')
    parser.add_argument('--expected-tree', help='Require this reviewed tree before checkout')
    args = parser.parse_args()
    try:
        print(json.dumps(prepare(args.repo, args.destination, args.base, args.children,
                                 args.expected_tree), indent=2))
    except (OSError, RuntimeError) as error:
        parser.exit(1, f'{error}\n')


if __name__ == '__main__':
    main()
