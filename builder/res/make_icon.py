"""Draws the builder's icon (builder.ico) in the style of the port's in-game menu: a black striped
plate with white corner marks and "MW" in Pirata One, the menu's title font. No game artwork.

    py -3.12 builder/res/make_icon.py [preview.png]
"""
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
SS = 4                       # supersampling
SIZE = 256 * SS
STRIPE = (14, 14, 14, 255)
CORNER = (244, 242, 234, 255)
TITLE = (240, 238, 230, 255)
BRACKET = (207, 138, 48, 255)


def draw() -> Image.Image:
    im = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    plate = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 255))
    d = ImageDraw.Draw(plate)
    period, width = 30 * SS, 15 * SS          # the menu's body stripes
    for x in range(-SIZE, SIZE, period):
        d.polygon([(x, SIZE), (x + width, SIZE), (x + width + SIZE, 0), (x + SIZE, 0)], fill=STRIPE)
    mask = Image.new("L", (SIZE, SIZE), 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, SIZE - 1, SIZE - 1], radius=36 * SS, fill=255)
    im.paste(plate, (0, 0), mask)
    d = ImageDraw.Draw(im)
    # White corner marks, as around the menu's panel.
    o, a, w = 26 * SS, 46 * SS, 9 * SS
    for cx, cy, dx, dy in [(o, o, 1, 1), (SIZE - o, o, -1, 1), (o, SIZE - o, 1, -1), (SIZE - o, SIZE - o, -1, -1)]:
        d.line([(cx, cy), (cx + a * dx, cy)], fill=CORNER, width=w)
        d.line([(cx, cy), (cx, cy + a * dy)], fill=CORNER, width=w)
    # "MW" in the title font, stretched 1.2x like the menu's titles.
    font = ImageFont.truetype(str(HERE / "PirataOne-Regular.ttf"), 150 * SS)
    box = d.textbbox((0, 0), "MW", font=font)
    tw, th = box[2] - box[0], box[3] - box[1]
    text = Image.new("RGBA", (tw + 40, th + 40), (0, 0, 0, 0))
    ImageDraw.Draw(text).text((20 - box[0], 20 - box[1]), "MW", font=font, fill=TITLE)
    text = text.resize((int(text.width * 1.2), text.height), Image.LANCZOS)
    if text.width > SIZE - 70 * SS:
        k = (SIZE - 70 * SS) / text.width
        text = text.resize((int(text.width * k), int(text.height * k)), Image.LANCZOS)
    im.alpha_composite(text, ((SIZE - text.width) // 2, (SIZE - text.height) // 2 - 6 * SS))
    # The orange underline of a selected row.
    y = SIZE - 64 * SS
    d.line([(70 * SS, y), (SIZE - 70 * SS, y)], fill=BRACKET, width=8 * SS)
    return im.resize((256, 256), Image.LANCZOS)


def main():
    icon = draw()
    icon.save(HERE / "builder.ico", sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
    if len(sys.argv) > 1:
        icon.save(sys.argv[1])
    print("builder.ico")


if __name__ == "__main__":
    main()
