"""Offline regression tests for the footstep audit. Run from the project root."""
import contextlib
import csv
import io
from pathlib import Path
import struct
import tempfile
import unittest
import wave

from Tools.AuditTreads import audit


class FootstepAuditTests(unittest.TestCase):
    def check_step(self, cue_frame, audible=True):
        # Reproduce the last few samples of a slowing Drowned at 120 Hz.
        # The left sole is still four micrometres above the floor at frame 256.
        heights = {254: 1.0, 255: .0157, 256: .0004}
        hz = 120
        frames = hz * 4 - 1
        rate = 48000
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            with (root / "Tread04-120.csv").open("w", newline="", encoding="utf-8") as stream:
                writer = csv.writer(stream)
                writer.writerow("frame cycle leftX leftY leftHeight rightX rightY rightHeight "
                                "side cueX cueY step drag delayMs peakPCM".split())
                for frame in range(1, frames + 1):
                    cue = frame == cue_frame
                    writer.writerow([frame, 0, 0, 0, heights.get(frame, 0), 0, 0, 0,
                                     0 if cue else -1, 0, 0, int(cue), 0, 12, 0])
            pcm = bytearray(frames * (rate // hz) * 4)
            if audible:
                sample = (cue_frame - 1) * (rate // hz) + 12 * rate // 1000
                struct.pack_into("<hh", pcm, sample * 4, 800, -800)
            with wave.open(str(root / "Tread04-120.wav"), "wb") as stem:
                stem.setparams((2, 2, rate, 0, "NONE", "not compressed"))
                stem.writeframes(pcm)
            with contextlib.redirect_stdout(io.StringIO()):
                return audit(root, 4, hz, False)

    def test_first_floor_frame_matches(self):
        self.assertEqual(self.check_step(257), (True, 1, 1, 1, 1))

    def test_near_floor_is_still_early(self):
        self.assertEqual(self.check_step(256), (False, 1, 1, 0, 1))

    def test_next_frame_is_late(self):
        self.assertEqual(self.check_step(258), (False, 1, 1, 0, 1))

    def test_missing_audio_fails_even_with_correct_timing(self):
        self.assertEqual(self.check_step(257, audible=False), (False, 1, 1, 1, 0))
