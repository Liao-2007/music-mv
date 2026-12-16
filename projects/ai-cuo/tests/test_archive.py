from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from tools.boards import frame, intervals, read_edit
from tools.verify import sha256, verify


class Archive(unittest.TestCase):
    def test_matching_transitions(self):
        spans, cue = intervals(read_edit())
        self.assertEqual(len(cue), 95)
        self.assertEqual(frame("164.69"), 3953)
        self.assertEqual(spans["shower1"][0][0], 3953)
        for key in ("gown", "tokens", "tree"):
            start, end, _ = spans[key + "0"][-1]
            later, stop, _ = spans[key + "1"][0]
            self.assertTrue(start < later < end < stop)

    def test_corrupted_copy_fails(self):
        with TemporaryDirectory() as directory:
            copy = Path(directory) / "sample"
            copy.write_bytes(b"abc")
            digest = sha256(copy)
            verify(copy, digest)
            copy.write_bytes(b"abd")
            with self.assertRaises(ValueError):
                verify(copy, digest)
