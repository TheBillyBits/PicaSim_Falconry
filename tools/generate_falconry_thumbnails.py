#!/usr/bin/env python3
"""Makes the PicaSim Falconry menu thumbnails (256 x 256 JPEG) in data/SystemSettings/Thumbnails/ (run from the
repository root). Pillow only.

  RocrowCessna.jpg - drawn here from scratch: the side view of a high-wing trainer towing a bird-shaped lure on a rope,
                     against a sky with a green hill below.
  Falcon.jpg       - the peregrine's portrait (data/Menus/FalconPeregrine.jpg) cropped to the bird inside its frame.
  Gyrfalcon.jpg    - the same from data/Menus/FalconGyrfalcon.jpg.

The two portraits were generated with Google Gemini (see the credits in README.md), so the falcon thumbnails are too.
"""
import os

from PIL import Image, ImageDraw, ImageFilter

OUT_DIR = os.path.join("data", "SystemSettings", "Thumbnails")
SIZE = 256
SS = 4  # supersampling for smooth edges


def sky(size):
    img = Image.new("RGB", (size, size))
    d = ImageDraw.Draw(img)
    for y in range(size):
        t = y / (size - 1)
        d.line([(0, y), (size, y)], fill=(int(70 + 110 * t), int(130 + 85 * t), int(215 + 25 * t)))
    return img


def cessna_thumbnail():
    S = SIZE * SS
    img = sky(S)
    d = ImageDraw.Draw(img)

    def p(x, y):  # coordinates given on the 256 grid
        return (x * SS, y * SS)

    def poly(points, fill):
        d.polygon([p(x, y) for x, y in points], fill=fill)

    # Hill
    d.ellipse([p(-60, 214), p(316, 330)], fill=(64, 140, 62))
    # Rope from the tail down to the lure
    d.line([p(196, 122), p(222, 168)], fill=(60, 50, 40), width=2 * SS)
    # Lure: a small dark bird with spread wings
    poly([(206, 172), (222, 160), (238, 172), (230, 174), (222, 168), (214, 174)], (70, 55, 45))
    # Fuselage
    poly([(46, 112), (70, 100), (190, 104), (214, 96), (222, 98), (214, 122), (180, 124), (70, 130), (52, 126)],
         (245, 245, 245))
    # Nose and spinner
    poly([(46, 112), (60, 104), (64, 128), (52, 126)], (215, 40, 40))
    d.rectangle([p(38, 96), p(42, 140)], fill=(40, 40, 40))  # propeller disc seen edge-on
    # Fin and tailplane
    poly([(188, 104), (206, 72), (218, 72), (214, 98)], (245, 245, 245))
    poly([(206, 72), (218, 72), (216, 80), (204, 80)], (30, 60, 160))
    poly([(180, 112), (226, 108), (226, 114), (184, 118)], (225, 225, 225))
    # High wing and its strut
    poly([(70, 92), (176, 88), (178, 96), (72, 100)], (235, 235, 235))
    poly([(160, 88), (176, 88), (178, 96), (162, 96)], (215, 40, 40))
    d.line([p(98, 98), p(118, 122)], fill=(90, 90, 90), width=2 * SS)
    # Cabin windows and a stripe
    poly([(78, 104), (112, 104), (110, 114), (80, 114)], (40, 60, 90))
    d.line([p(66, 122), p(200, 116)], fill=(30, 60, 160), width=2 * SS)
    # Undercarriage
    d.line([p(76, 128), p(70, 150)], fill=(60, 60, 60), width=2 * SS)
    d.line([p(120, 126), p(126, 152)], fill=(60, 60, 60), width=2 * SS)
    for cx, cy in ((70, 154), (127, 156)):
        d.ellipse([p(cx - 7, cy - 7), p(cx + 7, cy + 7)], fill=(25, 25, 25))

    img = img.filter(ImageFilter.GaussianBlur(SS * 0.4)).resize((SIZE, SIZE), Image.LANCZOS)
    path = os.path.join(OUT_DIR, "RocrowCessna.jpg")
    img.save(path, quality=90)
    print("wrote", path)


def portrait_thumbnail(src, name):
    img = Image.open(src).convert("RGB")
    w, h = img.size
    # The bird's photo sits inside the carved frame, about 22% to 78% across and down
    box = (int(w * 0.225), int(h * 0.215), int(w * 0.775), int(h * 0.765))
    thumb = img.crop(box).resize((SIZE, SIZE), Image.LANCZOS)
    path = os.path.join(OUT_DIR, name)
    thumb.save(path, quality=90)
    print("wrote", path)


if __name__ == "__main__":
    cessna_thumbnail()
    portrait_thumbnail(os.path.join("data", "Menus", "FalconPeregrine.jpg"), "Falcon.jpg")
    portrait_thumbnail(os.path.join("data", "Menus", "FalconGyrfalcon.jpg"), "Gyrfalcon.jpg")
