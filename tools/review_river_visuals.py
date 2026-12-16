"""Reproduce the River Crossing art review with the real client renderer.

Use a new output directory. No live saves, graphics editor or external packages.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
WORLD = ROOT / "content/worlds/river-crossing.districts.json"
SCENES = {
    "arrival": (5, 28, ""),
    "bank": (34, 29, ""),
    "forge": (70, 52, ""),
    "river": (50, 30, ""),
    "forest": (18, 54, ""),
    "quarry": (88, 62, ""),
    "watch": (80, 25, ""),
    "interior": (13, 22, ""),
    "ashfang": (83, 82, "--melee 84 82 --weapon bronze-sword --shield --frames 34"),
    "warden": (89, 87, ""),
    "mine": (83, 60, "--mine 84 60 --frames 10"),
    "chop": (7, 55, "--chop 8 55 --frames 10"),
    "counter": (33, 23, "--zoom 1.5"),
    "ledger": (33, 22, "--bank-panel"),
    "guide": (14, 26, "--guide"),
    "skills": (33, 30, "--tab 1"),
    "quest": (33, 30, "--tab 2"),
    "bag": (33, 30, "--tab 3"),
    "gear": (33, 30, "--tab 4"),
    "book": (33, 30, "--tab 5"),
    "settings": (33, 30, "--tab 6"),
}


def walk(world):
    rows = world["terrain"]["rows"]
    blocked = {(p["position"]["x"], p["position"]["y"]) for p in world["placements"]}
    for b in world["buildings"]:
        for dx in range(b["width"]):
            for dy in range(b["height"]):
                if dy == b["height"] - 1 and dx == b["door_offset"]:
                    continue
                if dx in (0, b["width"] - 1) or dy in (0, b["height"] - 1):
                    blocked.add((b["x"] + dx, b["y"] + dy))

    def neighbours(x, y):
        return ((x-1, y), (x+1, y), (x, y-1), (x, y+1))

    spawn = world["player_spawn"]
    pending = [(spawn["x"], spawn["y"])]
    reached = set()
    while pending:
        x, y = pending.pop()
        if (x, y) in reached or (x, y) in blocked:
            continue
        if 0 <= y < len(rows) and 0 <= x < len(rows[y]) and rows[y][x] != "W":
            reached.add((x, y))
            pending.extend(neighbours(x, y))
    for p in world["placements"]:
        if reached.isdisjoint(neighbours(p["position"]["x"], p["position"]["y"])):
            raise ValueError(f"Unreachable placement {p['id']}")
    for b in world["buildings"]:
        if (b["x"] + b["door_offset"], b["y"] + b["height"] - 2) not in reached:
            raise ValueError(f"Unreachable interior {b['id']}")
    return {"reachable_tiles": len(reached), "placements": len(world["placements"]),
            "interiors": len(world["buildings"])}


def capture(preview, folder, name, scene):
    x, y, options = scene
    output = folder / f"{name}.png"
    cmd = [preview, WORLD, output, "--focus", str(x), str(y), *options.split()]
    # Sequence export gives actions identical 40 ms steps, independent of disk speed.
    if "--frames" in cmd:
        cmd.extend(["--frames-to", folder / (name + "-frames")])
    result = subprocess.run(cmd, cwd=ROOT, capture_output=True, timeout=60,
                            env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software",
                                     SDL_AUDIODRIVER="dummy"))
    if result.returncode:
        raise RuntimeError(f"{name} failed: {result.stderr.decode(errors='replace')}")
    data = output.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n" or struct.unpack(">II", data[16:24]) != (1280, 720):
        raise ValueError(f"Incorrect image size for {name}")
    return data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("preview", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=False)
    layout = walk(json.loads(WORLD.read_text(encoding="utf-8")))
    hashes = {}
    for run in range(3):
        with tempfile.TemporaryDirectory() as temp:
            for name, scene in SCENES.items():
                data = capture(args.preview.resolve(), Path(temp), name, scene)
                digest = hashlib.sha256(data).hexdigest()
                if run == 0:
                    (args.output / f"{name}.png").write_bytes(data)
                    hashes[name] = digest
                elif digest != hashes[name]:
                    raise ValueError(f"{name} differs on pass {run+1}")
        print(f"Pass {run+1} finished with {len(hashes)} captures", flush=True)
    if len(set(hashes.values())) != len(hashes):
        raise ValueError("Duplicate views. Check panel activation and focus.")
    summary = {"map_sha256": hashlib.sha256(WORLD.read_bytes()).hexdigest(),
               "navigation": layout, "identical_passes": 3, "png_sha256": hashes}
    (args.output / "verification.json").write_bytes((json.dumps(summary, indent=2)+"\n").encode("utf-8"))
    print(layout)


if __name__ == "__main__":
    main()
