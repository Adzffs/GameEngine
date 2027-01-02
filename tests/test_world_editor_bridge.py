"""Headless contract tests for the first Embervale graphical editor bridge."""

import hashlib
import json
import os
import tempfile
import unittest
from unittest.mock import Mock, patch
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from embervale_world_editor import (DraftPlaytest, StudioBridge, StudioError,
    fitted_tile, scroll_fraction, tile_at, inspect_reachability,
    MAX_SNAPSHOT_BYTES, read_bounded_snapshot, decode_snapshot_json)

FAKE_TOOL = r'''#!/usr/bin/env python3
import hashlib
import json
import pathlib
import sys

_, flag, source, *extra = sys.argv
assert flag == '--session'
data = pathlib.Path(source).read_bytes()
digest = hashlib.sha256(data).hexdigest()
if extra and (extra != ['--expected-hash', digest]):
    print('CONTENT_CONFLICT: source SHA-256 differs from expected-hash', file=sys.stderr)
    sys.exit(4)
world = json.loads(data)
placements = {p['id']: (p['kind'], p['position']['x'], p['position']['y']) for p in world['placements']}
kind_char = {'resource': 'R', 'station': 'S', 'npc_spawn': 'N', 'monster_spawn': 'M'}
history = []
redone = []
terrain = world['terrain']['rows']
print('Embervale Studio — starter-world editing session')
print('Source SHA-256:', digest)
for line in sys.stdin:
    parts = line.rstrip('\n').split(' ')
    op = parts[0]
    if op == 'move':
        _, name, sx, sy = parts
        if name not in placements or int(sx) == 99:
            print('Error: walkable ground required', file=sys.stderr)
            continue
        kind, x, y = placements[name]
        if (int(sx), int(sy)) == (x, y):
            print('Unchanged', name)
            continue
        history.append(('move', name, (x, y), (int(sx), int(sy))))
        redone.clear()
        placements[name] = (kind, int(sx), int(sy))
        print('Moved', name)
    elif op == 'paint':
        _, sx, sy, glyph = parts
        x, y = int(sx), int(sy)
        if (not (0 <= y < len(terrain) and 0 <= x < len(terrain[y]))
                or glyph not in 'GDSW' or (x, y) == (0, 0)
                or any((x, y) == (px, py) for _, px, py in placements.values())):
            print('Error: paint rejected: occupied or invalid tile', file=sys.stderr)
            continue
        previous = terrain[y][x]
        if previous == glyph:
            print('Unchanged terrain at', (x, y))
            continue
        history.append(('paint', (x, y), previous, glyph))
        redone.clear()
        terrain[y] = terrain[y][:x] + glyph + terrain[y][x + 1:]
        print('Painted', (x, y), glyph)
    elif op == 'undo':
        if not history:
            print('Error: no undo available', file=sys.stderr)
            continue
        change = history.pop()
        redone.append(change)
        kind, target, old, new = change
        if kind == 'move':
            placements[target] = (placements[target][0], *old)
        else:
            x, y = target
            terrain[y] = terrain[y][:x] + old + terrain[y][x + 1:]
    elif op == 'redo':
        if not redone:
            print('Error: no redo available', file=sys.stderr)
            continue
        change = redone.pop()
        history.append(change)
        kind, target, old, new = change
        if kind == 'move':
            placements[target] = (placements[target][0], *new)
        else:
            x, y = target
            terrain[y] = terrain[y][:x] + new + terrain[y][x + 1:]
    elif op == 'save':
        target = pathlib.Path(line.rstrip('\n')[5:])
        if target.exists():
            print('Error: output already exists', file=sys.stderr)
        else:
            authored = dict(world)
            authored['placements'] = [
                {**p, 'position': {'x': placements[p['id']][1],
                                    'y': placements[p['id']][2]}}
                for p in world['placements']
            ]
            authored['terrain'] = {'rows': terrain}
            content = json.dumps(authored, sort_keys=True).encode('utf-8')
            target.write_bytes(content)
            print('Saved new draft:', target)
            print('draft-sha256:', hashlib.sha256(content).hexdigest())
    elif op == 'list':
        print('Existing placements (R/S objects; N/M spawn homes):')
        for name, (kind, x, y) in sorted(placements.items()):
            print(f'{kind_char[kind]}  {name}  ({x}, {y})')
    elif op == 'terrain':
        print('Terrain rows (GDSW):')
        for row in terrain:
            print(row)
        print('End terrain rows')
    elif op == 'snapshot':
        observed = dict(world)
        observed['placements'] = [
            {**p, 'position': {**p['position'], 'x': placements[p['id']][1],
                                'y': placements[p['id']][2]}}
            for p in world['placements']]
        observed['terrain'] = {'rows': terrain}
        print('World snapshot JSON:')
        print(json.dumps(observed))
        print('End world snapshot')
    elif op == 'status':
        print(f'Changed: yes; undo: {len(history)}; redo: {len(redone)}; original SHA-256: {digest}')
    elif op == 'quit':
        print('Session closed.')
        break
'''


class SnapshotJsonDepthTests(unittest.TestCase):
    def test_value_depth_boundary_matches_cpp(self):
        allowed = '{"a":' + '[' * 11 + '0' + ']' * 11 + '}'
        self.assertEqual(decode_snapshot_json(allowed), json.loads(allowed))
        empty_at_limit = '{"a":' + '{"b":' * 11 + '[]' + '}' * 11 + '}'
        self.assertEqual(decode_snapshot_json(empty_at_limit), json.loads(empty_at_limit))
        for bad in ('{"a":' + '[' * 12 + '0' + ']' * 12 + '}',
                    '{"a":' + '{"b":' * 12 + '[]' + '}' * 12 + '}'):
            with self.subTest(bad=bad):
                with self.assertRaisesRegex(ValueError, 'nesting too deep'):
                    decode_snapshot_json(bad)

    def test_deep_json_is_rejected_before_decoder(self):
        bad = '{"a":' + '[' * 5000 + '0' + ']' * 5000 + '}'
        with patch('embervale_world_editor.json.loads',
                   side_effect=AssertionError('decoder must not run')):
            with self.assertRaisesRegex(ValueError, 'nesting too deep'):
                decode_snapshot_json(bad)

    def test_depth_scan_ignores_quoted_delimiters_and_handles_decoder_recursion(self):
        for prefix in ('', '\\', '\\\\', '"', '\\"', '\n', '\\n'):
            world = {'a': prefix + '[' * 40 + '}\\"', 'b': [1]}
            self.assertEqual(decode_snapshot_json(json.dumps(world)), world)
        for non_object in ('[]', 'null', '3', '"text"'):
            with self.assertRaisesRegex(ValueError, 'root must be an object'):
                decode_snapshot_json(non_object)
        with patch('embervale_world_editor.json.loads', side_effect=RecursionError):
            with self.assertRaisesRegex(ValueError, 'nesting too deep'):
                decode_snapshot_json('{}')


    def test_duplicate_object_keys_rejected_at_any_depth(self):
        for bad in ('{"a":1,"a":1}', '{"a":{"x":1,"x":2}}',
                    '{"a":[{"x":0,"x":0}]}'):
            with self.subTest(bad=bad):
                with self.assertRaisesRegex(ValueError, 'duplicate object key'):
                    decode_snapshot_json(bad)
        valid = '{"a":{"x":1},"b":{"x":2}}'
        self.assertEqual(decode_snapshot_json(valid), json.loads(valid))

    def test_world_numbers_are_signed_32_bit_integers(self):
        for token in ('1.0', '1e0', 'NaN', 'Infinity', '-Infinity'):
            with self.subTest(token=token):
                with self.assertRaisesRegex(ValueError, 'numbers must be integers'):
                    decode_snapshot_json('{"a":' + token + '}')
        for token in ('2147483648', '-2147483649', '12345678901234567890'):
            with self.subTest(token=token):
                with self.assertRaisesRegex(ValueError, 'integer overflow'):
                    decode_snapshot_json('{"a":' + token + '}')
        for valid in ('{"a":-2147483648,"b":2147483647,"c":-0}',
                      '{"a":"NaN 1e0 2147483648","b":true,"c":null}'):
            self.assertEqual(decode_snapshot_json(valid), json.loads(valid))


class SnapshotReadBoundaryTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.path = Path(temp.name) / "snapshot.json"
        self.path.write_bytes(b"original")

    def test_regular_exact_limit_and_oversize(self):
        self.assertEqual(read_bounded_snapshot(self.path, "Snapshot"), b"original")
        self.path.write_bytes(b"x" * MAX_SNAPSHOT_BYTES)
        self.assertEqual(len(read_bounded_snapshot(self.path, "Snapshot")), MAX_SNAPSHOT_BYTES)
        with self.path.open("ab") as stream:
            stream.write(b"x")
        with patch("embervale_world_editor.os.open") as opened:
            with self.assertRaisesRegex(StudioError, "2 MiB"):
                read_bounded_snapshot(self.path, "Snapshot")
            opened.assert_not_called()

    def test_directory_and_symlink_rejected_before_open(self):
        directory = self.path.parent / "directory"
        directory.mkdir()
        with patch("embervale_world_editor.os.open") as opened:
            with self.assertRaisesRegex(StudioError, "regular non-symlink"):
                read_bounded_snapshot(directory, "Snapshot")
            opened.assert_not_called()
        link = self.path.parent / "link"
        try:
            link.symlink_to(self.path)
        except (OSError, NotImplementedError) as error:
            self.skipTest(f"Symbolic links unavailable: {error}")
        with patch("embervale_world_editor.os.open") as opened:
            with self.assertRaisesRegex(StudioError, "regular non-symlink"):
                read_bounded_snapshot(link, "Snapshot")
            opened.assert_not_called()

    @unittest.skipUnless(hasattr(os, "mkfifo"), "named pipes unavailable")
    def test_fifo_rejected_before_open(self):
        self.path.unlink()
        os.mkfifo(self.path)
        with patch("embervale_world_editor.os.open") as opened, \
                patch.object(Path, "open", side_effect=AssertionError("unexpected open")):
            with self.assertRaisesRegex(StudioError, "regular non-symlink"):
                read_bounded_snapshot(self.path, "Snapshot")
            opened.assert_not_called()

    @unittest.skipUnless(hasattr(os, "mkfifo") and hasattr(os, "O_NONBLOCK"),
                         "nonblocking named pipes unavailable")
    def test_fifo_substitution_during_open(self):
        real_open = os.open
        descriptors = []

        def substitute(path, flags):
            self.assertTrue(flags & os.O_NONBLOCK)
            self.path.unlink()
            os.mkfifo(self.path)
            fd = real_open(path, flags)
            descriptors.append(fd)
            return fd

        with patch("embervale_world_editor.os.open", side_effect=substitute), \
                patch("embervale_world_editor.os.fdopen") as read:
            with self.assertRaisesRegex(StudioError, "regular non-symlink"):
                read_bounded_snapshot(self.path, "Snapshot")
            read.assert_not_called()
        self.assertEqual(len(descriptors), 1)
        with self.assertRaises(OSError):
            os.fstat(descriptors[0])

    def test_regular_substitution_during_open(self):
        other = self.path.with_name("replacement.json")
        other.write_bytes(b"replacement")
        if not self.path.stat().st_ino or not other.stat().st_ino:
            self.skipTest("file identity unavailable")
        real_open = os.open
        descriptors = []

        def substitute(path, flags):
            other.replace(self.path)
            fd = real_open(path, flags)
            descriptors.append(fd)
            return fd

        with patch("embervale_world_editor.os.open", side_effect=substitute), \
                patch("embervale_world_editor.os.fdopen") as read:
            with self.assertRaisesRegex(StudioError, "replaced while opening"):
                read_bounded_snapshot(self.path, "Snapshot")
            read.assert_not_called()
        self.assertEqual(len(descriptors), 1)
        with self.assertRaises(OSError):
            os.fstat(descriptors[0])

    def test_bounded_read_after_size_check(self):
        stream = Mock()
        stream.__enter__ = Mock(return_value=stream)
        stream.__exit__ = Mock(return_value=False)
        stream.read.return_value = b"x" * (MAX_SNAPSHOT_BYTES + 1)
        with patch("embervale_world_editor.os.fdopen", return_value=stream):
            with self.assertRaisesRegex(StudioError, "2 MiB"):
                read_bounded_snapshot(self.path, "Snapshot")
            stream.read.assert_called_once_with(MAX_SNAPSHOT_BYTES + 1)


class BridgeTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        root = Path(self.tmp.name)
        self.tool = root / 'fake_world_move.py'
        self.tool.write_text(FAKE_TOOL, encoding='utf-8')
        os.chmod(self.tool, 0o755)
        self.source = root / 'source.json'
        self.world = {
            'size': {'width': 4, 'height': 3},
            'terrain': {'rows': ['GGGG', 'GGWG', 'GGGG']},
            'player_spawn': {'x': 0, 'y': 0},
            'placements': [
                {'id': 'resource.tree.001', 'definition_id': 'tree', 'kind': 'resource', 'position': {'x': 1, 'y': 1}},
                {'id': 'npc.guide.001', 'definition_id': 'guide', 'kind': 'npc_spawn', 'position': {'x': 2, 'y': 2}}
            ]
        }
        self.source.write_text(json.dumps(self.world), encoding='utf-8')
        self.bridge = StudioBridge(self.tool, self.source)

    def test_snapshot_read_accepts_exact_limit_and_rejects_larger_before_open(self):
        data = b"x" * MAX_SNAPSHOT_BYTES
        self.source.write_bytes(data)
        self.assertEqual(read_bounded_snapshot(self.source, "Snapshot"), data)
        with self.source.open("ab") as stream:
            stream.write(b"x")
        with patch("embervale_world_editor.os.open", side_effect=AssertionError("unexpected open")) as read:
            with self.assertRaisesRegex(StudioError, "2 MiB"):
                read_bounded_snapshot(self.source, "Snapshot")
            read.assert_not_called()

    def test_open_rejects_snapshot_growth_before_backend(self):
        stream = Mock()
        stream.__enter__ = Mock(return_value=stream)
        stream.__exit__ = Mock(return_value=False)
        stream.read.return_value = b"x" * (MAX_SNAPSHOT_BYTES + 1)
        with patch("embervale_world_editor.os.fdopen", return_value=stream), \
                patch("embervale_world_editor.subprocess.run") as backend:
            with self.assertRaisesRegex(StudioError, "Snapshot exceeds the 2 MiB"):
                StudioBridge(self.tool, self.source)
            stream.read.assert_called_once_with(MAX_SNAPSHOT_BYTES + 1)
            backend.assert_not_called()
        self.assertEqual(json.loads(self.source.read_text()), self.world)

    def test_save_rejects_growth_without_accepting_or_deleting_draft(self):
        self.bridge.paint(1, 0, "D")
        draft = self.source.with_name("growing draft.json")
        stream = Mock()
        stream.__enter__ = Mock(return_value=stream)
        stream.__exit__ = Mock(return_value=False)
        stream.read.return_value = b"x" * (MAX_SNAPSHOT_BYTES + 1)
        with patch("embervale_world_editor.os.fdopen", return_value=stream):
            with self.assertRaisesRegex(StudioError, "Saved draft exceeds the 2 MiB"):
                self.bridge.save(draft)
            stream.read.assert_called_once_with(MAX_SNAPSHOT_BYTES + 1)
        self.assertTrue(draft.is_file())
        self.assertTrue(self.bridge.dirty)
        self.assertIsNone(self.bridge.last_saved)
        self.assertEqual(self.bridge.commands, ["paint 1 0 D"])
        self.assertEqual(json.loads(self.source.read_text()), self.world)

    def test_open_rejects_excessive_json_depth_before_backend(self):
        bad = json.dumps(self.world)[:-1] + ',"extra":' + '[' * 40 + '0' + ']' * 40 + '}'
        self.source.write_text(bad, encoding='utf-8')
        with patch('embervale_world_editor.subprocess.run') as backend:
            with self.assertRaisesRegex(StudioError, 'Cannot display snapshot: .*nesting too deep'):
                StudioBridge(self.tool, self.source)
            backend.assert_not_called()
        self.assertEqual(self.source.read_text(encoding='utf-8'), bad)

    def test_edit_rejects_excessive_backend_snapshot_depth_transactionally(self):
        original = 'print(json.dumps(observed))'
        self.assertIn(original, FAKE_TOOL)
        altered = '''print(json.dumps(observed)[:-1] + ',"extra":' + '[' * 40 + '0' + ']' * 40 + '}')'''
        self.tool.write_text(FAKE_TOOL.replace(original, altered), encoding='utf-8')
        with self.assertRaisesRegex(StudioError, 'malformed or inconsistent world snapshot'):
            self.bridge.paint(1, 0, 'D')
        self.assertEqual(self.bridge.commands, [])
        self.assertEqual(self.bridge.terrain, self.world['terrain']['rows'])
        self.assertFalse(self.bridge.dirty)

    def test_save_rejects_excessive_depth_even_with_matching_receipt(self):
        self.bridge.paint(1, 0, 'D')
        original = "content = json.dumps(authored, sort_keys=True).encode('utf-8')"
        self.assertIn(original, FAKE_TOOL)
        altered = '''content = (json.dumps(authored)[:-1] + ',"extra":' + '[' * 40 + '0' + ']' * 40 + '}').encode('utf-8')'''
        self.tool.write_text(FAKE_TOOL.replace(original, altered), encoding='utf-8')
        draft = self.source.with_name('deep draft.json')
        with self.assertRaisesRegex(StudioError, 'Saved draft has malformed world content'):
            self.bridge.save(draft)
        self.assertTrue(draft.is_file())
        self.assertTrue(self.bridge.dirty)
        self.assertIsNone(self.bridge.last_saved)
        self.assertEqual(self.bridge.commands, ['paint 1 0 D'])
        self.assertEqual(json.loads(self.source.read_text()), self.world)

    def test_open_rejects_duplicate_key_before_backend(self):
        bad = json.dumps(self.world)[:-1] + ',"size":' + json.dumps(self.world['size']) + '}'
        self.source.write_text(bad, encoding='utf-8')
        with patch('embervale_world_editor.subprocess.run') as backend:
            with self.assertRaisesRegex(StudioError, 'Cannot display snapshot: .*duplicate object key'):
                StudioBridge(self.tool, self.source)
            backend.assert_not_called()
        self.assertEqual(self.source.read_text(encoding='utf-8'), bad)

    def test_edit_rejects_duplicate_backend_key_transactionally(self):
        original = 'print(json.dumps(observed))'
        self.assertIn(original, FAKE_TOOL)
        altered = '''print(json.dumps(observed)[:-1] + ',"size":' + json.dumps(observed['size']) + '}')'''
        self.tool.write_text(FAKE_TOOL.replace(original, altered), encoding='utf-8')
        with self.assertRaisesRegex(StudioError, 'malformed or inconsistent world snapshot'):
            self.bridge.paint(1, 0, 'D')
        self.assertEqual(self.bridge.commands, [])
        self.assertEqual(self.bridge.terrain, self.world['terrain']['rows'])
        self.assertFalse(self.bridge.dirty)

    def test_save_rejects_duplicate_key_even_with_matching_receipt(self):
        self.bridge.paint(1, 0, 'D')
        original = "content = json.dumps(authored, sort_keys=True).encode('utf-8')"
        self.assertIn(original, FAKE_TOOL)
        altered = '''content = (json.dumps(authored)[:-1] + ',"size":' + json.dumps(authored['size']) + '}').encode('utf-8')'''
        self.tool.write_text(FAKE_TOOL.replace(original, altered), encoding='utf-8')
        draft = self.source.with_name('duplicate draft.json')
        with self.assertRaisesRegex(StudioError, 'Saved draft has malformed world content'):
            self.bridge.save(draft)
        self.assertTrue(draft.is_file())
        self.assertTrue(self.bridge.dirty)
        self.assertIsNone(self.bridge.last_saved)
        self.assertEqual(self.bridge.commands, ['paint 1 0 D'])
        self.assertEqual(json.loads(self.source.read_text()), self.world)

    def test_unsaved_state_tracks_verified_world_and_saved_checkpoint(self):
        self.assertFalse(self.bridge.dirty)
        self.bridge.move('resource.tree.001', 3, 1)
        self.assertTrue(self.bridge.dirty)
        self.bridge.undo()
        self.assertFalse(self.bridge.dirty)
        self.bridge.redo()
        draft = self.source.with_name('saved checkpoint.json')
        self.bridge.save(draft)
        self.assertFalse(self.bridge.dirty)
        self.assertEqual(self.bridge.last_saved, draft.resolve())
        self.bridge.paint(1, 0, 'D')
        self.assertTrue(self.bridge.dirty)
        with self.assertRaises(StudioError):
            self.bridge.save(draft)
        self.assertTrue(self.bridge.dirty)
        self.bridge.undo()
        self.assertFalse(self.bridge.dirty)
        reopened = StudioBridge(self.tool, draft)
        self.assertFalse(reopened.dirty)
        self.assertEqual(reopened.placements, self.bridge.placements)

    def test_move_undo_redo_authoritatively(self):
        self.bridge.move('resource.tree.001', 3, 1)
        self.assertEqual(self.bridge.placements['resource.tree.001'][1:], (3, 1))
        self.bridge.undo()
        self.assertEqual(self.bridge.placements['resource.tree.001'][1:], (1, 1))
        self.bridge.redo()
        self.assertEqual(self.bridge.placements['resource.tree.001'][1:], (3, 1))
        self.assertEqual(len(self.bridge.commands), 3)
        self.assertEqual(json.loads(self.source.read_text()), self.world)

    def test_failed_move_does_not_pollute_history(self):
        with self.assertRaisesRegex(StudioError, 'outside the starter world'):
            self.bridge.move('resource.tree.001', 99, 1)
        self.assertEqual(self.bridge.commands, [])
        with self.assertRaisesRegex(StudioError, 'walkable ground'):
            self.bridge.perform('move resource.tree.001 99 1')
        self.assertEqual(self.bridge.commands, [])

    def test_rejected_backend_operation_is_transactional(self):
        with self.assertRaisesRegex(StudioError, 'no undo available'):
            self.bridge.undo()
        self.assertEqual(self.bridge.commands, [])
        self.assertEqual(self.bridge.placements['resource.tree.001'][1:], (1, 1))
        with self.assertRaisesRegex(StudioError, 'existing placement'):
            self.bridge.move('npc.missing.001', 1, 0)

    def test_actor_home_move_undo_redo_save_and_reopen(self):
        self.bridge.move('npc.guide.001', 1, 0)
        self.assertEqual(self.bridge.placements['npc.guide.001'], ('N', 1, 0))
        self.bridge.undo()
        self.assertEqual(self.bridge.placements['npc.guide.001'], ('N', 2, 2))
        self.bridge.redo()
        draft = self.source.with_name('relocated guide.json')
        self.bridge.save(draft)
        reopened = StudioBridge(self.tool, draft)
        self.assertEqual(reopened.placements['npc.guide.001'], ('N', 1, 0))
        self.assertEqual(reopened.definitions['npc.guide.001'], 'guide')
        self.assertEqual(json.loads(self.source.read_text()), self.world)

    def test_unrequested_actor_move_rejects_even_when_full_snapshot_agrees(self):
        original = "print('Painted', (x, y), glyph)"
        altered = "placements['npc.guide.001'] = ('npc_spawn', 3, 2)\n        " + original
        self.tool.write_text(FAKE_TOOL.replace(original, altered), encoding='utf-8')
        with self.assertRaisesRegex(StudioError, 'unexpected paint or placement'):
            self.bridge.paint(1, 0, 'D')
        self.assertEqual(self.bridge.commands, [])
        self.assertEqual(self.bridge.placements['npc.guide.001'], ('N', 2, 2))
        self.assertEqual(self.bridge.terrain, self.world['terrain']['rows'])

    def test_actor_undo_requires_the_exact_observed_home(self):
        self.bridge.move('npc.guide.001', 1, 0)
        original = "placements[target] = (placements[target][0], *old)"
        self.tool.write_text(FAKE_TOOL.replace(original,
            "placements[target] = (placements[target][0], 0, 2)"), encoding='utf-8')
        with self.assertRaisesRegex(StudioError, 'verified history checkpoint'):
            self.bridge.undo()
        self.assertEqual(self.bridge.placements['npc.guide.001'], ('N', 1, 0))
        self.assertEqual(self.bridge.commands, ['move npc.guide.001 1 0'])

    def test_source_change_conflicts_without_saving(self):
        self.source.write_text(json.dumps(self.world) + '\n', encoding='utf-8')
        with self.assertRaisesRegex(StudioError, 'CONTENT_CONFLICT'):
            self.bridge.move('resource.tree.001', 3, 1)
        self.assertEqual(self.bridge.commands, [])
        draft = self.source.with_name('draft.json')
        with self.assertRaisesRegex(StudioError, 'CONTENT_CONFLICT'):
            self.bridge.save(draft)
        self.assertFalse(draft.exists())

    def test_save_rejects_symbolic_link_destination_without_redirecting(self):
        self.bridge.paint(1, 0, 'D')
        target = self.source.with_name('unrequested.json')
        link = self.source.with_name('requested.json')
        try:
            link.symlink_to(target)
        except (OSError, NotImplementedError) as error:
            self.skipTest(f"Symbolic links unavailable: {error}")
        for exists in (False, True):
            with self.subTest(target_exists=exists):
                if exists:
                    target.write_bytes(b'original target')
                with self.assertRaisesRegex(StudioError, 'symbolic link'):
                    self.bridge.save(link)
                self.assertTrue(link.is_symlink())
                self.assertEqual(target.exists(), exists)
                if exists:
                    self.assertEqual(target.read_bytes(), b'original target')
                self.assertTrue(self.bridge.dirty)
                self.assertIsNone(self.bridge.last_saved)
                self.assertEqual(self.bridge.commands, ['paint 1 0 D'])
                self.assertEqual(json.loads(self.source.read_text()), self.world)

    def test_save_supports_spaces_and_stays_read_only(self):
        draft = self.source.with_name('new map draft.json')
        self.assertEqual(self.bridge.save(draft), str(draft))
        self.assertTrue(draft.exists())
        with self.assertRaisesRegex(StudioError, 'already exists'):
            self.bridge.save(draft)
        self.assertEqual(json.loads(self.source.read_text()), self.world)


    def test_save_rejects_wrong_backend_hash_without_accepting_draft(self):
        original = "print('draft-sha256:', hashlib.sha256(content).hexdigest())"
        self.assertIn(original, FAKE_TOOL)
        self.tool.write_text(FAKE_TOOL.replace(
            original, "print('draft-sha256:', '0' * 64)"), encoding='utf-8')
        draft = self.source.with_name('bad receipt.json')
        with self.assertRaisesRegex(StudioError, 'SHA-256 differs'):
            self.bridge.save(draft)
        self.assertTrue(draft.exists())  # Do not delete/rewrite an uncertain file.
        self.assertEqual(self.bridge.commands, [])

    def test_save_rejects_wrong_backend_destination(self):
        original = "print('Saved new draft:', target)"
        self.assertIn(original, FAKE_TOOL)
        self.tool.write_text(FAKE_TOOL.replace(
            original, "print('Saved new draft:', target.with_name('unexpected.json'))"),
            encoding='utf-8')
        draft = self.source.with_name('requested.json')
        with self.assertRaisesRegex(StudioError, 'did not confirm the requested'):
            self.bridge.save(draft)
        self.assertTrue(draft.exists())
        self.assertEqual(self.bridge.commands, [])

    def test_save_rejects_missing_backend_file(self):
        original = "target.write_bytes(content)"
        self.assertIn(original, FAKE_TOOL)
        self.tool.write_text(FAKE_TOOL.replace(original, "pass"), encoding='utf-8')
        draft = self.source.with_name('not written.json')
        with self.assertRaisesRegex(StudioError, 'regular draft file'):
            self.bridge.save(draft)
        self.assertFalse(draft.exists())
        self.assertEqual(self.bridge.commands, [])


    def test_save_readback_matches_moved_and_painted_world(self):
        self.bridge.move('resource.tree.001', 3, 1)
        self.bridge.paint(1, 0, 'D')
        draft = self.source.with_name('edited draft.json')
        self.bridge.save(draft)
        authored = json.loads(draft.read_text(encoding='utf-8'))
        self.assertEqual(authored['placements'][0]['position'], {'x': 3, 'y': 1})
        self.assertEqual(authored['terrain']['rows'][0], 'GDGG')
        self.assertEqual(self.bridge.commands, ['move resource.tree.001 3 1', 'paint 1 0 D'])

    def test_save_rejects_correctly_hashed_wrong_terrain(self):
        original = "authored['terrain'] = {'rows': terrain}"
        self.assertIn(original, FAKE_TOOL)
        self.tool.write_text(FAKE_TOOL.replace(
            original, "authored['terrain'] = {'rows': ['DDDD', *terrain[1:]]}"),
            encoding='utf-8')
        draft = self.source.with_name('unexpected terrain.json')
        with self.assertRaisesRegex(StudioError, 'Saved draft differs'):
            self.bridge.save(draft)
        self.assertTrue(draft.exists())
        self.assertEqual(self.bridge.commands, [])

    def test_save_rejects_correctly_hashed_wrong_placement(self):
        original = "authored['terrain'] = {'rows': terrain}"
        self.assertIn(original, FAKE_TOOL)
        self.tool.write_text(FAKE_TOOL.replace(
            original,
            "authored['placements'][0]['position']['x'] = 0\\n            authored['terrain'] = {'rows': terrain}".replace('\\n', '\n')),
            encoding='utf-8')
        draft = self.source.with_name('unexpected placement.json')
        with self.assertRaisesRegex(StudioError, 'Saved draft differs'):
            self.bridge.save(draft)
        self.assertTrue(draft.exists())
        self.assertEqual(self.bridge.commands, [])

    def test_save_rejects_correctly_hashed_changed_spawn(self):
        original = "authored = dict(world)"
        self.assertIn(original, FAKE_TOOL)
        self.tool.write_text(FAKE_TOOL.replace(
            original,
            "authored = dict(world)\\n            authored['player_spawn'] = {'x': 2, 'y': 0}".replace('\\n', '\n')),
            encoding='utf-8')
        draft = self.source.with_name('unexpected spawn.json')
        with self.assertRaisesRegex(StudioError, 'Saved draft differs'):
            self.bridge.save(draft)
        self.assertTrue(draft.exists())
        self.assertEqual(self.bridge.commands, [])

    def test_replay_rejects_untracked_terminal_commands_before_any_side_effect(self):
        draft = self.source.with_name('untracked save.json')
        for command in (f'save {draft}', 'status', 'list', 'terrain',
                        'help', 'map 0 0', 'quit', 'exit',
                        'move resource.tree.001 3 1 extra', 'paint 1 0 X'):
            with self.subTest(command=command):
                with self.assertRaisesRegex(StudioError, 'Only move, paint, place, remove, spawn, undo and redo'):
                    self.bridge.perform(command)
        self.assertFalse(draft.exists())
        self.assertEqual(self.bridge.commands, [])
        self.assertEqual(self.bridge.placements['resource.tree.001'][1:], (1, 1))
        self.assertEqual(self.bridge.terrain, self.world['terrain']['rows'])
        # The rejected requests have not poisoned later legitimate history.
        self.bridge.paint(1, 0, 'D')
        self.bridge.undo()
        self.assertEqual(self.bridge.terrain, self.world['terrain']['rows'])

    def test_protects_invalid_action_and_history_limit(self):
        with self.assertRaisesRegex(StudioError, 'Invalid placement ID'):
            self.bridge.move('resource.tree.001\nquit', 1, 0)
        self.bridge.commands = ['status'] * 256
        with self.assertRaisesRegex(StudioError, '256-command'):
            self.bridge.undo()

    def test_paint_updates_display_only_after_authoritative_history(self):
        self.bridge.paint(1, 0, 'D')
        self.assertEqual(self.bridge.terrain[0], 'GDGG')
        self.assertEqual(self.bridge.status.split('/')[1:], ['1', '0'])
        # Repainting an identical tile is not an edit and must not add a command.
        self.bridge.paint(1, 0, 'D')
        self.assertEqual(len(self.bridge.commands), 1)
        self.bridge.undo()
        self.assertEqual(self.bridge.terrain[0], 'GGGG')
        self.bridge.redo()
        self.assertEqual(self.bridge.terrain[0], 'GDGG')
        self.assertEqual(json.loads(self.source.read_text()), self.world)

    def test_move_and_paint_share_undo_redo_and_branch_correctly(self):
        self.bridge.move('resource.tree.001', 3, 1)
        self.bridge.paint(1, 0, 'D')
        self.bridge.undo()
        self.assertEqual(self.bridge.terrain[0], 'GGGG')
        self.assertEqual(self.bridge.placements['resource.tree.001'][1:], (3, 1))
        self.bridge.undo()
        self.assertEqual(self.bridge.placements['resource.tree.001'][1:], (1, 1))
        self.bridge.redo()
        self.assertEqual(self.bridge.placements['resource.tree.001'][1:], (3, 1))
        self.bridge.paint(0, 1, 'S')
        self.assertEqual(self.bridge.terrain[1], 'SGWG')
        self.assertEqual(self.bridge.status.split('/')[1:], ['2', '0'])
        # A new paint after undo discards the redo branch in both histories.
        with self.assertRaisesRegex(StudioError, 'no redo available'):
            self.bridge.redo()
        self.assertEqual(self.bridge.commands[-1], 'paint 0 1 S')
        self.bridge.undo()
        self.assertEqual(self.bridge.terrain[1], 'GGWG')
        self.assertEqual(self.bridge.placements['resource.tree.001'][1:], (3, 1))

    def test_requires_authoritative_terrain_response(self):
        self.tool.write_text(FAKE_TOOL.replace("elif op == 'terrain':", "elif op == 'unused':"), encoding='utf-8')
        with self.assertRaisesRegex(StudioError, 'did not return authoritative terrain'):
            StudioBridge(self.tool, self.source)

    def test_requires_complete_authoritative_snapshot(self):
        self.tool.write_text(FAKE_TOOL.replace("elif op == 'snapshot':", "elif op == 'unused':"), encoding='utf-8')
        with self.assertRaisesRegex(StudioError, 'world snapshot'):
            StudioBridge(self.tool, self.source)

    def test_full_snapshot_metadata_drift_is_transactional(self):
        self.tool.write_text(FAKE_TOOL.replace(
            "print(json.dumps(observed))",
            "observed['player_spawn'] = {'x': 3, 'y': 0} if history else world['player_spawn']\n        print(json.dumps(observed))"),
            encoding='utf-8')
        with self.assertRaisesRegex(StudioError, 'unexpected world metadata'):
            self.bridge.paint(1, 0, 'D')
        self.assertEqual(self.bridge.commands, [])
        self.assertEqual(self.bridge.terrain, self.world['terrain']['rows'])

    def test_rejects_incomplete_authoritative_terrain(self):
        self.tool.write_text(FAKE_TOOL.replace("print(row)", "print(row[:-1])"), encoding='utf-8')
        with self.assertRaisesRegex(StudioError, 'malformed authoritative terrain'):
            StudioBridge(self.tool, self.source)

    def test_rejects_disagreement_with_original_source(self):
        self.tool.write_text(FAKE_TOOL.replace("print(row)", "print(row.replace('G', 'D'))"), encoding='utf-8')
        with self.assertRaisesRegex(StudioError, 'terrain differs from the source snapshot'):
            StudioBridge(self.tool, self.source)

    def test_startup_rejects_backend_placement_position_drift(self):
        original = "print(f'{kind_char[kind]}  {name}  ({x}, {y})')"
        altered = "print(f'{kind_char[kind]}  {name}  ({x + 1}, {y})')"
        self.assertIn(original, FAKE_TOOL)
        self.tool.write_text(FAKE_TOOL.replace(original, altered), encoding='utf-8')
        with self.assertRaisesRegex(StudioError, 'placements differ from the source'):
            StudioBridge(self.tool, self.source)

    def test_startup_rejects_backend_placement_kind_drift(self):
        original = "print(f'{kind_char[kind]}  {name}  ({x}, {y})')"
        self.assertIn(original, FAKE_TOOL)
        self.tool.write_text(FAKE_TOOL.replace(
            original, "print(f'R  {name}  ({x}, {y})')"), encoding='utf-8')
        with self.assertRaisesRegex(StudioError, 'placements differ from the source'):
            StudioBridge(self.tool, self.source)

    def test_edit_rejects_spawn_drift_transactionally(self):
        original = "print(f'{kind_char[kind]}  {name}  ({x}, {y})')"
        altered = (
            """print(f'{kind_char[kind]}  {name}  """
            """({x + (1 if history and kind == "npc_spawn" else 0)}, {y})')"""
        )
        self.assertIn(original, FAKE_TOOL)
        self.tool.write_text(FAKE_TOOL.replace(original, altered), encoding='utf-8')
        with self.assertRaisesRegex(StudioError, 'inconsistent world snapshot'):
            self.bridge.paint(1, 0, 'D')
        self.assertEqual(self.bridge.commands, [])
        self.assertEqual(self.bridge.terrain, self.world['terrain']['rows'])
        self.assertEqual(self.bridge.placements['npc.guide.001'][1:], (2, 2))

    def test_edit_rejects_backend_kind_drift(self):
        original = "print(f'{kind_char[kind]}  {name}  ({x}, {y})')"
        altered = (
            """print(f'{"S" if history and kind == "resource" else kind_char[kind]}  """
            """{name}  ({x}, {y})')"""
        )
        self.assertIn(original, FAKE_TOOL)
        self.tool.write_text(FAKE_TOOL.replace(original, altered), encoding='utf-8')
        with self.assertRaisesRegex(StudioError, 'placement kind'):
            self.bridge.paint(1, 0, 'D')
        self.assertEqual(self.bridge.commands, [])
        self.assertEqual(self.bridge.placements['resource.tree.001'][0], 'R')

    def test_edit_rejects_out_of_bounds_backend_position(self):
        original = "print(f'{kind_char[kind]}  {name}  ({x}, {y})')"
        altered = (
            """print(f'{kind_char[kind]}  {name}  """
            """({x + (100 if history and kind == "resource" else 0)}, {y})')"""
        )
        self.assertIn(original, FAKE_TOOL)
        self.tool.write_text(FAKE_TOOL.replace(original, altered), encoding='utf-8')
        with self.assertRaisesRegex(StudioError, 'out-of-bounds placement'):
            self.bridge.paint(1, 0, 'D')
        self.assertEqual(self.bridge.commands, [])
        self.assertEqual(self.bridge.placements['resource.tree.001'][1:], (1, 1))

    def test_rejected_paint_preserves_source_and_history(self):
        with self.assertRaisesRegex(StudioError, 'occupied or invalid tile'):
            self.bridge.paint(1, 1, 'W')
        self.assertEqual(self.bridge.commands, [])
        self.assertEqual(self.bridge.terrain, self.world['terrain']['rows'])
        with self.assertRaisesRegex(StudioError, 'Invalid terrain brush'):
            self.bridge.paint(1, 0, 'X')
        with self.assertRaisesRegex(StudioError, 'outside the map'):
            self.bridge.paint(50, 0, 'W')
        self.assertEqual(self.bridge.commands, [])
        self.assertEqual(json.loads(self.source.read_text()), self.world)


    def test_move_rejects_backend_that_ignores_destination(self):
        original = "placements[name] = (kind, int(sx), int(sy))"
        self.assertIn(original, FAKE_TOOL)
        self.tool.write_text(FAKE_TOOL.replace(original, "placements[name] = (kind, x, y)"),
                             encoding='utf-8')
        with self.assertRaisesRegex(StudioError, 'unexpected move or ground'):
            self.bridge.move('resource.tree.001', 3, 1)
        self.assertEqual(self.bridge.commands, [])
        self.assertEqual(self.bridge.placements['resource.tree.001'][1:], (1, 1))

    def test_move_rejects_accidental_ground_mutation(self):
        original = "print('Moved', name)"
        self.assertIn(original, FAKE_TOOL)
        self.tool.write_text(FAKE_TOOL.replace(
            original, "terrain[0] = 'D' + terrain[0][1:]\\n        print('Moved', name)".replace('\\n', '\n')),
            encoding='utf-8')
        with self.assertRaisesRegex(StudioError, 'ground change'):
            self.bridge.move('resource.tree.001', 3, 1)
        self.assertEqual(self.bridge.commands, [])
        self.assertEqual(self.bridge.terrain, self.world['terrain']['rows'])

    def test_paint_rejects_unexpected_placement_move(self):
        original = "print('Painted', (x, y), glyph)"
        self.assertIn(original, FAKE_TOOL)
        self.tool.write_text(FAKE_TOOL.replace(
            original,
            "placements['resource.tree.001'] = ('resource', 3, 1)\\n        print('Painted', (x, y), glyph)".replace('\\n', '\n')),
            encoding='utf-8')
        with self.assertRaisesRegex(StudioError, 'placement change'):
            self.bridge.paint(1, 0, 'D')
        self.assertEqual(self.bridge.commands, [])
        self.assertEqual(self.bridge.placements['resource.tree.001'][1:], (1, 1))

    def test_rejects_inconsistent_backend_undo_count(self):
        original = "undo: {len(history)}; redo: {len(redone)};"
        self.assertIn(original, FAKE_TOOL)
        self.tool.write_text(FAKE_TOOL.replace(
            original, "undo: 0; redo: {len(redone)};"), encoding='utf-8')
        with self.assertRaisesRegex(StudioError, 'inconsistent undo/redo'):
            self.bridge.move('resource.tree.001', 3, 1)
        self.assertEqual(self.bridge.commands, [])
        self.assertEqual(self.bridge.placements['resource.tree.001'][1:], (1, 1))

    def test_undo_rejects_wrong_earlier_world_revision(self):
        self.bridge.move('resource.tree.001', 3, 1)
        saved_commands = list(self.bridge.commands)
        original = "placements[target] = (placements[target][0], *old)"
        self.assertIn(original, FAKE_TOOL)
        self.tool.write_text(
            FAKE_TOOL.replace(original, "placements[target] = (placements[target][0], 0, 2)"),
            encoding='utf-8')
        # Counts and identities remain legal; only exact observed-state parity catches this.
        with self.assertRaisesRegex(StudioError, 'verified history checkpoint'):
            self.bridge.undo()
        self.assertEqual(self.bridge.commands, saved_commands)
        self.assertEqual(self.bridge.placements['resource.tree.001'][1:], (3, 1))
        self.assertEqual(len(self.bridge._checkpoints), 2)

    def test_redo_rejects_wrong_later_world_revision(self):
        self.bridge.move('resource.tree.001', 3, 1)
        self.bridge.undo()
        saved_commands = list(self.bridge.commands)
        original = "placements[target] = (placements[target][0], *new)"
        self.assertIn(original, FAKE_TOOL)
        self.tool.write_text(
            FAKE_TOOL.replace(original, "placements[target] = (placements[target][0], 0, 2)"),
            encoding='utf-8')
        with self.assertRaisesRegex(StudioError, 'verified history checkpoint'):
            self.bridge.redo()
        self.assertEqual(self.bridge.commands, saved_commands)
        self.assertEqual(self.bridge.placements['resource.tree.001'][1:], (1, 1))
        self.assertEqual(len(self.bridge._checkpoints), 2)

    def test_new_paint_after_undo_replaces_observed_redo_branch(self):
        self.bridge.move('resource.tree.001', 3, 1)
        self.bridge.undo()
        self.bridge.paint(1, 0, 'D')
        self.assertEqual(len(self.bridge._checkpoints), 2)
        self.assertEqual(self.bridge._checkpoints[1][1], ('GDGG', 'GGWG', 'GGGG'))
        self.assertEqual(self.bridge.placements['resource.tree.001'][1:], (1, 1))
        with self.assertRaisesRegex(StudioError, 'no redo available'):
            self.bridge.redo()


class DraftPlaytestInputTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.game = self.root / "game"
        self.game.write_text("placeholder")
        self.target = self.root / "draft.json"
        world = {"terrain": {"rows": ["G"]}, "placements": []}
        self.bridge = Mock(dirty=False, last_saved=self.target,
                           current_snapshot=world, placements={},
                           terrain=["G"], executable=str(self.game))
        self.target.write_text(json.dumps(world))
        self.player = DraftPlaytest()

    def reject_without_open(self):
        with patch("embervale_world_editor.os.open", side_effect=AssertionError("unexpected open")) as read, \
                patch("embervale_world_editor.subprocess.Popen") as spawn:
            with self.assertRaisesRegex(StudioError, "regular saved world draft"):
                self.player.start(self.bridge, self.game)
            read.assert_not_called()
            spawn.assert_not_called()
        self.assertIsNone(self.player.directory)
        self.assertIsNone(self.player.process)

    def test_missing_and_directory(self):
        self.target.unlink()
        self.reject_without_open()
        self.target.mkdir()
        self.reject_without_open()

    @unittest.skipUnless(hasattr(os, "mkfifo"), "named pipes unavailable")
    def test_fifo(self):
        self.target.unlink()
        os.mkfifo(self.target)
        self.reject_without_open()

    def test_links(self):
        self.target.unlink()
        referent = self.root / "referent"
        try:
            self.target.symlink_to(referent)
        except (OSError, NotImplementedError) as error:
            self.skipTest(f"Symbolic links unavailable: {error}")
        self.reject_without_open()
        referent.write_text("not touched")
        self.reject_without_open()
        self.assertEqual(referent.read_text(), "not touched")

    def test_oversized(self):
        with self.target.open("wb") as stream:
            stream.truncate(2 * 1024 * 1024 + 1)
        with patch("embervale_world_editor.os.open", side_effect=AssertionError("unexpected open")) as read, \
                patch("embervale_world_editor.subprocess.Popen") as spawn:
            with self.assertRaisesRegex(StudioError, "2 MiB"):
                self.player.start(self.bridge, self.game)
            read.assert_not_called()
            spawn.assert_not_called()

    def test_growing_file(self):
        stream = Mock()
        stream.__enter__ = Mock(return_value=stream)
        stream.__exit__ = Mock(return_value=False)
        stream.read.return_value = b"x" * (2 * 1024 * 1024 + 1)
        with patch("embervale_world_editor.os.fdopen", return_value=stream), \
                patch("embervale_world_editor.subprocess.Popen") as spawn:
            with self.assertRaisesRegex(StudioError, "2 MiB"):
                self.player.start(self.bridge, self.game)
            stream.read.assert_called_once_with(2 * 1024 * 1024 + 1)
            spawn.assert_not_called()

    def test_valid(self):
        process = Mock()
        process.poll.return_value = 0
        with patch("embervale_world_editor.StudioBridge") as importer, \
                patch("embervale_world_editor.subprocess.Popen", return_value=process) as launch:
            self.player.start(self.bridge, self.game)
            cwd = Path(launch.call_args.kwargs["cwd"])
            snapshot = cwd / "world.json"
            self.assertEqual(snapshot.read_bytes(), self.target.read_bytes())
            importer.assert_called_once_with(self.game.resolve(), snapshot)
            self.assertEqual(launch.call_args.args[0],
                             [str(self.game.resolve()), "--world", str(snapshot),
                              "--no-save", "--profile", "fresh"])
        self.assertEqual(self.player.poll(), 0)
        self.assertFalse(cwd.exists())


class ViewportMathTests(unittest.TestCase):
    def test_access_preview_respects_water_objects_and_cardinal_connectivity(self):
        terrain = ['GWG', 'WGG', 'GGG']
        placements = {'tree': ('R', 1, 1), 'npc': ('N', 2, 1)}
        reached, approaches = inspect_reachability(terrain, placements, (0, 0), 'tree')
        self.assertEqual(reached, {(0, 0)})
        self.assertEqual(approaches, set())
        reached, approaches = inspect_reachability(terrain, placements, (2, 2), 'tree')
        self.assertIn((2, 1), reached)  # actor spawns do not statically block
        self.assertNotIn((1, 1), reached)
        self.assertEqual(approaches, {(2, 1), (1, 2)})
        self.assertEqual(inspect_reachability(terrain, placements, (1, 0))[0], set())

    def test_boundary_grid_after_zoom(self):
        self.assertEqual(tile_at(0, 0, 22, 100, 100), (0, 0))
        self.assertEqual(tile_at(21.9, 21.9, 22, 100, 100), (0, 0))
        self.assertEqual(tile_at(22, 44, 22, 100, 100), (1, 2))
        self.assertEqual(tile_at(2199, 2199, 22, 100, 100), (99, 99))
        for x, y in [(-0.01, 10), (10, -1), (2200, 0), (0, 2200)]:
            self.assertIsNone(tile_at(x, y, 22, 100, 100))
        with self.assertRaises(ValueError):
            tile_at(0, 0, 0, 100, 100)

    def test_scroll_anchor_is_clamped(self):
        self.assertEqual(scroll_fraction(2200, 800, -1), 0)
        self.assertAlmostEqual(scroll_fraction(2200, 800, 1100 - 400), 700 / 2200)
        self.assertAlmostEqual(scroll_fraction(2200, 800, 999999), 1400 / 2200)
        self.assertEqual(scroll_fraction(200, 800, 90), 0)
        self.assertEqual(scroll_fraction(0, 800, 90), 0)

    def test_fit_view_respects_extremes(self):
        self.assertEqual(fitted_tile(800, 600, 100, 100), 6)
        self.assertEqual(fitted_tile(800, 600, 10, 10), 60)
        self.assertEqual(fitted_tile(100, 100, 100, 100), 4)
        self.assertEqual(fitted_tile(10000, 10000, 10, 10), 64)
        with self.assertRaises(ValueError):
            fitted_tile(100, 100, 0, 10)


if __name__ == '__main__':
    unittest.main()
