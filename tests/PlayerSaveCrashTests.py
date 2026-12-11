"""Exit mid-transaction and inspect both the raw files and two fresh loads."""
from pathlib import Path
import subprocess
import sys
import tempfile


def run(action, slot, expected=0):
    result = subprocess.run([sys.argv[1], action, str(slot)], timeout=8)
    assert result.returncode == expected, (action, slot, result.returncode, expected)


with tempfile.TemporaryDirectory(prefix="embervale interruption ") as folder:
    root = Path(folder)
    seed = root / "reference.save"
    run("save", seed)
    one = seed.read_bytes()
    run("save", seed)
    two = seed.read_bytes()
    assert one != two
    for existing in (False, True):
        for phase in ("partial", "closed", "backup", "promoted", "cleanup"):
            if phase == "backup" and not existing:
                continue
            slot = root / f"{phase}-{existing}.save"
            temp = Path(str(slot) + ".tmp")
            backup = Path(str(slot) + ".bak")
            if existing:
                slot.write_bytes(one)
            run(phase, slot, 86)
            committed = phase in ("promoted", "cleanup")
            expected = (two if existing else one) if committed else (one if existing else None)
            interrupted = temp.read_bytes() if temp.exists() else None
            if phase == "partial":
                candidate = two if existing else one
                assert interrupted == candidate[:len(candidate) // 2]
            if phase in ("closed", "backup"):
                assert interrupted == (two if existing else one)
            if phase == "backup":
                assert backup.read_bytes() == one and not slot.exists()
            if committed and existing:
                assert backup.read_bytes() == one and slot.read_bytes() == two
            for _ in range(2):
                if expected is None:
                    run("blocked", slot)
                    assert not slot.exists() and temp.read_bytes() == interrupted
                else:
                    run("two" if expected == two else "one", slot)
                    assert slot.read_bytes() == expected
                    if interrupted:
                        assert Path(str(temp) + ".retained").read_bytes() == interrupted
                    if committed and existing:
                        assert Path(str(backup) + ".retained").read_bytes() == one
print("PASS: nine abrupt exits, two independent reopens each, byte-exact committed and retained files")
