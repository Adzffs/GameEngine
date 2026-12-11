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

If saving or loading fails
    A second saved session is blocked. Close the other window and retry.
    A small .lock file is normal. Leave it in place.
    If progress changed outside the game, close the window and choose
    Save a copy and exit. This saves gameplay separately. Appearance
    stays with your original character.
    Back up the entire saves folder with the game closed before recovery.
    Keep all .bak, .tmp, .retained, .look and .look.pending files.

Recover Embervale.cmd
    Open the recovered character, or choose a backup or interrupted file
    to copy without overwriting the original. A temporary file may contain
    an unfinished checkpoint. Check your location, items and quests.
    A verified copy uses saves/river-crossing.save.recovered.save.
    Use Recover Embervale.cmd again to keep playing that character.
    Play Embervale.cmd always uses the original slot.
"""

RECOVERY = r"""@echo off
setlocal
cd /d "%~dp0" || exit /b 1
set "slot=saves\river-crossing.save"
set "copy=%slot%.recovered.save"
set "world=content\worlds\river-crossing.blockout.json"
if exist "%copy%" goto existing
echo Close the game and back up the entire saves folder before continuing.
echo Create a separate character from one of the following files.
echo A temporary file may contain an unfinished checkpoint.
echo Your current saved appearance will be copied if safe.
echo.
echo Q  Quit without changes
if exist "%slot%.bak" echo B  Committed backup
if exist "%slot%.tmp" echo T  Interrupted temporary save
if exist "%slot%.bak.retained" echo R  Retained backup
if exist "%slot%.tmp.retained" echo I  Retained interrupted save
choice /c QBTRI /n /m "Select an available letter: "
if errorlevel 6 goto failed
if errorlevel 5 (set "source=%slot%.tmp.retained") else if errorlevel 4 (set "source=%slot%.bak.retained") else if errorlevel 3 (set "source=%slot%.tmp") else if errorlevel 2 (set "source=%slot%.bak") else exit /b 0
if not exist "%source%" goto failed
GameEngine.exe --world "%world%" --custom-character --recover-copy "%source%" --save "%copy%"
if errorlevel 1 goto failed
echo Run Recover Embervale.cmd again to play the verified copy.
pause
exit /b 0

:existing
echo Recovered progress already exists. Your original character stays separate.
choice /c QP /n /m "Q to quit or P to play the recovered character: "
if errorlevel 3 goto failed
if not errorlevel 2 exit /b 0
GameEngine.exe --world "%world%" --custom-character --save "%copy%"
if errorlevel 1 goto failed
exit /b 0

:failed
echo Could not open or verify the selected file. Preserve the whole saves folder.
pause
exit /b 1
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
        (stage / 'Recover Embervale.cmd').write_bytes(RECOVERY.replace('\n', '\r\n').encode('ascii'))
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
