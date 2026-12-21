"""Validate the source digest list, timeline cuts and render prerequisites."""

import math
from pathlib import Path
from PIL import Image
import hashlib
import shutil
import cv2, scipy, numpy

for exe in ["ffmpeg", "ffprobe", "g++"]:
    assert shutil.which(exe), exe
cpu_flags = Path("/proc/cpuinfo").read_text().split()
assert {"avx2", "fma"}.issubset(cpu_flags)
assert Path("/usr/share/fonts/opentype/noto/NotoSerifCJK-Regular.ttc").is_file()
files = sorted(Path("art").glob("*.png"))
assert len(files) == 31
assert Path("ART-SHA256.txt").read_text().splitlines() == [
    hashlib.sha256(f.read_bytes()).hexdigest() + "  " + str(f) for f in files
]
for file in files:
    with Image.open(file) as im:
        assert im.size == (1254, 1254)
        im.verify()
rows = [
    row.split()
    for row in Path("timeline.txt").read_text().splitlines()
    if row.strip() and not row.startswith("#")
]


def tick(x):
    return math.floor(float(x) * 30 + 0.5)


assert rows[-1][1] == "END" and tick(rows[-1][0]) == 8976
assert rows[0][:3] == ["0.00", "petals0", "C"]
ids = set()
for row, nxt in zip(rows, rows[1:]):
    assert len(row) == 10
    start, key, mode, *other = row
    assert Path("art", key[:-1] + ".png").is_file() and key[-1] in "01"
    ids.add(key)
    dur = tick(nxt[0]) - tick(start)
    transition = 0 if mode == "C" else 19 if mode == "P" else int(mode)
    assert 0 <= transition < dur
    for offset in (0, 3):
        x, y, z = map(float, other[offset : offset + 3])
        assert 0 <= x <= 1 and 0 <= y <= 1 and 1 <= z < 3
assert len(ids) == 62 and len(rows) == 97
print(len(files), "pairs,", len(ids), "panels,", len(rows) - 1, "shots, 8976 frames")
