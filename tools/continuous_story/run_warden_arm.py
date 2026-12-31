"""Run one prebuilt, explicitly tagged Warden arm in fresh evidence directories."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

from check_warden_receipt import check_directory


def digest(path):
    h = hashlib.sha256()
    with path.open('rb') as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(chunk)
    return h.hexdigest()


def run_arm(binary, world, root, target, timeout, funding='copper'):
    if funding not in ('copper', 'shields'):
        raise ValueError('invalid funding policy')
    if not 0 <= target <= 32 or not 1 <= timeout <= 600:
        raise ValueError('invalid target or timeout')
    binary, world = binary.resolve(strict=True), world.resolve(strict=True)
    hashes = {str(path): digest(path) for path in (binary, world)}
    root = root.resolve()
    root.mkdir()  # Never overwrite an earlier arm, even if it failed.
    command = [str(binary), '--replay-starter-short-journey', '--world', str(world)]
    (root / 'inputs.json').write_text(json.dumps(dict(
        command=command, sha256=hashes, target_tonics=target, funding=funding,
        timeout_seconds=timeout), indent=2) + '\n', encoding='utf-8')
    for attempt in (1, 2):
        for route in ('Torren', 'Nessa'):
            name = f'{route}-{attempt}'
            cwd = root / name
            cwd.mkdir()
            env = os.environ.copy()
            env.pop('EMBERVALE_NESSA', None)
            if route == 'Nessa':
                env['EMBERVALE_NESSA'] = '1'
            with (root / f'{name}.log').open('wb') as log:
                try:
                    status = subprocess.run(command, cwd=cwd, env=env,
                                            stdout=log, stderr=subprocess.STDOUT,
                                            timeout=timeout, check=False).returncode
                except subprocess.TimeoutExpired:
                    log.write(b'\nrunner_timeout=1\n')
                    status = 124
                except OSError as exc:
                    log.write(f'\nrunner_launch_error={exc}\n'.encode('utf-8', errors='replace'))
                    status = 127
            (root / f'{name}.exit').write_text(f'{status}\n', encoding='utf-8')
    if any(digest(Path(path)) != value for path, value in hashes.items()):
        raise ValueError('binary or world changed during arm')
    receipt = check_directory(root, target, funding)
    if not all(record['tonic_target_explicit'] for record in receipt['routes'].values()):
        raise ValueError('new arms require explicit target markers, including control')
    if any(record['supplies'] is None for record in receipt['routes'].values()):
        raise ValueError('new arms require supply inventory evidence for both routes')
    if any('steel_reward' not in record for record in receipt['routes'].values()):
        raise ValueError('new arms require steel reward inventory evidence for both routes')
    (root / 'warden-receipt.json').write_text(json.dumps(receipt, indent=2) + '\n', encoding='utf-8')
    return receipt


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('binary', type=Path)
    parser.add_argument('world', type=Path)
    parser.add_argument('directory', type=Path, help='new directory; parent must exist')
    parser.add_argument('--target-tonics', type=int, choices=range(33), required=True)
    parser.add_argument('--funding', choices=('copper', 'shields'), default='copper')
    parser.add_argument('--timeout', type=int, default=600)
    args = parser.parse_args()
    try:
        run_arm(args.binary, args.world, args.directory, args.target_tonics, args.timeout, args.funding)
    except (OSError, ValueError) as exc:
        print(f'Warden arm rejected: {exc}', file=sys.stderr)
        return 1
    print(f'Warden arm log checks passed: {args.directory}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
