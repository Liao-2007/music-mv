import numpy as np, math, cv2, os
from PIL import Image, ImageFont, ImageDraw, ImageFilter
from scipy.interpolate import splprep, splev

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
    sp, u = splprep(np.array(pts).T, k=min(3, len(pts) - 1), s=0, per=close)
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


def makewing():
    im = Image.new("RGBA", (600, 740))
    d = ImageDraw.Draw(im)
    ink = "#071230"
    gold = "#86eaff"
    red = "#207af8"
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
        "#052864",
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
        "#1577e3",
        gold,
        4,
    )
    for i, (x, y) in enumerate(
        [(377, 434), (353, 509), (300, 555), (233, 586), (162, 596), (101, 540)]
    ):
        line(
            d,
            [(23, 347), (80 + 0.52 * (x - 80), 354 + 0.38 * (y - 354)), (x, y)],
            ink,
            5,
        )
        line(
            d,
            [(23, 347), (80 + 0.52 * (x - 80), 351 + 0.38 * (y - 354)), (x, y - 3)],
            gold,
            2,
        )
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
        "#031439",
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
        "#199cf6",
        gold,
        4,
    )
    shape(
        d,
        [
            (32, 345),
            (231, 134),
            (299, 126),
            (249, 194),
            (213, 268),
            (239, 339),
            (115, 357),
        ],
        "#73efff",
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
            d,
            [(18, 344), mid, (x - 0.18 * (x - 180), y + 0.12 * (340 - y)), (x, y)],
            "#123675",
            7,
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
        ellipse(d, x, y, 6, 9, "#e4ffff")
    for i in range(33):
        x = rng.integers(158, 435)
        y = 26 + (435 - x) ** 1.27 / 5
        ellipse(d, x, y, 2, 2, "#ffffff")
    a = np.array(im).astype("f")
    a[:, :, :3] += (noise(600, 740, 19) * 8 + noise(600, 740, 3) * 10)[:, :, None]
    a = np.clip(a, 0, 255).astype("uint8")
    save("wing", a)


makewing()
im = Image.new("RGBA", (160, 500))
d = ImageDraw.Draw(im)
for i in [-1, 1]:
    line(d, [(80, 160), (80 + i * 14, 75), (80 + i * 60, 16)], "#08182a", 5)
    ellipse(d, 80 + i * 60, 18, 6, 10, "#8fefff")
ellipse(d, 80, 282, 16, 187, "#091c37")
ellipse(d, 80, 196, 22, 63, "#052359")
ellipse(d, 80, 119, 18, 27, "#07112d")
for i in range(9):
    ellipse(d, 77, 140 + i * 35, 5, 9, "#73f5ff")
save("body", im)
for j, (c1, c2, c3) in enumerate(
    [
        ("#ffffff", "#fffced", "#c3cce6"),
        ("#ffffff", "#eefbff", "#a2cfef"),
        ("#eae342", "#93be29", "#429324"),
        ("#fff685", "#f5ac31", "#b06c13"),
    ]
):
    im = Image.new("RGBA", (144, 100))
    d = ImageDraw.Draw(im)
    shape(
        d,
        [(6, 55), (31, 18), (81, 10), (138, 52), (69, 86), (28, 92), (7, 77), (17, 61)],
        c1,
    )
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
    save("petal%d" % j, im)
    save(
        "near%d" % j,
        im.convert("RGBa").filter(ImageFilter.GaussianBlur(5)).convert("RGBA"),
    )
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


def lettering(name, ch, color, s, shadow=False, font=None):
    font = font or ImageFont.truetype("brush.ttf", s)
    l, t, r, b = font.getbbox(ch)
    im = Image.new("RGBA", (r - l + 100, b - t + 100))
    d = ImageDraw.Draw(im)
    if shadow:
        d.text((54 - l, 57 - t), ch, font=font, fill=(8, 39, 72, 194), stroke_width=3)
        im = im.filter(ImageFilter.GaussianBlur(8))
        d = ImageDraw.Draw(im)
    d.text((50 - l, 50 - t), ch, font=font, fill=color)
    save(name, im)


for i, ch in enumerate("七里香"):
    lettering("title" + str(i), ch, "#fffff3", 445, True)
for i, ch in enumerate("永远爱你"):
    lettering("ink" + str(i), ch, "#324767", 220)
lettering(
    "credit",
    "周   杰   伦",
    "#ffffff",
    76,
    True,
    ImageFont.truetype(
        "/usr/share/fonts/opentype/noto/NotoSerifCJK-Regular.ttc", 76, index=2
    ),
)
im = Image.new("RGBA", (440, 152))
d = ImageDraw.Draw(im)
for pts, c in [
    ([(8, 43), (210, 66), (426, 42), (318, 130), (120, 131)], "#ffdd8c"),
    ([(94, 66), (185, 9), (240, 73)], "#e4a762"),
    ([(120, 73), (242, 5), (344, 75)], "#fffbe2"),
    ([(8, 43), (217, 80), (426, 42), (311, 132), (120, 132)], "#fff8d3"),
    ([(8, 43), (217, 80), (120, 132)], "#f2d99b"),
    ([(311, 132), (217, 80), (426, 42)], "#fae6b9"),
]:
    d.polygon(pts, c)
    d.line(pts + [pts[0]], "#fff8d5", 3)
save("boat", im)
# Perspective pencil tip
im = Image.new("RGBA", (112, 890))
d = ImageDraw.Draw(im)
d.polygon([(8, 8), (103, 8), (103, 738), (55, 878), (8, 738)], "#d59742")
d.polygon([(8, 737), (104, 737), (55, 878)], "#e7b878")
d.polygon([(41, 836), (70, 836), (55, 884)], "#182133")
for x, c in [(10, "#ffc635"), (31, "#ffea6e"), (53, "#f4af18"), (75, "#cd5d19")]:
    d.rounded_rectangle([x, 40, x + 22, 757], 10, c)
d.rectangle([10, 7, 98, 44], "#388ea0")
d.line([12, 26, 97, 26], "#fcf692", 6)
save("pencil", im)
