#!/usr/bin/env python3
"""
Generates data/SystemData/Textures/RocrowFeathers.png: the sprites of the burst that flies off the crow when the falcon
strikes it (see HitBurst in source/PicaSim/HitBurst.cpp) - a 256x128 atlas of two 128x128 cells:
  left  - a black crow's feather, pointing up: a shaft with a vane either side, ragged and parted in places, a faint
          blue-purple sheen, transparent around it
  right - a soft, ragged puff of down and dust, white, the density in the alpha
White and grey, the burst tints them. Only needs Pillow. Run from the repository root.
"""
import math
import os
import random

from PIL import Image, ImageDraw, ImageFilter

OUT_PATH = os.path.join("data", "SystemData", "Textures", "RocrowFeathers.png")
CELL = 128
SS = 4

rng = random.Random(23)

# --- The feather
big = CELL * SS
alpha = Image.new("L", (big, big), 0)
colour = Image.new("RGB", (big, big), (40, 42, 52))
da, dc = ImageDraw.Draw(alpha), ImageDraw.Draw(colour)
cx = big * 0.5
top, bottom = big * 0.06, big * 0.94
length = bottom - top
for k in range(260):
    t = k / 259.0                     # tip (0) to quill (1)
    y = top + t * length
    if t > 0.86:
        continue                      # the bare quill
    half = big * 0.13 * math.sin(math.pi * min(1.0, (t + 0.05) / 0.95)) ** 0.6
    for side in (-1, 1):
        # Barbs slanting up and out towards the tip, a few parted gaps
        if rng.random() < 0.06:
            continue
        w = half * (0.75 if side < 0 else 1.0) * rng.uniform(0.85, 1.05)
        shade = int(rng.uniform(30, 60))
        da.line([(cx, y), (cx + side * w, y - w * 0.55)], fill=255, width=SS)
        dc.line([(cx, y), (cx + side * w, y - w * 0.55)], fill=(shade, shade + 2, shade + 14), width=SS)
# The shaft, pale and tapering
for k in range(60):
    t = k / 59.0
    y = top + t * length
    w = (0.6 + 1.6 * t) * SS
    da.line([(cx - w, y), (cx + w, y)], fill=255, width=SS)
    dc.line([(cx - w, y), (cx + w, y)], fill=(110, 110, 118), width=SS)
feather_alpha = alpha.resize((CELL, CELL), Image.LANCZOS)
feather_colour = colour.resize((CELL, CELL), Image.LANCZOS)

# --- The puff of down
puff_alpha = Image.new("L", (CELL, CELL), 0)
dp = ImageDraw.Draw(puff_alpha)
for _ in range(40):
    a = rng.uniform(0, 2 * math.pi)
    r = rng.uniform(0, CELL * 0.22)
    x, y = CELL * 0.5 + math.cos(a) * r, CELL * 0.5 + math.sin(a) * r
    s = rng.uniform(CELL * 0.06, CELL * 0.16)
    dp.ellipse([x - s, y - s, x + s, y + s], fill=int(rng.uniform(50, 110)))
puff_alpha = puff_alpha.filter(ImageFilter.GaussianBlur(6))
puff_colour = Image.new("RGB", (CELL, CELL), (235, 232, 228))

atlas = Image.new("RGBA", (2 * CELL, CELL), (255, 255, 255, 0))
f = feather_colour.convert("RGBA")
f.putalpha(feather_alpha)
p = puff_colour.convert("RGBA")
p.putalpha(puff_alpha)
atlas.paste(f, (0, 0))
atlas.paste(p, (CELL, 0))
atlas.save(OUT_PATH, optimize=True)
print("wrote", OUT_PATH)
