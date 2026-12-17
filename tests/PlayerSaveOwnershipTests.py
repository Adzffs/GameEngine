"""Two real owners competing before the first write and after a checkpoint."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

probe = sys.argv[1]


def run(action, path, cwd):
    subprocess.run([probe, action, str(path)], check=True, timeout=8, cwd=cwd)


with tempfile.TemporaryDirectory(prefix="embervale owner ") as folder:
    root = Path(folder)
    for mode in ("clean", "kill", "kill-before-save"):
        slot = root / mode / "my player.save"
        owner = subprocess.Popen([probe, "hold", str(slot)], stdin=subprocess.PIPE,
                                 stdout=subprocess.PIPE, text=True, cwd=root)
        try:
            if not (owner.stdout.readline().strip() == "reserved"):
                raise AssertionError("owner.stdout.readline().strip() == \"reserved\"")
            if not (not slot.exists()):
                raise AssertionError("not slot.exists()")
            run("busy", slot.relative_to(root), root)
            run("busy", slot.parent / ".." / slot.parent.name / slot.name, root)
            if os.name == "nt":
                run("busy", str(slot).upper(), root)
            run("seed", slot.with_name("other.save"), root)
            if mode == "kill-before-save":
                owner.kill()
                owner.wait(timeout=8)
                run("seed", slot, root)
            else:
                owner.stdin.write("s")
                owner.stdin.flush()
                if not (owner.stdout.readline().strip() == "checkpoint"):
                    raise AssertionError("owner.stdout.readline().strip() == \"checkpoint\"")
                before = slot.read_bytes()
                sibling = Path(str(slot) + ".tmp")
                sibling.write_bytes(b"evidence")
                run("busy", slot, root)
                if not (sibling.read_bytes() == b"evidence" and slot.read_bytes() == before):
                    raise AssertionError("sibling.read_bytes() == b\"evidence\" and slot.read_bytes() == before")
                sibling.unlink()
                if mode == "kill":
                    owner.kill()
                else:
                    owner.stdin.write("q")
                    owner.stdin.flush()
                if not ((owner.wait(timeout=8) == 0) == (mode == "clean")):
                    raise AssertionError("(owner.wait(timeout=8) == 0) == (mode == \"clean\")")
                if not (slot.read_bytes() == before):
                    raise AssertionError("slot.read_bytes() == before")
            run("verify", slot, root)
            run("verify", slot, root)
        finally:
            if owner.poll() is None:
                owner.kill()
            owner.communicate(timeout=8)
print("PASS: competing launches blocked, independent slot works, clean exit and kills release ownership")
