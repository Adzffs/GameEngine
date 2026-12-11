"""Package the Windows UCRT64 River Crossing client in a fresh directory."""
import argparse
from hashlib import sha256
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
from zipfile import ZipFile, ZIP_DEFLATED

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
    Try without saving in the menu starts a fresh temporary character.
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


def package(build, prefix, output):
    if output.exists():
        raise FileExistsError(output)
    dlls = prefix / 'bin'
    with tempfile.TemporaryDirectory(dir=output.parent) as temp:
        stage = Path(temp) / 'Embervale'
        stage.mkdir()
        shutil.copy2(build / 'GameEngine.exe', stage)
        # Copy compiled art and sound only. No saves, editor drafts or logs.
        files = [p for p in (build / 'assets/embervale').rglob('*') if p.is_file()]
        if len(files) != 80 or any(p.suffix not in ('.wav', '.png') or p.is_symlink() for p in files):
            raise RuntimeError('Expected exactly 47 world/audio files and 33 fitted layers. Use a clean build.')
        for source in files:
            relative = source.relative_to(build)
            if source.read_bytes() != (ROOT / relative).read_bytes():
                raise RuntimeError(f'Output differs from source: {relative}')
            target = stage / relative
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(source, target)
        (stage / WORLD.parent).mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT / WORLD, stage / WORLD)
        (stage / 'Embervale.playtest').write_bytes(b'River Crossing\r\n')
        (stage / 'Play Embervale.cmd').write_bytes(launcher('--launcher'))
        (stage / 'Try without saving.cmd').write_bytes(launcher(f'--world "{WORLD.as_posix()}" --character-playtest'))
        (stage / 'Recover Embervale.cmd').write_bytes(launcher('--launcher-recovery'))
        (stage / 'READ ME.txt').write_bytes(GUIDE.replace('\n', '\r\n').encode('ascii'))
        pending = [stage / 'GameEngine.exe']
        seen = set()
        while pending:
            listing = subprocess.check_output([dlls / 'objdump.exe', '-p', pending.pop()], text=True, errors='replace')
            for name in re.findall(r'DLL Name:\s*([^\r\n]+)', listing):
                name = name.strip()
                if Path(name).name != name:
                    raise ValueError('Unexpected dependency path')
                if name.lower() in seen:
                    continue
                seen.add(name.lower())
                if (dlls / name).is_file():
                    shutil.copy2(dlls / name, stage)
                    pending.append(stage / name)
                elif not name.lower().startswith(('api-ms-', 'ext-ms-')):
                    import os
                    if not (Path(os.environ['SystemRoot']) / 'System32' / name).is_file():
                        raise RuntimeError(f'Missing dependency: {name}')
        for name in ('SDL3', 'gcc-libs', 'libwinpthread', 'zlib'):
            shutil.copytree(prefix / 'share/licenses' / name, stage / 'licenses' / name)
        archive = Path(temp) / 'package.zip'
        with ZipFile(archive, 'x', ZIP_DEFLATED, compresslevel=7) as z:
            for path in sorted(stage.rglob('*')):
                if path.is_file():
                    z.write(path, path.relative_to(stage))
        with ZipFile(archive) as z:
            if z.testzip() is not None or z.read('GameEngine.exe') != (build/'GameEngine.exe').read_bytes():
                raise RuntimeError('Package integrity check failed')
        archive.rename(output)
    print(output.name, output.stat().st_size, sha256(output.read_bytes()).hexdigest())


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('build', type=Path)
    cli.add_argument('output', type=Path)
    cli.add_argument('--prefix', type=Path, default=Path('C:/msys64/ucrt64'))
    args = cli.parse_args()
    package(args.build.resolve(), args.prefix.resolve(), args.output.resolve())
