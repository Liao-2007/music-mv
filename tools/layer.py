"""Foreground branches, lattice screen and willow leaves."""

import itertools
import math
import random

from drawing import ellipse, save, shape
from PIL import Image, ImageDraw, ImageFilter

random.seed(3087)
uniform = random.uniform


def blur(im, r):
    return im.convert("RGBa").filter(ImageFilter.GaussianBlur(r)).convert("RGBA")


def flowerbrush():
    im = Image.new("RGBA", (1440, 880))
    d = ImageDraw.Draw(im)

    def flower(x, y, size):
        angle = uniform(0, math.pi)
        p = uniform(0.4, 0.98)
        sz = int(size)
        r, g, b = random.choice(
            [(255, 171, 159), (255, 209, 184), (255, 188, 165), (248, 118, 119), (255, 220, 196)]
        )
        for i in range(5):
            a = i * math.pi * 0.4 + angle

            def at(s, h, a=a):
                return x + sz * (math.cos(a) * h - math.sin(a) * s), y + p * sz * (
                    math.sin(a) * h + math.cos(a) * s
                )

            shape(
                d,
                [
                    at(0, 0.03),
                    at(-0.41, 0.47),
                    at(-0.42, 0.93),
                    at(-0.2, 1.03),
                    at(0.04, 0.98),
                    at(0.27, 1.08),
                    at(0.51, 0.83),
                    at(0.39, 0.49),
                ],
                (r, g, b, 255),
                "#ffa282",
                2,
            )
            for k in range(6):
                d.line(
                    [at(0, 0.09), at(uniform(-0.3, 0.3), uniform(0.37, 0.83))], (220, 106, 97), 3
                )
        ellipse(d, x, y, sz * 0.29, sz * 0.26, "#b32a31")
        for i in range(19):
            a = i * math.pi / 9
            hh = uniform(0.17, 0.48) * size
            xx = x + math.cos(a) * hh
            yy = y + math.sin(a) * hh * p
            d.line([x, y, xx, yy], "#fcc279", 1)
            ellipse(d, xx, yy, max(1, size * 0.036), max(1, size * 0.036), "#ffed93")

    def limb(x, y, l, a, w, depth):
        pts = [(x, y)]
        for i in range(11):
            a += uniform(-0.26, 0.22)
            x += math.cos(a) * l / 11
            y += math.sin(a) * l / 11
            pts.append((x, y))
        for j, ((x1, y1), (x2, y2)) in enumerate(itertools.pairwise(pts)):
            thick = int(w * (1 - j / 13) + 2)
            d.line((x1, y1, x2, y2), "#381f26", thick)
            d.line(
                (x1, y1 - thick * 0.3, x2, y2 - thick * 0.3), "#824337", max(1, int(thick * 0.22))
            )
            if depth and j in (3, 6, 9):
                limb(
                    x2,
                    y2,
                    uniform(0.32, 0.51) * l,
                    a + uniform(0.38, 1.04) * (-1 if j == 6 else 1),
                    w * 0.43,
                    depth - 1,
                )
            if depth == 0 and j in (1, 4, 7, 10):
                sz = uniform(19, 56)
                flower(x2, y2, sz)
                if j == 10:
                    flower(x2 + sz * 0.65, y2 - sz * 0.63, sz * 0.61)

    limb(-55, 196, 1101, 0.16, 46, 2)
    limb(-15, 12, 661, 0.39, 44, 2)
    return im


im = flowerbrush()
save("blossom", blur(im, 8))
im = Image.new("RGBA", (830, 2190))
d = ImageDraw.Draw(im)


def bar(x, y, z, t):
    d.rectangle((x, y, z, t), "#170f18")
    d.line((x, y, x, t), "#553029", 6)
    d.line((z, y, z, t), "#c26737", 4)


for i in range(-1, 6):
    y = i * 414
    bar(15, y, 732, y + 38)
    bar(15, y + 103, 442, y + 139)
    bar(442, y + 103, 480, y + 414)
    bar(551, y, 593, y + 310)
    bar(551, y + 282, 754, y + 312)
bar(20, 0, 339, 2190)
bar(360, 0, 399, 2190)
bar(703, 0, 796, 2190)
save("screen", blur(im, 10))
im = Image.new("RGBA", (1350, 1050))
d = ImageDraw.Draw(im)
for i in range(4):
    x = uniform(-50, 848)
    y = -72
    vec = uniform(-1.45, 0.15)
    for j in range(21):
        nx = x + uniform(-8, 43)
        ny = y + uniform(24, 56)
        d.line([x, y, nx, ny], "#2c3930", 4)
        x = nx
        y = ny
        for a in (-1, 1):
            len1 = uniform(56, 185)
            x2 = x + len1 * uniform(0.4, 1) * a
            y2 = y + len1 * 0.53
            shape(
                d,
                [
                    (x, y),
                    (x2 - a * len1 * 0.6, y + 13),
                    (x2, y2),
                    (x2 - a * len1 * 0.5, y + len1 * 0.29),
                ],
                random.choice(["#172932", "#2a3733", "#475044", "#172323"]),
            )
save("willow", blur(im, 6))
