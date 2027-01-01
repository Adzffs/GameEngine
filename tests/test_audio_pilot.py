"""Asset checks must survive Python optimization and never repair in check mode."""
import importlib.util
import io
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import mock_open, patch
import wave


SOURCE = Path(__file__).resolve().parents[1] / "tools/audio/build_audio_pilot.py"
spec = importlib.util.spec_from_file_location("build_audio_pilot", SOURCE)
audio = importlib.util.module_from_spec(spec)
spec.loader.exec_module(audio)


def wav_bytes(pcm, rate=48000):
    out = io.BytesIO()
    with wave.open(out, "wb") as wav:
        wav.setparams((1, 2, rate, 0, "NONE", "not compressed"))
        wav.writeframes(struct.pack("<" + "h" * len(pcm), *pcm))
    return out.getvalue()


class AudioPilotTests(unittest.TestCase):
    def setUp(self):
        self.pcm = [0] + [1000] * 1000 + [0]

    def test_valid_clip(self):
        record = audio.describe_clip("test.wav", wav_bytes(self.pcm), self.pcm)
        self.assertEqual(record["frames"], len(self.pcm))
        self.assertEqual(record["peak"], 1000 / 32768)

    def test_invalid_pcm_rejected(self):
        cases = [([], "duration"), ([0] * 960, "duration"),
                 ([0] + [1000] * 24000 + [0], "duration"),
                 ([1] + self.pcm[1:], "endpoints"),
                 (self.pcm[:-1] + [1], "endpoints"),
                 ([0, -9208] + self.pcm[2:], "peak/RMS"),
                 ([0, 9208] + self.pcm[2:], "peak/RMS"),
                 ([0] * len(self.pcm), "peak/RMS")]
        for pcm, reason in cases:
            with self.subTest(reason=reason, frames=len(pcm)):
                with self.assertRaisesRegex(ValueError, reason):
                    audio.describe_clip("test.wav", wav_bytes(pcm), pcm)

    def test_invalid_wav_rejected(self):
        cases = [(b"not WAV", "container"),
                 (wav_bytes(self.pcm, 44100), "format"),
                 (wav_bytes(self.pcm[:-1]), "format"),
                 (wav_bytes([0] + [2000] * 1000 + [0]), "samples"),
                 (wav_bytes(self.pcm)[:-2], "samples")]
        for data, reason in cases:
            with self.subTest(reason=reason):
                with self.assertRaisesRegex(ValueError, reason):
                    audio.describe_clip("test.wav", data, self.pcm)

    def test_noncanonical_wav_rejected(self):
        valid = wav_bytes(self.pcm)
        junk = b"JUNK" + struct.pack("<I", 2) + b"xx"
        cases = {
            "trailing bytes": valid + b"x",
            "extra chunk": valid[:4] + struct.pack("<I", len(valid) - 8 + len(junk))
                + valid[8:36] + junk + valid[36:],
            "RIFF length": valid[:4] + struct.pack("<I", len(valid)) + valid[8:],
            "byte rate": valid[:28] + struct.pack("<I", 1) + valid[32:],
            "block alignment": valid[:32] + struct.pack("<H", 1) + valid[34:],
        }
        for name, data in cases.items():
            with self.subTest(name=name):
                with self.assertRaisesRegex(ValueError, "canonical WAV"):
                    audio.describe_clip("test.wav", data, self.pcm)

    def test_noncanonical_synthesis_preserves_batch(self):
        valid = wav_bytes(self.pcm)
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            directory = root / "assets"
            directory.mkdir()
            old = {"wood-1.wav": b"old wood", "stone-1.wav": b"old stone",
                   "manifest.json": b"old manifest"}
            for name, data in old.items():
                (directory / name).write_bytes(data)
            with patch.object(audio, "ROOT", root), patch.object(audio, "DIRECTORY", directory), \
                    patch.object(audio, "CUES", [("wood", 1), ("stone", 1)]), \
                    patch.object(audio, "synthesize", side_effect=[
                        (valid, self.pcm), (valid + b"x", self.pcm)]):
                with self.assertRaisesRegex(ValueError, "canonical WAV"):
                    audio.build()
            self.assertEqual({p.name: p.read_bytes() for p in directory.iterdir()}, old)

    def test_build_and_check_reject_invalid_synthesis(self):
        pcm = [1] + self.pcm[1:]
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            directory = root / "assets"
            directory.mkdir()
            clip = directory / "wood-1.wav"
            clip.write_bytes(b"preserved")
            with patch.object(audio, "ROOT", root), patch.object(audio, "DIRECTORY", directory), \
                    patch.object(audio, "CUES", [audio.CUES[0]]), \
                    patch.object(audio, "synthesize", return_value=(wav_bytes(pcm), pcm)):
                for check in (False, True):
                    with self.subTest(check=check):
                        with self.assertRaisesRegex(ValueError, "endpoints"):
                            audio.build(check=check)
                        self.assertEqual(clip.read_bytes(), b"preserved")

    def test_late_invalid_clip_preserves_batch(self):
        invalid = [1] + self.pcm[1:]
        for existing in (False, True):
            with self.subTest(existing=existing), tempfile.TemporaryDirectory() as tmp:
                root = Path(tmp)
                directory = root / "assets"
                old = {"wood-1.wav": b"old wood", "stone-1.wav": b"old stone",
                       "manifest.json": b"old manifest"}
                if existing:
                    directory.mkdir()
                    for name, data in old.items():
                        (directory / name).write_bytes(data)
                with patch.object(audio, "ROOT", root), patch.object(audio, "DIRECTORY", directory), \
                        patch.object(audio, "CUES", [("wood", 1), ("stone", 1)]), \
                        patch.object(audio, "synthesize", side_effect=[
                            (wav_bytes(self.pcm), self.pcm), (wav_bytes(invalid), invalid)]):
                    with self.assertRaisesRegex(ValueError, "endpoints"):
                        audio.build()
                if existing:
                    self.assertEqual({p.name: p.read_bytes() for p in directory.iterdir()}, old)
                else:
                    self.assertFalse(directory.exists())

    def test_check_mode_never_repairs_stale_clip(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            directory = root / "assets"
            with patch.object(audio, "ROOT", root), patch.object(audio, "DIRECTORY", directory), \
                    patch.object(audio, "CUES", [("wood", 1, .22, (110,), .48, 25)]):
                audio.build()
                audio.build(check=True)
                clip = directory / "wood-1.wav"
                clip.write_bytes(b"stale")
                manifest = (directory / "manifest.json").read_bytes()
                with self.assertRaisesRegex(ValueError, "Missing/stale sound"):
                    audio.build(check=True)
                self.assertEqual(clip.read_bytes(), b"stale")
                self.assertEqual((directory / "manifest.json").read_bytes(), manifest)


    def test_check_mode_bounded_comparison(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            directory = root / "assets"
            with patch.object(audio, "ROOT", root), patch.object(audio, "DIRECTORY", directory), \
                    patch.object(audio, "CUES", [audio.CUES[0]]):
                audio.build()
                clip = directory / "wood-1.wav"
                manifest = directory / "manifest.json"
                original_clip = clip.read_bytes()
                original_manifest = manifest.read_bytes()
                with patch.object(Path, "read_bytes", side_effect=AssertionError("unbounded binary read")), \
                        patch.object(Path, "read_text", side_effect=AssertionError("unbounded text read")):
                    audio.build(check=True)
                    manifest.write_bytes(original_manifest.replace(b"\r\n", b"\n").replace(b"\n", b"\r\n"))
                    audio.build(check=True)
                    for bad in (original_clip[:-1], original_clip + b"x"):
                        clip.write_bytes(bad)
                        with self.assertRaisesRegex(ValueError, "Missing/stale sound"):
                            audio.build(check=True)
                        with clip.open("rb") as stream:
                            self.assertEqual(stream.read(len(bad) + 1), bad)
                    clip.write_bytes(original_clip)
                    for bad in (original_manifest[:-2], original_manifest + b"x", b"\xff"):
                        manifest.write_bytes(bad)
                        with self.assertRaisesRegex(ValueError, "Missing/stale audio manifest"):
                            audio.build(check=True)
                        with manifest.open("rb") as stream:
                            self.assertEqual(stream.read(len(bad) + 1), bad)

    def test_comparison_limits_requested_read(self):
        for expected in (b"abc", "abc"):
            with self.subTest(expected=expected), patch.object(Path, "is_file", return_value=True), \
                    patch.object(Path, "open", mock_open(read_data=expected)) as opened:
                self.assertTrue(audio.matches_expected_file(Path("fixture"), expected))
                opened().read.assert_called_once_with(len(expected) + 1)


if __name__ == "__main__":
    unittest.main()
