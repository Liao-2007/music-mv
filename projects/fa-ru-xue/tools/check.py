"""Check the original timeline and storyboards without downloading dependencies."""

import math
import struct
from pathlib import Path


def require(ok, description):
    if not ok:
        raise SystemExit(description)


frames = 8978
boards = set()
for path in Path("art").glob("*.png"):
    with path.open("rb") as f:
        hdr = f.read(24)
    require(
        hdr[:8] == b"\x89PNG\r\n\x1a\n" and struct.unpack(">II", hdr[16:]) == (1254, 1254),
        f"Bad PNG dimensions: {path}",
    )
    boards.update(path.stem + str(i) for i in [0, 1])

seen = set()
prev = -1
prev_end = 0
lines = Path("cuts").read_text().splitlines()
for n, line in enumerate(lines, 1):
    row = line.split()
    require(len(row) == 11, f"Line {n} needs 11 fields")
    t, name, *coords, transition, duration, fx = row
    require(name in boards, f"Unknown plate: {name}")
    seen.add(name)
    require(
        transition in ("cut", "soft", "flash", "black", "brush", "rev", "iris", "sink"),
        f"Unknown transition: {transition}",
    )
    start = math.floor(float(t) * 30 + 0.5)
    length = math.floor(float(duration) * 30 + 0.5)
    require(
        start > prev and prev_end <= start and 0 <= length and start + length < frames,
        f"Invalid timing at line {n}",
    )
    require(
        (n != 1 or start == length == 0) and (transition == "cut") == (length == 0),
        f"Invalid transition at line {n}",
    )
    for i, v in enumerate(map(float, coords)):
        require((1 <= v <= 10) if i % 3 == 2 else (0 <= v <= 1), f"Camera out of range at line {n}")
    prev, prev_end = start, start + length
require(
    len(lines) == 73 and len(boards) == 40 and boards == seen, "Expected 73 shots and all 40 plates"
)
print(f"{len(lines)} shots, {len(seen)} plates, {frames} frames, {frames / 30:.3f} seconds")
