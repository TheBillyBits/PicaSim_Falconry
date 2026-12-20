#!/usr/bin/env python3
"""Makes the start menu's background, data/Menus/StartBackgroundFalconry.jpg, from the artwork (run from the
repository root):

    python tools/make_start_background.py art/Menu/StartBackgroundFalconry-artwork.jpg

The artwork (generated with Google Gemini) is the falcon striking the crow over a valley, with the pilot down on the
right; it has no text or logos - the game draws its name and the "unofficial version" notice itself (see StartMenu.cpp).
The menu fills the screen with the background and crops whatever doesn't fit (see UIHelpers::DrawBackground), so the
artwork is widened to about 2.2:1 - wider than any phone - by drawing the colours along its left and right edges on
outwards, blurred and darkening towards the outside: on a wide screen all of the artwork shows, with a soft margin
either side, and on a narrower screen just the artwork itself. Pillow only.
"""
import sys

from PIL import Image, ImageEnhance, ImageFilter

OUT = "data/Menus/StartBackgroundFalconry.jpg"
ASPECT = 2.2


def widen(src):
    w, h = src.size
    pad = int(round((h * ASPECT - w) / 2))
    out = Image.new("RGB", (w + 2 * pad, h))
    out.paste(src, (pad, 0))
    for left in (True, False):
        # Just the colours along the edge, drawn out sideways and blurred - no shapes to repeat - and darkening
        # towards the outside
        edge = src.crop((0, 0, 6, h)) if left else src.crop((w - 6, 0, w, h))
        margin = edge.resize((pad, h), Image.BILINEAR).filter(ImageFilter.GaussianBlur(18))
        darker = ImageEnhance.Brightness(margin).enhance(0.55)
        ramp = Image.linear_gradient("L").rotate(90 if left else -90, expand=True).resize((pad, h))
        margin = Image.composite(darker, margin, ramp)
        out.paste(margin, (0, 0) if left else (pad + w, 0))
    return out


if __name__ == "__main__":
    img = widen(Image.open(sys.argv[1]).convert("RGB"))
    img.save(OUT, quality=90, optimize=True)
    print("wrote", OUT, img.size)
