"""Exercise explicit recovery with the actual client CLI, using disposable slots."""
from pathlib import Path
import subprocess
import sys
import tempfile

game, probe = sys.argv[1:]
world = Path(__file__).resolve().parents[1] / "content/worlds/river-crossing.blockout.json"


def recover(candidate, destination, success, custom=True):
    args = [game, "--world", str(world), "--recover-copy", str(candidate), "--save", str(destination)]
    if custom:
        args.append("--custom-character")
    result = subprocess.run(args, capture_output=True, text=True, timeout=8, cwd=destination.parent)
    assert result.returncode == (0 if success else 1), (args, result.stdout, result.stderr)
    return result.stdout


with tempfile.TemporaryDirectory(prefix="embervale copy ") as folder:
    root = Path(folder)
    seed = root / "seed.save"
    subprocess.run([probe, "seed", str(seed)], check=True, timeout=8)
    original = seed.read_bytes()
    source = root / "player.save"
    tmp = root / "player.save.tmp"
    backup = root / "player.save.bak"
    look = root / "player.save.look"
    pending = root / "player.save.look.pending"
    tmp.write_bytes(original)
    backup.write_bytes(b"not-a-valid-player-backup")
    look.write_bytes(b"EMBERVALE_LOOK_1 123431\n")
    copy = root / "rescued character.save"
    recover(backup, copy, False)
    assert not copy.exists()
    recover(tmp, copy, True)
    assert copy.read_bytes() == original and Path(str(copy) + ".look").read_bytes() == look.read_bytes()
    for _ in range(2):
        subprocess.run([probe, "verify", str(copy)], check=True, timeout=8)
        recover(tmp, copy, False)
    assert not source.exists() and tmp.read_bytes() == original
    assert backup.read_bytes() == b"not-a-valid-player-backup" and copy.read_bytes() == original

    for suffix in (".tmp", ".bak", ".look", ".look.pending", ".tmp.retained", ".bak.retained"):
        target = root / "occupied.save"
        obstruction = Path(str(target) + suffix)
        obstruction.write_bytes(b"keep")
        recover(tmp, target, False)
        assert not target.exists() and obstruction.read_bytes() == b"keep"
        obstruction.unlink()
    pending.mkdir()
    (pending / "appearance").write_bytes(b"unfinished")
    no_look = root / "player only.save"
    assert "Appearance could not" in recover(tmp, no_look, True)
    assert no_look.read_bytes() == original and not Path(str(no_look) + ".look").exists()
    assert (pending / "appearance").read_bytes() == b"unfinished"
    (pending / "appearance").unlink()
    pending.rmdir()
    look.write_bytes(b"EMBERVALE_LOOK_1 999999\n")
    bad_look = root / "invalid look.save"
    assert "Appearance could not" in recover(tmp, bad_look, True)
    assert look.read_bytes() == b"EMBERVALE_LOOK_1 999999\n" and not Path(str(bad_look) + ".look").exists()

    # A live source or live destination must not be inspected as a free slot.
    held = root / "held.save"
    owner = subprocess.Popen([probe, "hold", str(held)], stdin=subprocess.PIPE,
                             stdout=subprocess.PIPE, text=True)
    try:
        assert owner.stdout.readline().strip() == "reserved"
        recover(tmp, held, False)
        held_tmp = Path(str(held) + ".tmp")
        held_tmp.write_bytes(original)
        recover(held_tmp, root / "blocked.save", False)
        assert held_tmp.read_bytes() == original and not (root / "blocked.save").exists()
    finally:
        owner.kill()
        owner.communicate(timeout=8)
print("PASS: explicit copy, protected originals, destination collisions, appearance validation and live slots")
