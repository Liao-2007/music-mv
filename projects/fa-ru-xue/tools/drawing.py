"""Common YUVA sprite format, B-spline outlines and seeded noise."""

import os

import cv2
import numpy as np
from scipy.interpolate import splev, splprep

cv2.setNumThreads(1)
os.makedirs("fx", exist_ok=True)
rng = np.random.default_rng(128)


def save(name, im):
    arr = np.array(im).astype("uint8")
    rgb = arr[:, :, :3].astype("f")
    yuv = cv2.transform(
        rgb,
        np.array(
            [
                [0.183, 0.614, 0.062, 16],
                [-0.1006, -0.339, 0.439, 128],
                [0.4392, -0.3989, -0.0403, 128],
            ],
            "f",
        ),
    )
    with open("fx/" + name, "wb") as f:
        np.array([arr.shape[1], arr.shape[0]], "<i4").tofile(f)
        np.dstack([np.clip(yuv, 0, 255).astype("uint8"), arr[:, :, 3]]).tofile(f)


def noise(w, h, sz):
    return cv2.resize(
        rng.standard_normal((max(2, round(h / sz)), max(2, round(w / sz)))).astype("f"),
        (w, h),
        interpolation=cv2.INTER_CUBIC,
    )


def spline(pts, close=0, n=100):
    sp, _ = splprep(np.array(pts).T, k=min(3, len(pts) - 1), s=0, per=close)
    return list(zip(*splev(np.linspace(0, 1, n), sp)))


def shape(d, pts, fill, outline=None, w=1):
    p = spline(pts + [pts[0]], 1)
    d.polygon(p, fill)
    if outline:
        d.line(p, outline, w)


def line(d, pts, color, width):
    d.line(spline(pts), color, width)


def ellipse(d, x, y, w, h, co):
    d.ellipse((x - w, y - h, x + w, y + h), co)
