"""Pipe the selected plates as limited-range, BT.709, 4:2:0 in memory."""

import sys, os
import numpy as np, cv2
from pathlib import Path

cv2.setNumThreads(1)


def parts(path):
    im = cv2.imread(str(path))
    if im is None:
        raise FileNotFoundError(str(path))
    h, w = im.shape[:2]
    mid = h // 2
    lo = mid - 40
    d = cv2.absdiff(im[lo : mid + 40], im[lo - 1 : mid + 39]).mean(axis=(1, 2))
    m = lo + d.argmax()
    print(path.stem, w, h, m, round(d.max(), 2), file=sys.stderr, flush=True)
    return (im[3 : m - 5, 2 : w - 2], im[m + 5 : -3, 2 : w - 2])


def emit(im, soft):
    h, w = im.shape[:2]
    oh = 2 * round(W * 9 / 16 * 0.559)
    ow = 2 * round(oh * w / h / 2)
    bgr = cv2.resize(im, (ow, oh), interpolation=cv2.INTER_LANCZOS4)
    if soft:
        bgr = cv2.GaussianBlur(bgr, (0, 0), ow * 0.0058)
    else:
        base = cv2.GaussianBlur(bgr, (0, 0), max(1.0, ow / 1850))
        bgr = cv2.addWeighted(bgr, 1.23, base, -0.23, 0)
    f = sys.stdout.buffer
    f.write(np.array([ow, oh], "<i4").tobytes())
    f.write(
        cv2.transform(bgr, np.float32([[0.062, 0.614, 0.183, 16]]))
        .clip(16, 235)
        .tobytes()
    )
    small = cv2.resize(bgr, (ow // 2, oh // 2), interpolation=cv2.INTER_AREA)
    for mat in ((0.439, -0.339, -0.1006, 128), (-0.0403, -0.3989, 0.4392, 128)):
        f.write(cv2.transform(small, np.float32([mat])).clip(16, 240).tobytes())


if __name__ == "__main__":
    if sys.argv[1] == "check":
        for p in sorted(Path("art").glob("*.png")):
            parts(p)
    else:
        W = int(sys.argv[1])
        prev = ""
        for token in sys.argv[2:]:
            name = token.strip("+")
            root = name[:-1]
            if root != prev:
                two = parts(Path("art") / (root + ".png"))
                prev = root
            im = two[int(name[-1])]
            emit(im, token.endswith("+"))
