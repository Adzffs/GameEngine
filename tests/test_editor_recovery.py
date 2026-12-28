"""Journal integrity, ownership and retention tests; no display/backend required."""
import hashlib
import json
import os
import subprocess
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from embervale_recovery import RecoveryStore, RecoveryError, FileLock, state_digest, read_regular, read_packet


class RegularReadTests(unittest.TestCase):
    def test_binary_and_exact_limit(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "data"
            payload = b"a\r\n\x1az\x00"
            path.write_bytes(payload)
            self.assertEqual(read_regular(path, len(payload)), payload)
            with self.assertRaises(RecoveryError):
                read_regular(path, len(payload) - 1)

    def test_directory_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaises(RecoveryError):
                read_regular(Path(directory), 1024)

    @unittest.skipUnless(hasattr(os, "mkfifo") and hasattr(os, "O_NONBLOCK"),
                         "POSIX FIFO support required")
    def test_fifo_and_substituted_fifo_never_block(self):
        # Run in a child so a regression cannot hang the entire test suite.
        probe = """
import sys
from pathlib import Path
from unittest.mock import patch
from embervale_recovery import read_regular, RecoveryError
fifo, regular = map(Path, sys.argv[1:3])
try:
    if sys.argv[3] == "True":
        info = regular.lstat()
        with patch.object(Path, "lstat", return_value=info):
            read_regular(fifo, 1024)
    else:
        read_regular(fifo, 1024)
except RecoveryError:
    sys.exit(0)
sys.exit(1)
"""
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            regular = root / "regular"
            regular.write_bytes(b"ok")
            fifo = root / "fifo"
            os.mkfifo(fifo)
            for substitute in (False, True):
                with self.subTest(substitute=substitute):
                    args = [sys.executable]
                    if sys.flags.optimize:
                        args.append("-O")
                    args.extend(["-c", probe, str(fifo), str(regular), str(substitute)])
                    result = subprocess.run(
                        args, cwd=Path(__file__).resolve().parents[1] / "tools",
                        capture_output=True, timeout=10)
                    self.assertEqual(result.returncode, 0, result.stderr.decode())


    @unittest.skipIf(os.name == "nt", "POSIX rename and descriptor identity required")
    def test_regular_replacement_before_and_after_open(self):
        for replace_before in (True, False):
            with self.subTest(replace_before=replace_before), tempfile.TemporaryDirectory() as directory:
                root = Path(directory)
                path, moved = root / "packet", root / "original"
                path.write_bytes(b"original")
                real_open = os.open
                opened = []

                def replace():
                    path.rename(moved)
                    path.write_bytes(b"replaced")

                def substitute(name, flags):
                    if replace_before:
                        replace()
                    fd = real_open(name, flags)
                    opened.append(fd)
                    if not replace_before:
                        replace()
                    return fd

                with patch("os.open", side_effect=substitute):
                    with self.assertRaisesRegex(RecoveryError, "replaced"):
                        read_regular(path, 1024)
                self.assertEqual(len(opened), 1)
                with self.assertRaises(OSError):
                    os.fstat(opened[0])
                self.assertEqual(path.read_bytes(), b"replaced")
                self.assertEqual(moved.read_bytes(), b"original")

    @unittest.skipIf(os.name == "nt", "POSIX rename and descriptor identity required")
    def test_regular_replacement_during_read(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            path, moved = root / "packet", root / "original"
            path.write_bytes(b"original")
            real_fdopen = os.fdopen
            opened = []

            def substitute(fd, *args, **kwargs):
                opened.append(fd)
                stream = real_fdopen(fd, *args, **kwargs)
                path.rename(moved)
                path.write_bytes(b"replaced")
                return stream

            with patch("os.fdopen", side_effect=substitute):
                with self.assertRaisesRegex(RecoveryError, "replaced"):
                    read_regular(path, 1024)
            self.assertEqual(len(opened), 1)
            with self.assertRaises(OSError):
                os.fstat(opened[0])
            self.assertEqual(path.read_bytes(), b"replaced")
            self.assertEqual(moved.read_bytes(), b"original")

class FileLockTests(unittest.TestCase):
    def test_create_reuse_and_contention(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "owner.lock"
            with FileLock(path, create=True):
                with self.assertRaises(RecoveryError):
                    FileLock(path)
            before = path.stat()
            with FileLock(path, create=True):
                pass
            self.assertEqual(path.stat().st_ino, before.st_ino)
            self.assertEqual(path.read_bytes(), b"")

    def test_hardlinked_lock_preserves_both_names(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            target, path = root / "outside", root / "owner.lock"
            target.write_bytes(b"preserve")
            try:
                os.link(target, path)
            except OSError:
                self.skipTest("hardlinks unavailable")
            for create in (False, True):
                with self.subTest(create=create):
                    with self.assertRaises(RecoveryError):
                        FileLock(path, create=create)
            self.assertEqual(path.read_bytes(), b"preserve")
            self.assertEqual(target.read_bytes(), b"preserve")
            self.assertTrue(os.path.samefile(path, target))

    def test_symbolic_and_directory_locks_refused(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            target, path = root / "outside", root / "owner.lock"
            target.write_bytes(b"preserve")
            path.mkdir()
            with self.assertRaises(RecoveryError):
                FileLock(path, create=True)
            path.rmdir()
            try:
                path.symlink_to(target)
            except OSError:
                self.skipTest("symlinks unavailable")
            with self.assertRaises(RecoveryError):
                FileLock(path, create=True)
            self.assertTrue(path.is_symlink())
            self.assertEqual(target.read_bytes(), b"preserve")

    @unittest.skipUnless(hasattr(os, "mkfifo"), "POSIX FIFO support required")
    def test_fifo_refused_before_open(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "owner.lock"
            os.mkfifo(path)
            with patch("os.open", side_effect=AssertionError("must not open FIFO")):
                with self.assertRaises(RecoveryError):
                    FileLock(path, create=True)
            self.assertTrue(path.exists())

    @unittest.skipIf(os.name == "nt", "POSIX descriptor identity required")
    def test_replaced_lock_name_refused_and_descriptor_released(self):
        import fcntl
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            path, moved = root / "owner.lock", root / "original.lock"
            path.write_bytes(b"")
            real_flock = fcntl.flock
            def replace_after_acquire(descriptor, operation):
                real_flock(descriptor, operation)
                path.rename(moved)
                path.write_bytes(b"")
            with patch("fcntl.flock", side_effect=replace_after_acquire):
                with self.assertRaises(RecoveryError):
                    FileLock(path)
            self.assertFalse(os.path.samefile(path, moved))
            with FileLock(moved), FileLock(path):
                pass


class PacketTests(unittest.TestCase):
    def test_duplicate_keys_rejected_even_with_matching_checksum(self):
        payload = {"format": 1, "session": "example", "resolved": True}
        digest = state_digest(payload)
        encoded = json.dumps(payload)
        cases = [
            '{"payload":{},"payload":' + encoded + ',"sha256":"' + digest + '"}',
            '{"payload":' + encoded + ',"sha256":"bad","sha256":"' + digest + '"}',
            '{"payload":{"format":1,"session":"example","resolved":false,"resolved":true},"sha256":"' + digest + '"}',
            '{"payload":{"format":1,"format":1,"session":"example","resolved":true},"sha256":"' + digest + '"}',
        ]
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "packet.json"
            for data in cases:
                with self.subTest(data=data):
                    path.write_text(data, encoding="utf-8")
                    with self.assertRaisesRegex(RecoveryError, "damaged"):
                        read_packet(path)
                    self.assertEqual(path.read_text(encoding="utf-8"), data)
            path.write_text(json.dumps({"payload": payload, "sha256": digest}), encoding="utf-8")
            self.assertEqual(read_packet(path), payload)

    def test_non_object_envelope_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "packet.json"
            for data in ('null', '["payload", "sha256"]', '42', '"payload"'):
                with self.subTest(data=data):
                    path.write_text(data, encoding="utf-8")
                    with self.assertRaises(RecoveryError):
                        read_packet(path)


class RecoveryJournalTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix="embervale-recovery-unit-")
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)
        self.source = self.root / "source.json"
        self.source.write_bytes(b'{"private":"base"}')
        self.store = RecoveryStore(self.root / "recovery")
        self.bridge = SimpleNamespace(source=self.source, original_bytes=self.source.read_bytes(),
            hash=hashlib.sha256(self.source.read_bytes()).hexdigest(),
            commands=[], current_snapshot={"revision": 0}, dirty=True)

    def writer(self):
        writer = self.store.writer(self.bridge)
        self.addCleanup(writer.close)
        return writer

    def edit(self, writer, count):
        self.bridge.commands.append(f"paint {count} 1 S")
        self.bridge.current_snapshot = {"revision": count}
        writer.checkpoint(self.bridge)

    def test_store_is_lazy_and_repeated_display_does_not_write(self):
        self.assertFalse(self.store.root.exists())
        writer = self.writer()
        self.edit(writer, 1)
        def contents():
            # Windows byte-range locks also exclude readers. Inspect the live
            # lock's identity/metadata without opening its locked byte range.
            return {p.name: (p.stat().st_ino, p.stat().st_size, p.stat().st_mtime_ns,
                             None if p.name == "owner.lock" else p.read_bytes())
                    for p in writer.folder.iterdir()}
        before = contents()
        writer.checkpoint(self.bridge)
        self.assertEqual(before, contents())

    def test_three_generations_and_live_window_isolation(self):
        first = self.writer()
        for n in range(1, 6):
            self.edit(first, n)
        second = self.writer()
        second.checkpoint(self.bridge)
        self.assertEqual(self.store.candidates(self.source), [])
        first.close()
        copies = self.store.candidates(self.source)
        self.assertEqual([c.payload["sequence"] for c in copies], [5, 4, 3])
        self.assertTrue(all(c.folder == first.folder for c in copies))
        second.close()
        self.assertEqual(len(self.store.candidates(self.source)), 4)

    def test_partial_and_corrupt_newest_leave_previous_valid_copy(self):
        writer = self.writer()
        self.edit(writer, 1)
        self.edit(writer, 2)
        newest = sorted(writer.folder.glob("[0-9]*.json"))[-1]
        newest.write_bytes(b'{"partial":')
        (writer.folder / ("a" * 32 + ".tmp")).write_bytes(b"incomplete")
        writer.close()
        copies = self.store.candidates(self.source)
        self.assertEqual(len(copies), 1)
        self.assertEqual(copies[0].payload["snapshot_sha256"], state_digest({"revision": 1}))
        self.assertTrue(self.store.diagnostics)

    def test_failed_commit_preserves_previous_bytes_and_retries_latest_state(self):
        writer = self.writer()
        self.edit(writer, 1)
        original = next(writer.folder.glob("[0-9]*.json"))
        before = original.read_bytes()
        with patch("embervale_recovery.os.replace", side_effect=OSError("storage unavailable")):
            with self.assertRaises(OSError):
                self.edit(writer, 2)
        self.assertEqual(original.read_bytes(), before)
        writer.checkpoint(self.bridge)
        writer.close()
        self.assertEqual(self.store.candidates(self.source)[0].payload["snapshot_sha256"],
                         state_digest({"revision": 2}))

    def test_storage_limit_keeps_last_valid_copy(self):
        writer = self.writer()
        self.edit(writer, 1)
        original = next(writer.folder.glob("[0-9]*.json")).read_bytes()
        with patch("embervale_recovery.MAX_STORE", 1):
            with self.assertRaisesRegex(RecoveryError, "32 MiB"):
                self.edit(writer, 2)
        self.assertEqual(next(writer.folder.glob("[0-9]*.json")).read_bytes(), original)

    def test_resolved_session_is_terminal_and_only_its_files_are_collected(self):
        first = self.writer()
        self.edit(first, 1)
        first.close()
        second = self.writer()
        second.checkpoint(self.bridge)
        second.close()
        candidate = next(c for c in self.store.candidates(self.source) if c.folder == first.folder)
        self.store.resolve(candidate)
        self.assertTrue(first.folder.exists())
        self.assertEqual([c.folder for c in self.store.candidates(self.source)], [second.folder])
        third = self.writer()
        self.assertFalse(first.folder.exists())
        self.assertTrue(second.folder.exists())
        third.resolve()

    def test_copy_cannot_be_discarded_while_owner_is_alive(self):
        writer = self.writer()
        self.edit(writer, 1)
        writer.close()
        candidate = self.store.candidates(self.source)[0]
        with FileLock(candidate.folder / "owner.lock"):
            with self.assertRaises(RecoveryError):
                self.store.resolve(candidate)
        self.assertTrue((candidate.folder / candidate.filename).exists())

    def test_discard_refuses_replaced_generation_until_selection_is_refreshed(self):
        writer = self.writer()
        self.edit(writer, 1)
        self.edit(writer, 2)
        writer.close()
        selected = self.store.candidates(self.source)[0]
        packet = selected.folder / selected.filename

        # A different, internally valid journal now occupies the selected name.
        # Its checksum is correct, so integrity screening alone cannot detect
        # that it is not the copy the user chose to discard.
        envelope = json.loads(packet.read_bytes())
        envelope["payload"]["commands"][-1] = "paint 3 1 S"
        envelope["payload"]["snapshot_sha256"] = state_digest({"revision": 3})
        envelope["sha256"] = state_digest(envelope["payload"])
        packet.write_text(json.dumps(envelope), encoding="utf-8")
        before = {p.name: p.read_bytes()
                  for p in selected.folder.glob("[0-9]*.json")}
        self.assertEqual(len(before), 2)

        with self.assertRaisesRegex(RecoveryError, "selection changed"):
            self.store.resolve(selected)
        self.assertEqual({p.name: p.read_bytes()
                          for p in selected.folder.glob("[0-9]*.json")}, before)
        self.assertFalse((selected.folder / "resolved.json").exists())
        self.assertEqual(self.source.read_bytes(), b'{"private":"base"}')

        refreshed = self.store.candidates(self.source)
        self.assertEqual(len(refreshed), 2)
        self.assertEqual(refreshed[0].filename, selected.filename)
        self.assertNotEqual(refreshed[0].payload, selected.payload)
        self.store.resolve(refreshed[0])
        self.assertEqual(self.store.candidates(self.source), [])
        self.assertTrue((selected.folder / "resolved.json").exists())
        self.assertEqual(list(selected.folder.glob("[0-9]*.json")), [])
        self.assertEqual(self.source.read_bytes(), b'{"private":"base"}')

    def test_changed_or_missing_source_is_flagged_without_mutation(self):
        writer = self.writer()
        self.edit(writer, 1)
        writer.close()
        candidate = self.store.candidates(self.source)[0]
        self.assertFalse(candidate.base_changed())
        self.source.write_bytes(b"external changed bytes")
        self.assertTrue(candidate.base_changed())
        self.source.unlink()
        self.assertTrue(candidate.base_changed())
        self.assertEqual(len(self.store.candidates(self.source)), 1)

    def test_tampered_commands_and_identity_are_rejected_even_with_new_checksum(self):
        for change in [
            {"commands": ["recover-copy injected.json"]},
            {"commands": ["paint 1 1 S\nsave injected.json"]},
            {"commands": ["undo"] * 257},
            {"source": str(self.root / "other.json")},
            {"base_sha256": "0" * 64},
            {"format": 999},
        ]:
            with self.subTest(change=change):
                writer = self.writer()
                self.bridge.commands = []
                self.edit(writer, 1)
                packet = next(writer.folder.glob("[0-9]*.json"))
                envelope = json.loads(packet.read_bytes())
                envelope["payload"].update(change)
                envelope["sha256"] = state_digest(envelope["payload"])
                packet.write_text(json.dumps(envelope))
                writer.close()
                self.assertFalse(any(c.folder == writer.folder for c in self.store.candidates(self.source)))
        self.assertEqual(self.source.read_bytes(), b'{"private":"base"}')

    def test_unknown_files_and_symlinks_are_preserved(self):
        writer = self.writer()
        self.edit(writer, 1)
        outside = self.root / "outside.json"
        outside.write_bytes(b"outside")
        packet = next(writer.folder.glob("[0-9]*.json"))
        packet.unlink()
        try:
            packet.symlink_to(outside)
        except OSError:
            self.skipTest("symlinks unavailable")
        writer.close()
        self.assertEqual(self.store.candidates(self.source), [])
        self.assertEqual(outside.read_bytes(), b"outside")
        link = self.root / "linked-recovery"
        link.symlink_to(self.store.root, target_is_directory=True)
        with self.assertRaises(RecoveryError):
            RecoveryStore(link)

    def test_corrupt_resolution_does_not_authorize_cleanup(self):
        writer = self.writer()
        self.edit(writer, 1)
        packet = next(writer.folder.glob("[0-9]*.json"))
        (writer.folder / "resolved.json").write_bytes(b"partial receipt")
        writer.close()
        self.assertEqual(self.store.candidates(self.source), [])
        another = self.writer()
        self.assertTrue(packet.exists())
        self.assertTrue(writer.folder.exists())
        another.resolve()


if __name__ == "__main__":
    unittest.main()
