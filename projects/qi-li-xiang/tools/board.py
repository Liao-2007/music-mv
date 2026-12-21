"""Sample one composed frame per cut using the silent 720p build."""

from pathlib import Path
import subprocess as sp
import math

items = [
    r.split()
    for r in Path("timeline.txt").read_text().splitlines()
    if r.strip() and not r.startswith("#")
]
frames = [math.floor(float(r[0]) * 30 + 0.5) for r in items]
sample = [(a + b) // 2 for a, b in zip(frames, frames[1:])]
sample[38] = frames[39] - 3
sample[-1] = frames[-2] + 110
dest = Path("docs/frames")
dest.mkdir(exist_ok=True, parents=True)
with sp.Popen(
    ["build/film-1280", "stills", *[str(k / 30) for k in sample]], stdout=sp.PIPE
) as p:
    sp.run(
        [
            "ffmpeg",
            "-v",
            "error",
            "-f",
            "rawvideo",
            "-video_size",
            "1280x720",
            "-pixel_format",
            "yuv420p",
            "-framerate",
            "30",
            "-i",
            "pipe:0",
            "-vf",
            "scale=768:432:flags=lanczos:in_color_matrix=bt709:out_color_matrix=bt601:out_range=pc,format=yuvj420p",
            "-q:v",
            "3",
            "-y",
            str(dest / "%03d.jpg"),
        ],
        stdin=p.stdout,
        check=True,
    )
    assert p.wait() == 0
assert all((dest / ("%03d.jpg" % k)).is_file() for k in range(1, len(items)))
print(len(sample), "frame stills")
