import subprocess as s
import sys

import numpy as np
from PIL import Image

names = [336, 720, 1473, 2089, 2609, 3385, 4406, 5043, 5568, 6198, 6679, 7319, 8121, 8512, 8764]
out = Image.new("RGB", (3 * 384, 5 * 216))
log = []
for i, number in enumerate(names):
    cmd = [
        "ffmpeg",
        "-threads",
        "2",
        "-v",
        "error",
        "-xerror",
        "-ss",
        "%.8f" % (number / 30),
        "-i",
        sys.argv[1],
        "-map",
        "0:v:0",
        "-frames:v",
        "1",
        "-f",
        "rawvideo",
        "-pix_fmt",
        "yuv420p",
        "pipe:1",
    ]
    clip = s.check_output(cmd)
    assert len(clip) == 3840 * 2160 * 3 // 2
    src = s.check_output(["./build/movie", str(number), str(number + 1)], stderr=s.DEVNULL)
    a = np.frombuffer(clip, "uint8", count=3840 * 2160)
    b = np.frombuffer(src, "uint8", count=3840 * 2160)
    psnr = 10 * np.log10(65025 / np.square(a.astype("f") - b).mean())
    log.append(psnr)
    print(number, round(float(psnr), 2), round(float(np.mean(a)), 3), flush=True)
    arr = s.check_output(
        [
            "ffmpeg",
            "-v",
            "error",
            "-f",
            "rawvideo",
            "-s",
            "3840x2160",
            "-pix_fmt",
            "yuv420p",
            "-i",
            "pipe:0",
            "-vf",
            "scale=384:216:in_color_matrix=bt709:flags=area",
            "-pix_fmt",
            "rgb24",
            "-f",
            "rawvideo",
            "pipe:1",
        ],
        input=clip,
    )
    out.paste(Image.frombytes("RGB", (384, 216), arr), (384 * (i % 3), 216 * (i // 3)))
out.save("build/encoded.jpg", quality=94)
print("avg", np.mean(log), "minimum", np.min(log))
