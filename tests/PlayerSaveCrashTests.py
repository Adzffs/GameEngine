"""Exit mid-transaction and inspect both the raw files and two fresh loads."""
from pathlib import Path
import subprocess
import sys
import tempfile


def run(action, slot, expected=0):
    result = subprocess.run([sys.argv[1], action, str(slot)], timeout=8)
    if not (result.returncode == expected):
        raise AssertionError((action, slot, result.returncode, expected))


with tempfile.TemporaryDirectory(prefix="embervale interruption ") as folder:
    root = Path(folder)
    seed = root / "reference.save"
    run("save", seed)
    one = seed.read_bytes()
    run("save", seed)
    two = seed.read_bytes()
    if not (one != two):
        raise AssertionError("one != two")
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
                if not (interrupted == candidate[:len(candidate) // 2]):
                    raise AssertionError("interrupted == candidate[:len(candidate) // 2]")
            if phase in ("closed", "backup"):
                if not (interrupted == (two if existing else one)):
                    raise AssertionError("interrupted == (two if existing else one)")
            if phase == "backup":
                if not (backup.read_bytes() == one and not slot.exists()):
                    raise AssertionError("backup.read_bytes() == one and not slot.exists()")
            if committed and existing:
                if not (backup.read_bytes() == one and slot.read_bytes() == two):
                    raise AssertionError("backup.read_bytes() == one and slot.read_bytes() == two")
            for _ in range(2):
                if expected is None:
                    run("blocked", slot)
                    if not (not slot.exists() and temp.read_bytes() == interrupted):
                        raise AssertionError("not slot.exists() and temp.read_bytes() == interrupted")
                else:
                    run("two" if expected == two else "one", slot)
                    if not (slot.read_bytes() == expected):
                        raise AssertionError("slot.read_bytes() == expected")
                    if interrupted:
                        if not (Path(str(temp) + ".retained").read_bytes() == interrupted):
                            raise AssertionError("Path(str(temp) + \".retained\").read_bytes() == interrupted")
                    if committed and existing:
                        if not (Path(str(backup) + ".retained").read_bytes() == one):
                            raise AssertionError("Path(str(backup) + \".retained\").read_bytes() == one")
    # A retained-name collision must preserve both alternatives and prevent
    # another checkpoint from consuming either one, even after process restart.
    for phase in ("closed", "backup", "promoted"):
        slot = root / f"retained-collision-{phase}.save"
        temp = Path(str(slot) + ".tmp")
        backup = Path(str(slot) + ".bak")
        sidecar = backup if phase == "promoted" else temp
        retained = Path(str(sidecar) + ".retained")
        other = temp if phase == "promoted" else backup
        other_retained = Path(str(other) + ".retained")
        committed = two if phase == "promoted" else one
        unresolved = one if phase == "promoted" else two
        slot.write_bytes(one)
        retained.write_bytes(committed)
        run(phase, slot, 86)
        if sidecar.read_bytes() != unresolved or retained.read_bytes() != committed:
            raise AssertionError((phase, "crash did not leave distinct candidates"))

        def check_collision():
            if (slot.read_bytes() != committed or sidecar.read_bytes() != unresolved or
                    retained.read_bytes() != committed or other.exists() or other_retained.exists()):
                raise AssertionError((phase, "committed or recovery artifacts changed"))

        for _ in range(2):
            run("two" if phase == "promoted" else "one", slot)
            check_collision()
            run("save", slot, 7)  # Startup succeeds; shutdown checkpoint refuses.
            check_collision()
print("PASS: twelve abrupt exits, repeated reopens, byte-exact recovery and three retained-name collisions")
