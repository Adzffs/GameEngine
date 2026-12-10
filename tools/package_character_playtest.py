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
Character playtest for Windows

Extract the entire folder before starting.

Play Embervale.cmd
    Start or resume a fresh River Crossing character. On first launch,
    select a look or press Escape to start with the default. Press F4 to
    change it later. Use H for help and your current objective.

Try without saving.cmd
    Start a temporary character with the test shield. Press F4 to try
    different looks and F7 to switch trouser length. This mode never
    reads or writes your saved character.

Appearance
    Arrow keys or the on-screen controls select a look. Q and E turn
    the character. Space cycles through standing, walking, chopping,
    mining and melee. These previews cannot grant equipment.
    Home restores defaults in the preview. Enter applies. Esc cancels.
    The game keeps running, so change your look in a safe place.

Keeping your character
    Apply writes your look immediately in saved mode. Gameplay progress
    saves periodically and on normal exit. Close the game before copying
    the entire saves folder to another installation. Keep the .save and
    .save.look files together. A missing look uses the original outfit.
    If an existing look cannot be read, it stays protected. Keep a backup
    before moving a damaged file or investigating an interrupted write.
"""


def launcher(options):
    return ('@echo off\nsetlocal\ncd /d "%~dp0" || exit /b 1\n'
            f'"%~dp0GameEngine.exe" --world "{WORLD.as_posix()}" {options}\n'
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
        (stage / 'Play Embervale.cmd').write_bytes(launcher('--custom-character --save "saves/river-crossing.save"'))
        (stage / 'Try without saving.cmd').write_bytes(launcher('--character-playtest'))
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
