"""Check only the assets used by the fitted client before touching its output."""
from pathlib import Path
from world_art_resources import REPO, ArtError, json_file, load_limits, read_regular, require, validate_png

FACINGS = ('south', 'west', 'east', 'north', 'south-west', 'south-east', 'north-west', 'north-east')


def check():
    root = REPO / 'assets/embervale/custom-character-pilot'
    limits = load_limits()
    manifests = limits['max_manifest_bytes']
    grips = json_file(root / 'held-items/grips.json', manifests)
    images = {}
    frames = 0
    for facing in FACINGS:
        folder = root / 'revisions' / ('shoulder-crest-v6' if facing == 'south' else facing + '-walk-v1')
        data = json_file(folder / 'manifest.json', manifests)
        require(data.get('direction', 'south') == facing, f'Incorrect facing in {folder}')
        poses = len(grips[facing])
        require(9 <= poses <= 12 and data['cell_size'] == [80, 80] and data['ground_pivot'] == [40, 70],
                f'Incompatible rig for {facing}')
        for pair in grips[facing]:
            require(len(pair) == 4 and all(type(v) is int and 1 <= v <= 78 for v in pair),
                    f'Incomplete hand positions for {facing}')
        frames += poses
        for name in (data['body'], data['tunic'], data['pants_variants']['full']['layer'],
                     data['pants_variants']['knee']['layer']):
            path = folder / name
            require(not path.is_symlink() and path.resolve().is_relative_to(root.resolve()),
                    f'Layer outside pilot in {folder}')
            require(path.resolve() not in images, f'Duplicate character layer {path}')
            images[path.resolve()] = [80 * poses, 80]
    catalogue = json_file(root / 'held-items/catalogue.json', manifests)
    require(catalogue['cell'] == [40, 48] and catalogue['grip'] == [20, 32], 'Unexpected item pivot')
    require(all(type(catalogue[k]) is int and 1 <= catalogue[k] <= 16 for k in ('columns', 'rows')),
            'Equipment grid out of bounds')
    sheet = [40 * catalogue['columns'], 48 * catalogue['rows']]
    images[root / 'held-items/shapes.png'] = sheet
    encoded = 0
    for path, size in images.items():
        data = read_regular(path, limits['max_png_bytes'])
        validate_png(data, size, limits)
        encoded += len(data)
    # Live, draft and one transactional replacement. The action scratch texture
    # and four equipment inks are shared between the live and preview actor.
    cell = 80 * 80 * 4
    textures = (frames * 3 + 1) * cell + 4 * sheet[0] * sheet[1] * 4
    require(encoded <= limits['max_catalogue_png_bytes'] and textures <= limits['max_texture_bytes'],
            'Fitted cache exceeds resource policy')
    print(f'Character layers verified: {len(images)} PNGs, {frames} poses, {encoded} encoded bytes, '
          f'{textures} peak logical texture bytes')


if __name__ == '__main__':
    try:
        check()
    except (ArtError, KeyError, ValueError, TypeError, OSError) as exc:
        raise SystemExit(f'Character layers rejected: {exc}') from exc
