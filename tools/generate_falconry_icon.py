#!/usr/bin/env python3
"""Makes the PicaSim Falconry icon, resources/PicaSimFalconry.ico (run from the repository root). Pillow only.

The icon is the peregrine's head from its portrait (data/Menus/FalconPeregrine.jpg, generated with Google Gemini - see
the credits in README.md), cut into a disc with a dark rim, at the sizes Windows uses (16 to 256 px). It is the icon of
the executable (resources/PicaSim.rc), of its window and of the installer (installer/PicaSim.iss), so that this
unofficial version doesn't carry the original PicaSim's icon.
"""
import os

from PIL import Image, ImageDraw

SOURCE = os.path.join("data", "Menus", "FalconPeregrine.jpg")
OUT = os.path.join("resources", "PicaSimFalconry.ico")
# The bird's head inside the portrait's frame, as fractions of the portrait (the same framing as the menu thumbnail,
# tools/generate_falconry_thumbnails.py, a little tighter on the head)
BOX = (0.245, 0.225, 0.735, 0.715)
SIZES = [16, 24, 32, 48, 64, 128, 256]
BIG = 1024  # drawn at this size, then scaled down for each icon size


def make_icon_image():
    portrait = Image.open(SOURCE).convert("RGB")
    w, h = portrait.size
    crop = portrait.crop((int(BOX[0] * w), int(BOX[1] * h), int(BOX[2] * w), int(BOX[3] * h)))
    crop = crop.resize((BIG, BIG), Image.LANCZOS)

    img = Image.new("RGBA", (BIG, BIG), (0, 0, 0, 0))
    mask = Image.new("L", (BIG, BIG), 0)
    rim = BIG * 0.035
    ImageDraw.Draw(mask).ellipse([rim, rim, BIG - rim, BIG - rim], fill=255)
    # Dark rim, then the photo inside it
    ImageDraw.Draw(img).ellipse([0, 0, BIG - 1, BIG - 1], fill=(28, 30, 34, 255))
    img.paste(crop, (0, 0), mask)
    return img


def main():
    img = make_icon_image()
    img.save(OUT, format="ICO", sizes=[(s, s) for s in SIZES])
    print("Wrote", OUT)


if __name__ == "__main__":
    main()
