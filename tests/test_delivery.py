"""Exercise the same byte boundaries, hashes and ordering without using media files."""

import hashlib
import json
import tempfile
import unittest
import zipfile
from pathlib import Path
from unittest.mock import patch

from delivery import pack


class Delivery(unittest.TestCase):
    def test_roundtrip(self):
        with tempfile.TemporaryDirectory() as tmp:
            src = Path(tmp) / "test.mp4"
            data = bytes(range(256)) * 19
            src.write_bytes(data)
            out = Path(tmp) / "out"
            with patch.object(pack, "PART", 1024), patch.object(pack, "CHUNK", 128):
                pack.package(src, out)
                with self.assertRaises(FileExistsError):
                    pack.package(src, out)
            parts = sorted(out.glob("FaRuXue-Part-*.zip"))
            self.assertEqual(len(parts), 5)
            joined = bytearray()
            batch = (out / "Merge-FaRuXue-4K.bat").read_text(encoding="utf-8")
            names = []
            for i, path in enumerate(parts, 1):
                name = f"FaRuXue-4K.mp4.{i:03}"
                names.append(f'"{name}"')
                with zipfile.ZipFile(path) as z:
                    joined.extend(z.read(name))
            self.assertIn("+".join(names), batch)
            self.assertIn(hashlib.sha256(data).hexdigest(), batch)
            self.assertEqual(joined, data)
            chunks = json.loads((out / "blocks.json").read_text())
            self.assertEqual(sum(row[0] for row in chunks), len(data))
            for i, (length, checksum) in enumerate(chunks):
                self.assertEqual(
                    hashlib.sha256(data[i * 128 : i * 128 + length]).hexdigest(), checksum
                )
