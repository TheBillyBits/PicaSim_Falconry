#!/usr/bin/env python3
"""
Generates data/SystemData/Textures/PanoramaDetail.png: a 512x512 seamlessly tiling grey "grain" of short grass blades
and soil speckles, averaging mid grey. The skybox shader multiplies it, faintly, into the ground of panorama scenery
when the photo is seen magnified (e.g. by the FalconryRC chase zoom), so instead of the photo's pixels the eye picks up
fine texture - see Skybox::RenderUpdate. Only needs Pillow. Run from the repository root.
"""
import os
import random

from PIL import Image, ImageDraw, ImageFilter, ImageStat

OUT_PATH = os.path.join("data", "SystemData", "Textures", "PanoramaDetail.png")
SIZE = 512

rng = random.Random(7)
img = Image.new("L", (SIZE, SIZE), 128)
draw = ImageDraw.Draw(img)


def wrapped(draw_fn):
    """Draws a shape at every offset that wraps it round the tile edges, so the texture tiles seamlessly"""
    for dx in (-SIZE, 0, SIZE):
        for dy in (-SIZE, 0, SIZE):
            draw_fn(dx, dy)


# Soil: soft blotches of slightly lighter and darker ground
for _ in range(900):
    x, y, r = rng.uniform(0, SIZE), rng.uniform(0, SIZE), rng.uniform(2, 9)
    shade = int(rng.gauss(128, 14))
    wrapped(lambda dx, dy: draw.ellipse([x + dx - r, y + dy - r, x + dx + r, y + dy + r], fill=shade))
img = img.filter(ImageFilter.GaussianBlur(2.5))
draw = ImageDraw.Draw(img)

# Grass: many short, mostly upright blades, each lighter (lit) or darker (shaded) than the ground
for _ in range(9000):
    x, y = rng.uniform(0, SIZE), rng.uniform(0, SIZE)
    length = rng.uniform(3, 11)
    lean = rng.uniform(-0.45, 0.45) * length
    shade = int(max(0, min(255, rng.gauss(128, 38))))
    wrapped(lambda dx, dy: draw.line([(x + dx, y + dy), (x + dx + lean, y + dy - length)], fill=shade, width=1))

# Fine speckle
for _ in range(6000):
    x, y = rng.randrange(SIZE), rng.randrange(SIZE)
    img.putpixel((x, y), int(max(0, min(255, rng.gauss(128, 45)))))

img = img.filter(ImageFilter.GaussianBlur(0.5))

# Re-centre on mid grey, so multiplying it in leaves the photo's overall brightness unchanged
mean = ImageStat.Stat(img).mean[0]
img = img.point(lambda v: max(0, min(255, int(round(v - mean + 128)))))

img.convert("RGB").save(OUT_PATH, optimize=True)
stat = ImageStat.Stat(img)
print("wrote", OUT_PATH, img.size, "mean %.1f stddev %.1f" % (stat.mean[0], stat.stddev[0]))
