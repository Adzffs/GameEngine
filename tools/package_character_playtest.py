"""Package the Windows UCRT64 River Crossing client in a fresh directory."""
import argparse
import json
import os
from hashlib import sha256
from pathlib import Path
import re
import shutil
import stat
import subprocess
import tempfile
from zipfile import ZipFile, ZIP_DEFLATED

from playtest_archive import validate_windows_paths, verify_archive

ROOT = Path(__file__).resolve().parents[1]
WORLD = Path('content/worlds/river-crossing.blockout.json')
GUIDE = """Embervale  /  River Crossing
Windows playtest

Extract the entire ZIP into a new writable folder. Upgrading? Close both
games and copy the entire old saves folder into the new folder first.
Keep your original folder until you have checked your character.

GameEngine.exe or Play Embervale.cmd
    Choose a local slot. Slot 01 uses saves/river-crossing.save, including
    characters from earlier playtests. Slots 02 and 03 have separate files.
    Select New character in an empty slot or Continue to play a saved one.
    Creating a character saves it immediately. Esc in appearance keeps
    its current outfit. F4 opens appearance again while you play.
    Click the buttons, or use 1-3 for slots, arrows to move and Enter to
    choose. R opens recovery. F5 refreshes the list. Esc goes back or exits.

Temporary play
    Fresh playtest.cmd or Try without saving in the menu starts a fresh
    temporary character with normal progression and appearance controls.
    Try without saving.cmd is the separate equipment test with a shield.
    F7 switches trouser length in that test. Neither mode saves progress.

Getting started
    Right-click Mara and talk. Accept Gathering Basics and Mining Basics
    before gathering for quest credit. H opens your current plan. One
    normal Log covers the sword, ten gathered for Mara earn her reward.
    Keep two bag slots free for the first Mossling's loot.

Appearance
    Use the arrows or on-screen controls. Q and E turn the character.
    Space cycles through previews. Home restores preview defaults.
    Enter applies. Esc cancels. The game continues while you edit.

Keeping your character
    Applying a saved look writes it immediately. Progress saves periodically
    and on normal exit. Keep each .save and .save.look together. A missing
    look uses the default outfit. An unreadable look stays protected.
    Close the other window if a slot is busy. A .lock file can stay on disk.
    If progress changed outside the game, choose Save a copy and exit.
    That action saves gameplay separately. Appearance stays in the original.

Recover or Recover Embervale.cmd
    First back up the entire saves folder with the game closed. Keep all
    .bak, .tmp, .retained, .look and .look.pending files. Restore and
    continue uses a validated backup in the original slot. For a separate
    copy, open Recover, select the slot and choose a readable source.
    An interrupted write may be incomplete. Check your items and quests.
    Select Recovered slot to play the verified copy. Return to Recover
    to resume it later. The original slot remains separate.
"""


def launcher(options):
    return ('@echo off\nsetlocal\ncd /d "%~dp0" || exit /b 1\n'
            f'"%~dp0GameEngine.exe" {options}\n'
            'if errorlevel 1 (\n  echo Could not start or save Embervale. See the message above.\n'
            '  pause\n  exit /b 1\n)\n').replace('\n', '\r\n').encode('ascii')


# Match the named CMake runtime batches; never sweep up historical art.
WORLD_BATCHES = ('forest', 'cast', 'environment', 'service', 'building',
                 'variation', 'woodcutting', 'mining', 'melee')
AUDIO_NAMES = ('wood-1', 'wood-2', 'stone-1', 'stone-2', 'swing-1',
               'heavy-swing-1', 'hit-1', 'hit-2', 'block-1', 'miss-1',
               'gather-1', 'craft-1', 'equip-1', 'inventory-1', 'eat-1')
FACINGS = ('south', 'west', 'east', 'north', 'south-west', 'south-east',
           'north-west', 'north-east')


def expected_runtime_assets(root):
    """Resolve the selected manifests, including the south layer's shared files."""
    root = root.resolve()
    assets = root / 'assets/embervale'
    expected = set()

    def add(folder, name, boundary, suffix):
        path = Path(os.path.normpath(folder / name))
        if (not path.is_relative_to(boundary) or path.suffix != suffix
                or not path.resolve().is_relative_to(boundary.resolve())
                or path.is_symlink() or not path.is_file()):
            raise RuntimeError(f'Invalid runtime asset: {path}')
        relative = path.relative_to(root)
        if relative in expected:
            raise RuntimeError(f'Duplicate runtime asset: {relative}')
        expected.add(relative)

    for batch in WORLD_BATCHES:
        folder = assets / (batch + '-pilot')
        manifest = json.loads((folder / 'manifest.json').read_text(encoding='utf-8'))
        for image in manifest['images'].values():
            add(folder, image['image'], folder, '.png')
    for name in AUDIO_NAMES:
        folder = assets / 'audio-pilot'
        add(folder, name + '.wav', folder, '.wav')
    if len(expected) != 47:
        raise RuntimeError('Expected 47 world/audio assets; review the package contract.')
    character = assets / 'custom-character-pilot'
    for facing in FACINGS:
        folder = character / 'revisions' / (
            'shoulder-crest-v6' if facing == 'south' else facing + '-walk-v1')
        manifest = json.loads((folder / 'manifest.json').read_text(encoding='utf-8'))
        for name in (manifest['body'], manifest['tunic'],
                     manifest['pants_variants']['full']['layer'],
                     manifest['pants_variants']['knee']['layer']):
            add(folder, name, character, '.png')
    add(character, 'held-items/shapes.png', character, '.png')
    if len(expected) != 80:
        raise RuntimeError('Expected 80 runtime assets; review the package contract.')
    return expected


def is_link_or_reparse_point(path):
    """Reject symlinks and Windows directory junctions without following them."""
    try:
        info = path.lstat()
    except FileNotFoundError:
        return False
    return (stat.S_ISLNK(info.st_mode) or
            bool(getattr(info, 'st_file_attributes', 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT))


def checked_build_assets(build, root, stage=None):
    """Validate the exact asset set; optionally stage the same verified bytes."""
    expected = expected_runtime_assets(root)
    actual = set()
    asset_parent = build / 'assets'
    asset_root = asset_parent / 'embervale'
    for path in (asset_parent, asset_root):
        if is_link_or_reparse_point(path):
            raise RuntimeError(f'Unexpected symlink or reparse point in build assets: {path}')
    for path in asset_root.rglob('*'):
        if is_link_or_reparse_point(path):
            raise RuntimeError(f'Unexpected symlink or reparse point in build assets: {path}')
        if path.is_file():
            actual.add(path.relative_to(build))
    missing, extra = expected - actual, actual - expected
    if missing or extra:
        raise RuntimeError(
            'Unexpected runtime asset set; use a clean build. '
            f'Missing: {sorted(p.as_posix() for p in missing)}; '
            f'Extra: {sorted(p.as_posix() for p in extra)}')
    for relative in sorted(expected):
        data = (build / relative).read_bytes()
        if data != (root / relative).read_bytes():
            raise RuntimeError(f'Output differs from source: {relative}')
        if stage is not None:
            # Stage the verified bytes, not a second read of mutable build output.
            target = stage / relative
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
    return sorted(expected)


def dependency_names(listing):
    """Validate each UCRT64 import before using it as a filesystem name."""
    for name in re.findall(r'^[ \t]*DLL Name:[ \t]*([^\r\n]*)', listing, re.MULTILINE):
        if '/' in name or len(name) <= 4 or not name.lower().endswith('.dll'):
            raise RuntimeError(f'Invalid DLL dependency name: {name!r}')
        validate_windows_paths([name])
        yield name


def stage_notice(prefix, stage, name):
    source = prefix / 'share/licenses' / name
    target = stage / 'licenses' / name

    def inspect(path):
        info = path.lstat()
        if (stat.S_ISLNK(info.st_mode) or
                getattr(info, 'st_file_attributes', 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT):
            raise RuntimeError(f'Linked licence notice path: {path}')
        if not (stat.S_ISDIR(info.st_mode) or stat.S_ISREG(info.st_mode)):
            raise RuntimeError(f'Nonregular licence notice path: {path}')
        return info

    # A stable, locally installed dependency tree is expected. Check each
    # component before descending, so a link cannot redirect notice collection.
    for directory in (prefix / 'share', prefix / 'share/licenses', source):
        if not stat.S_ISDIR(inspect(directory).st_mode):
            raise RuntimeError(f'Licence notice directory expected: {directory}')

    def scan(root):
        nonempty = False
        pending = [root]
        while pending:
            for path in pending.pop().iterdir():
                info = inspect(path)
                if stat.S_ISDIR(info.st_mode):
                    pending.append(path)
                elif info.st_size > 0:
                    nonempty = True
        return nonempty

    scan(source)
    shutil.copytree(source, target, symlinks=True)
    if not scan(target):
        raise RuntimeError(f'Missing nonempty licence notice: {name}')


def publish_archive(archive, output):
    """Publish a complete sibling archive without replacing an existing path."""
    if os.name == 'nt':
        archive.rename(output)  # Windows rename refuses an existing destination.
    else:
        # POSIX rename overwrites files; link creates the destination exclusively.
        # The private temporary directory owns and removes the original name.
        os.link(archive, output)


def package(build, prefix, output):
    if os.path.lexists(output):
        raise FileExistsError(output)
    dlls = prefix / 'bin'
    with tempfile.TemporaryDirectory(dir=output.parent) as temp:
        stage = Path(temp) / 'Embervale'
        stage.mkdir()
        shutil.copy2(build / 'GameEngine.exe', stage)
        # Copy compiled art and sound only. No saves, editor drafts or logs.
        checked_build_assets(build, ROOT, stage)
        (stage / WORLD.parent).mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT / WORLD, stage / WORLD)
        (stage / 'Embervale.playtest').write_bytes(b'River Crossing\r\n')
        (stage / 'Play Embervale.cmd').write_bytes(launcher('--launcher'))
        (stage / 'Fresh playtest.cmd').write_bytes(launcher(
            f'--world "{WORLD.as_posix()}" --profile fresh --custom-character --no-save'))
        (stage / 'Try without saving.cmd').write_bytes(launcher(f'--world "{WORLD.as_posix()}" --character-playtest'))
        (stage / 'Recover Embervale.cmd').write_bytes(launcher('--launcher-recovery'))
        (stage / 'READ ME.txt').write_bytes(GUIDE.replace('\n', '\r\n').encode('ascii'))
        pending = [stage / 'GameEngine.exe']
        seen = set()
        while pending:
            listing = subprocess.check_output([dlls / 'objdump.exe', '-p', pending.pop()], text=True, errors='replace')
            for name in dependency_names(listing):
                if name.lower() in seen:
                    continue
                seen.add(name.lower())
                if (dlls / name).is_file():
                    shutil.copy2(dlls / name, stage)
                    pending.append(stage / name)
                elif not name.lower().startswith(('api-ms-', 'ext-ms-')):
                    if not (Path(os.environ['SystemRoot']) / 'System32' / name).is_file():
                        raise RuntimeError(f'Missing dependency: {name}')
        for name in ('SDL3', 'gcc-libs', 'libwinpthread', 'zlib'):
            stage_notice(prefix, stage, name)
        archive = Path(temp) / 'package.zip'
        with ZipFile(archive, 'x', ZIP_DEFLATED, compresslevel=7) as z:
            for path in sorted(stage.rglob('*')):
                if path.is_file():
                    z.write(path, path.relative_to(stage))
        verify_archive(archive, stage)
        if (stage / 'GameEngine.exe').read_bytes() != (build / 'GameEngine.exe').read_bytes():
            raise RuntimeError('Package executable differs from build')
        publish_archive(archive, output)
    print(output.name, output.stat().st_size, sha256(output.read_bytes()).hexdigest())


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('build', type=Path)
    cli.add_argument('output', type=Path)
    cli.add_argument('--prefix', type=Path, default=Path('C:/msys64/ucrt64'))
    args = cli.parse_args()
    # Resolve the parent, not the final component: refuse even a dangling output link.
    output = args.output.parent.resolve() / args.output.name
    package(args.build.resolve(), args.prefix.resolve(), output)
