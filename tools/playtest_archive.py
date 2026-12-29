"""Verify a newly written playtest ZIP against its private staging directory."""
import re
import stat
from zipfile import ZipFile


def validate_windows_paths(names):
    """Reject ambiguous Windows extraction paths, including directory aliases."""
    prefixes = {}
    for name in names:
        parts = name.split('/')
        for index, part in enumerate(parts):
            if (not part or part.endswith((' ', '.'))
                    or any(ord(char) < 32 or char in '<>:"\\|?*' for char in part)
                    or re.fullmatch(r'CON|PRN|AUX|NUL|CONIN\$|CONOUT\$|COM[0-9¹²³]|LPT[0-9¹²³]',
                                    part.split('.')[0].rstrip(' ').upper())):
                raise RuntimeError(f'Invalid Windows package path: {name}')
            prefix = '/'.join(parts[:index + 1])
            identity = (prefix, index == len(parts) - 1)
            previous = prefixes.setdefault(prefix.casefold(), identity)
            if previous != identity:
                raise RuntimeError(f'Case-colliding Windows package path: {name}')


def verify_archive(archive, stage):
    """Require the exact staged file inventory and bytes before publication."""
    expected = {path.relative_to(stage).as_posix(): path
                for path in stage.rglob('*') if path.is_file()}
    if not expected or len({name.casefold() for name in expected}) != len(expected):
        raise RuntimeError('Empty or case-colliding package stage')
    validate_windows_paths(expected)
    with ZipFile(archive) as zipped:
        entries = zipped.infolist()
        # ZipInfo can truncate NULs and normalize path separators. The
        # private writer must emit the exact staged names, not aliases.
        if any(entry.orig_filename != entry.filename for entry in entries):
            raise RuntimeError('Noncanonical archive member name')
        names = [entry.filename for entry in entries]
        if len({name.casefold() for name in names}) != len(names):
            raise RuntimeError('Duplicate or case-colliding archive member')
        if set(names) != set(expected) or any(entry.is_dir() for entry in entries):
            raise RuntimeError('Package archive inventory differs from stage')
        for entry in entries:
            # The private Python writer emits DOS (Windows) or Unix metadata.
            # is_dir() only checks the name; other extractors may honor the
            # external attributes even when the name and bytes match.
            if (entry.create_system not in (0, 3)
                    or entry.external_attr & 0x18  # DOS volume label/directory
                    or (entry.create_system == 3 and
                        stat.S_IFMT(entry.external_attr >> 16) not in (0, stat.S_IFREG))):
                raise RuntimeError(f'Nonregular archive member: {entry.filename}')
            path = expected[entry.filename]
            if entry.file_size != path.stat().st_size:
                raise RuntimeError(f'Package archive bytes differ: {entry.filename}')
            # Read through EOF: ZipFile also validates each member's CRC.
            with zipped.open(entry) as packed, path.open('rb') as staged:
                while True:
                    data = packed.read(1024 * 1024)
                    if data != staged.read(1024 * 1024):
                        raise RuntimeError(f'Package archive bytes differ: {entry.filename}')
                    if not data:
                        break
