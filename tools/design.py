"""Draw the butterfly, petals, lantern, lettering, paper and transition maps."""

import math

import cv2
import numpy as np
from assets import asset
from drawing import ellipse, line, noise, rng, save, shape
from PIL import Image, ImageDraw, ImageFilter, ImageFont

brush = str(asset("font"))


def makewing():
    im = Image.new("RGBA", (600, 740))
    d = ImageDraw.Draw(im)
    ink = "#391922"
    gold = "#ffc878"
    shape(
        d,
        [
            (23, 344),
            (135, 296),
            (345, 347),
            (442, 425),
            (403, 530),
            (366, 582),
            (315, 613),
            (267, 630),
            (180, 722),
            (184, 633),
            (117, 608),
            (76, 502),
        ],
        "#8e061a",
        ink,
        7,
    )
    shape(
        d,
        [
            (19, 367),
            (78, 415),
            (118, 548),
            (169, 587),
            (243, 580),
            (314, 558),
            (368, 492),
            (386, 418),
            (316, 360),
        ],
        "#ef3419",
        gold,
        4,
    )
    for i, (x, y) in enumerate(
        [(377, 434), (353, 509), (300, 555), (233, 586), (162, 596), (101, 540)]
    ):
        line(d, [(23, 347), (80 + 0.52 * (x - 80), 354 + 0.38 * (y - 354)), (x, y)], ink, 5)
        line(d, [(23, 347), (80 + 0.52 * (x - 80), 351 + 0.38 * (y - 354)), (x, y - 3)], gold, 2)
        ellipse(d, x + 12, y + 19, 9, 13, gold)
    shape(
        d,
        [
            (16, 330),
            (88, 212),
            (214, 97),
            (355, 43),
            (501, 21),
            (572, 23),
            (572, 82),
            (530, 175),
            (500, 224),
            (478, 283),
            (442, 334),
            (425, 374),
            (356, 399),
            (192, 394),
            (77, 377),
            (19, 367),
        ],
        "#500c1b",
        ink,
        9,
    )
    shape(
        d,
        [
            (27, 337),
            (116, 201),
            (267, 89),
            (422, 54),
            (519, 52),
            (494, 132),
            (461, 198),
            (421, 261),
            (404, 299),
            (362, 352),
            (226, 370),
            (90, 366),
        ],
        "#ea2011",
        gold,
        4,
    )
    shape(
        d,
        [(32, 345), (231, 134), (299, 126), (249, 194), (213, 268), (239, 339), (115, 357)],
        "#ff6324",
    )
    for i, (x, y) in enumerate(
        [
            (439, 46),
            (501, 54),
            (489, 135),
            (455, 198),
            (421, 255),
            (399, 304),
            (350, 354),
            (250, 375),
        ]
    ):
        mid = (220 + (i % 2) * 6, 140 + i * 31)
        line(
            d, [(18, 344), mid, (x - 0.18 * (x - 180), y + 0.12 * (340 - y)), (x, y)], "#83061a", 7
        )
        line(
            d,
            [
                (18, 343),
                (mid[0], mid[1] - 3),
                (x - 0.18 * (x - 180), y + 0.12 * (335 - y)),
                (x, y - 3),
            ],
            gold,
            2,
        )
    for x, y in [
        (533, 57),
        (525, 112),
        (494, 172),
        (462, 228),
        (439, 273),
        (420, 313),
        (393, 353),
        (357, 377),
        (317, 383),
        (268, 388),
        (210, 388),
        (151, 383),
    ]:
        ellipse(d, x, y, 10, 14, gold)
        ellipse(d, x, y, 6, 9, "#ffe9b0")
    for i in range(33):
        x = rng.integers(158, 435)
        y = 26 + (435 - x) ** 1.27 / 5
        ellipse(d, x, y, 2, 2, "#fff1bf")
    a = np.array(im).astype("f")
    a[:, :, :3] += (noise(600, 740, 19) * 8 + noise(600, 740, 3) * 10)[:, :, None]
    a = np.clip(a, 0, 255).astype("uint8")
    save("wing", a)


makewing()
im = Image.new("RGBA", (160, 500))
d = ImageDraw.Draw(im)
for i in [-1, 1]:
    line(d, [(80, 160), (80 + i * 14, 75), (80 + i * 60, 16)], "#371922", 5)
    ellipse(d, 80 + i * 60, 18, 6, 10, "#ffc161")
ellipse(d, 80, 282, 16, 187, "#3b1119")
ellipse(d, 80, 196, 22, 63, "#430d16")
ellipse(d, 80, 119, 18, 27, "#34131e")
for i in range(9):
    ellipse(d, 77, 140 + i * 35, 5, 9, "#f98326")
save("body", im)
for j, (c1, c2, c3) in enumerate(
    [
        ("#ffe8d5", "#ec6880", "#ba2c41"),
        ("#ffeeeb", "#ffc6be", "#ef8895"),
        ("#ff8667", "#e52725", "#910423"),
        ("#fffbe0", "#eb922c", "#c8480d"),
    ]
):
    im = Image.new("RGBA", (144, 100))
    d = ImageDraw.Draw(im)
    shape(d, [(6, 55), (31, 18), (81, 10), (138, 52), (69, 86), (28, 92), (7, 77), (17, 61)], c1)
    sh = np.array(im).astype("f")
    y, x = np.mgrid[0:100, 0:144]
    for k in range(3):
        sh[:, :, k] = (
            np.interp(
                (x * 0.6 + y * 0.7) / 142,
                [0.14, 0.71, 1],
                [int(co[1 + 2 * k : 3 + 2 * k], 16) for co in [c1, c2, c3]],
            )
            + noise(144, 100, 12) * 4
        )
    im = Image.fromarray(sh.clip(0, 255).astype("uint8"))
    d = ImageDraw.Draw(im)
    line(d, [(22, 51), (74, 43), (132, 52)], c1, 2)
    line(d, [(22, 75), (69, 68), (133, 52)], c2, 2)
    save(f"petal{j}", im)
    save(f"near{j}", im.convert("RGBa").filter(ImageFilter.GaussianBlur(5)).convert("RGBA"))
im = Image.new("RGBA", (217, 252))
d = ImageDraw.Draw(im)
shape(
    d,
    [
        (40, 34),
        (108, 24),
        (177, 34),
        (167, 123),
        (153, 187),
        (141, 200),
        (71, 201),
        (58, 186),
        (49, 122),
    ],
    "#fe6321",
    "#c33510",
    4,
)
for i in range(100):
    ellipse(
        d,
        108,
        165,
        int((100 - i) * 0.51),
        int((100 - i) * 0.88),
        (255, min(252, 110 + 2 * i), 55 + i, 255),
    )
for x in [57, 107, 158]:
    d.line([x, 34, 107 + (x - 107) * 0.66, 195], "#f08122", 2)
ellipse(d, 107, 200, 37, 7, "#a72e16")
ellipse(d, 107, 199, 28, 4, "#ffd44a")
ellipse(d, 107, 184, 9, 14, "#ffffe4")
save("sky", im)
# calligraphy
out = Image.new("L", (820, 1720))
d = ImageDraw.Draw(out)
for name, size, xx, yy, ang in [
    ("发", 630, 390, 356, 7),
    ("如", 480, 437, 855, -6),
    ("雪", 616, 385, 1330, 6),
]:
    f = ImageFont.truetype(brush, size)
    stamp = Image.new("L", (820, 820))
    ImageDraw.Draw(stamp).text((410, 410), name, font=f, anchor="mm", fill=255)
    stamp = stamp.rotate(ang, Image.Resampling.BICUBIC)
    box = stamp.getbbox()
    stamp = stamp.crop(box)
    out.paste(255, box=(xx - stamp.width // 2, yy - stamp.height // 2), mask=stamp)
h, w = 1720, 820
yy, xx = np.mgrid[0:h, 0:w].astype("f")
fr = noise(w, h, 2) * 0.75 + noise(w, h, 5) * 1.5 + noise(w, h, 17) * 1.1
alpha = cv2.remap(np.array(out), xx + fr, yy + fr * 0.61, cv2.INTER_CUBIC)
pig = (
    noise(w, h, 16) * 6 + noise(w, h, 4) * 5 + noise(w, h, 2) * 8 + noise(w, h, 120) * 7 + 24
).clip(6, 90)
rgba = np.dstack((pig, pig - 1, pig + 1, alpha))
save("title", rgba)

stamp = Image.new("L", (144, 240))
d = ImageDraw.Draw(stamp)
d.rounded_rectangle((6, 6, 138, 234), 14, 255)
d.rounded_rectangle((12, 12, 132, 228), 11, 0)
d.rounded_rectangle((16, 16, 128, 224), 10, 255)
f = ImageFont.truetype("/usr/share/fonts/opentype/noto/NotoSerifCJK-Bold.ttc", 100, index=2)
for i, c in enumerate("如雪"):
    d.text((71, 64 + 102 * i), c, anchor="mm", fill=0, font=f)
im = Image.new("RGBA", stamp.size, "#b3281a")
im.putalpha(
    Image.fromarray(
        np.minimum(np.array(stamp), np.clip(noise(144, 240, 2) * 50 + 264, 0, 255)).astype("uint8")
    )
)
save("stamp", im)
# time of arrival for spreading ink on paper and wash transition
ww, hh = 3840, 2160
y, x = np.mgrid[0:hh, 0:ww].astype("f")
x -= ww * 0.5
y -= hh * 0.5


def fbm():
    return sum(noise(ww, hh, k) * (k**0.62) * 3.4 for k in [2, 4, 8, 16, 32, 64, 128, 256])


r = np.hypot(x, y)
a = fbm()
b = fbm()
grain = noise(ww, hh, 1) * 2 + noise(ww, hh, 4) * 1.57 + noise(ww, hh, 16) * 1.1 + a * 0.02
np.round(215 + grain - 0.0000026 * r**2).clip(160, 231).astype("uint8").tofile("fx/paper")
dist = np.hypot(x + a * (1 - np.exp(-r / 640)), y + b * (1 - np.exp(-r / 640)))
dist += a * 0.18 * np.minimum(r / 200, 1) + grain * 1.1
for i in range(175):
    angle = rng.random() * 6.28
    dl = rng.uniform(160, 1440)
    rad = rng.exponential(14) + 2
    cx = int(1920 + dl * math.cos(angle))
    cy = int(1080 + dl * math.sin(angle))
    cv2.circle(dist, (cx, cy), int(rad), float(dl * rng.uniform(0.31, 0.89)), -1, cv2.LINE_AA)
np.clip(dist / 10.3, 0, 255).astype("uint8").tofile("fx/rad")
np.clip((x + ww * 0.5 + a * 1.5 + b * 0.8 + 200) * 0.060, 0, 255).astype("uint8").tofile("fx/wipe")
