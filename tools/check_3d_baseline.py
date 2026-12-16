"""Check the pinned 2D district before comparing a future 3D client.

Read-only. With --report, run the headless story and compare its entire JSON
result with the 2D recording. This does not test graphics or replay input.
"""
import argparse
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path
import subprocess

from review_river_visuals import ROOT, WORLD, walk


REFERENCE = ROOT / "docs/embervale/06-development/visual-review-2026-12-16"
EXPECTED = {"resource": 225, "npc_spawn": 6, "monster_spawn": 4, "station": 3}


def compare(expected, actual, field="replay"):
    """Stop at the first differing field instead of printing a full replay."""
    if type(expected) is not type(actual):
        raise ValueError(f"{field}: type changed")
    if isinstance(expected, dict):
        changed = expected.keys() ^ actual.keys()
        if changed:
            raise ValueError(f"{field}: fields changed {sorted(changed)}")
        for name, value in expected.items():
            compare(value, actual[name], f"{field}.{name}")
    elif isinstance(expected, list):
        if len(expected) != len(actual):
            raise ValueError(f"{field}: expected {len(expected)} entries, got {len(actual)}")
        for i, (a, b) in enumerate(zip(expected, actual)):
            compare(a, b, f"{field}[{i}]")
    elif expected != actual:
        raise ValueError(f"{field}: expected {expected!r}, got {actual!r}")


def check(report):
    reference = REFERENCE / "after"
    manifest = json.loads((reference / "verification.json").read_bytes())
    # Git on Windows may convert text line endings on checkout.
    data = WORLD.read_bytes().replace(b"\r\n", b"\n")
    compare(manifest["map_sha256"], sha256(data).hexdigest(), "district SHA-256")
    world = json.loads(data)
    counts = Counter(p["kind"] for p in world["placements"])
    compare(EXPECTED, dict(counts), "placement counts")
    compare(manifest["navigation"], walk(world), "static navigation")
    pngs = manifest["png_sha256"]
    compare(21, len(pngs), "reference image count")
    for name, digest in pngs.items():
        compare(digest, sha256((reference / f"{name}.png").read_bytes()).hexdigest(), name)
    print(f"2D reference verified: {dict(counts)}, {len(world['buildings'])} buildings, {len(pngs)} images")
    if not report:
        print("Static checks only. Pass --report to verify the headless replay.")
        return
    run = subprocess.run(
        [report.resolve(), "--replay-river-story", "--world", WORLD],
        cwd=ROOT, check=True, stdout=subprocess.PIPE, timeout=180,
    )
    expected = json.loads((REFERENCE / "replay.json").read_bytes())
    actual = json.loads(run.stdout)
    compare(expected, actual)
    journey = actual["journey"]
    compare(True, journey["all_checks_passed"], "story checks")
    print(f"Headless results match: {len(journey['story_routes'])} routes, "
          f"{len(journey['save_round_trips'])} save round trips")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", type=Path, help="Path to the built EmbervaleEconomyReport executable")
    args = parser.parse_args()
    try:
        check(args.report)
    except (OSError, KeyError, TypeError, ValueError, subprocess.SubprocessError) as error:
        parser.exit(1, f"Baseline check failed: {error}\n")


if __name__ == "__main__":
    main()
