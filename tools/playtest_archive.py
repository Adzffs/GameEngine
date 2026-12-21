"""Verify a newly written playtest ZIP against its private staging directory."""
from zipfile import ZipFile


def verify_archive(archive, stage):
    """Require the exact staged file inventory and bytes before publication."""
    expected = {path.relative_to(stage).as_posix(): path
                for path in stage.rglob('*') if path.is_file()}
    if not expected or len({name.casefold() for name in expected}) != len(expected):
        raise RuntimeError('Empty or case-colliding package stage')
    with ZipFile(archive) as zipped:
        entries = zipped.infolist()
        names = [entry.filename for entry in entries]
        if len({name.casefold() for name in names}) != len(names):
            raise RuntimeError('Duplicate or case-colliding archive member')
        if set(names) != set(expected) or any(entry.is_dir() for entry in entries):
            raise RuntimeError('Package archive inventory differs from stage')
        for entry in entries:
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
