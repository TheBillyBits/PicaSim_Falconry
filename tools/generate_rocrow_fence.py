#!/usr/bin/env python3
"""
Generates the textures of the FalconryRC field's fence (drawn by BoxObject for boxes with mNetFence set):
  data/SystemData/Textures/RocrowFenceNet.png  - green safety netting, knotted in a diamond mesh about 6 cm across:
      one metre of it, tiling seamlessly both ways, the strands opaque and the holes transparent (seen from afar the
      mipmaps average it into a see-through green veil, as real netting looks)
  data/SystemData/Textures/RocrowFencePost.png - galvanised steel for the posts: grey, faintly streaked and mottled
Only needs Pillow. Run from the repository root.
"""
import math
import os
import random

from PIL import Image, ImageDraw, ImageFilter

TEXTURES = os.path.join("data", "SystemData", "Textures")
SS = 4                      # supersampling
SIZE = 256                  # one metre
CELLS = 16                  # mesh diamonds across the metre
STRAND = (44, 82, 52)
KNOT = (36, 66, 42)

rng = random.Random(5)

# --- Netting: two families of diagonal strands, wrapping round the tile, with a knot where they cross
big = SIZE * SS
alpha = Image.new("L", (big, big), 0)
colour = Image.new("RGB", (big, big), STRAND)
da, dc = ImageDraw.Draw(alpha), ImageDraw.Draw(colour)
step = big / CELLS
width = int(1.6 * SS)
for k in range(-CELLS, 2 * CELLS + 1):
    x0 = k * step
    for dx in (-big, 0, big):
        # each strand sags and twists a little: a slight wobble along it
        pts1, pts2 = [], []
        for j in range(33):
            t = j / 32.0
            wob = math.sin(t * 19.0 + k) * 0.6 * SS
            pts1.append((x0 + dx + t * big + wob, t * big))
            pts2.append((x0 + dx + big - t * big + wob, t * big))
        da.line(pts1, fill=255, width=width)
        da.line(pts2, fill=255, width=width)
        shade = tuple(max(0, min(255, c + rng.randint(-10, 10))) for c in STRAND)
        dc.line(pts1, fill=shade, width=width)
        dc.line(pts2, fill=shade, width=width)
for i in range(CELLS):
    for j in range(CELLS * 2):
        x = (i + (0.5 if j % 2 else 0.0)) * step
        y = j * step / 2.0
        r = 1.9 * SS
        for dx in (-big, 0, big):
            for dy in (-big, 0, big):
                da.ellipse([x + dx - r, y + dy - r, x + dx + r, y + dy + r], fill=255)
                dc.ellipse([x + dx - r, y + dy - r, x + dx + r, y + dy + r], fill=KNOT)
net = colour.resize((SIZE, SIZE), Image.LANCZOS).convert("RGBA")
net.putalpha(alpha.resize((SIZE, SIZE), Image.LANCZOS))
net.save(os.path.join(TEXTURES, "RocrowFenceNet.png"), optimize=True)

# --- Galvanised post: mottled grey with faint streaks running down it
post = Image.new("RGB", (64, 256), (150, 154, 158))
dp = ImageDraw.Draw(post)
for _ in range(220):
    x, y = rng.uniform(0, 64), rng.uniform(0, 256)
    r = rng.uniform(2, 9)
    g = rng.randint(128, 176)
    dp.ellipse([x - r, y - r * 2, x + r, y + r * 2], fill=(g, g + 3, g + 6))
for _ in range(30):
    x = rng.uniform(0, 64)
    g = rng.randint(120, 170)
    dp.line([(x, 0), (x + rng.uniform(-2, 2), 256)], fill=(g, g + 2, g + 5), width=1)
post.filter(ImageFilter.GaussianBlur(1.2)).save(os.path.join(TEXTURES, "RocrowFencePost.png"), optimize=True)
print("wrote RocrowFenceNet.png and RocrowFencePost.png")
