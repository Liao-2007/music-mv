"""Gold title and vertical lettering for the posters. Run after design.py."""

import numpy as np
from drawing import noise, save
from PIL import Image, ImageDraw, ImageFont

alpha = np.fromfile("fx/title", np.uint8)[8:].reshape(1720, 820, 4)[:, :, 3]
pig = noise(820, 1720, 29) * 8 + noise(820, 1720, 3) * 11 + noise(820, 1720, 115) * 16
y, x = np.mgrid[0:1720, 0:820]
npix = pig + 23 * np.sin(x * 0.018 - y * 0.004) + 16 * np.cos(y * 0.009)
color = (
    np.dstack([npix * 0.23 + 254, npix * 0.6 + 224, npix + 170, alpha]).clip(0, 255).astype("uint8")
)
save("title_gold", color)
im = Image.new("RGBA", (154, 865))
d = ImageDraw.Draw(im)
f = ImageFont.truetype("/usr/share/fonts/opentype/noto/NotoSerifCJK-Regular.ttc", 87, index=2)
for i, c in enumerate("周杰伦"):
    d.text((76, 418 + i * 128), c, font=f, anchor="mm", fill="#fff1d4")
d.line((76, 63, 76, 298), "#efc178", 3)
d.polygon([(76, 21), (87, 45), (76, 69), (65, 45)], "#ffe8b6")
d.line((76, 779, 76, 847), "#efc178", 3)
save("credit", im)
