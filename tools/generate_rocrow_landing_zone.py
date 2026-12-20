#!/usr/bin/env python3
"""
Generates data/SystemData/Textures/RocrowLandingZone.png: the FalconryRC field's surface - the 100 x 100 m square of
compacted terracotta clay the pilot stands in the middle of. 2048 x 2048, so about 20 pixels to the metre.

What is on it, from the ground up: the clay itself, in dry pale and damp dark patches at several scales; the straight
drag-harrow furrows of a groomed field and the long curving tracks of aeroplane wheels and skids; a network of dried-clay
cracks with their curled plate edges, thicker where the clay has dried out most; a few shallow puddles with a dark wet rim
and a pale sky sheen across them; grit and small stones; chalk lines worn patchy and broken - the square the aeroplane is to
come down in, the pilot's ring and cross at its middle, and a wide dashed circle round that - and the meadow's grass creeping
in at the edges.

The effect that makes it stand off the ground: every crack, furrow, stone and chalk line is also written into a height map,
which is lit from the sun's side (an emboss) and multiplied back over the colours, so they have relief - a shaded lip on one
side of a crack, a small shadow behind a stone - baked in, like a normal map would give. It is all low in contrast, so
nothing fine and bright shimmers when it is seen from far away at a grazing angle.

Runway::SetUpRunway maps it across the runway's width (u, with the outer 10% each side faded out) and along its length (v,
a runway as long as it is wide takes it just once). Only needs Pillow. Run from the repository root.
"""
import math
import os
import random

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageOps

OUT_PATH = os.path.join("data", "SystemData", "Textures", "RocrowLandingZone.png")
SIZE = 2048
K = SIZE / 1024.0          # everything below was designed for 1024: scaled by this

rng = random.Random(21)
CLAY = (160, 90, 60)
CLAY_DRY = (180, 110, 76)
CLAY_DAMP = (132, 70, 46)
CHALK = (226, 220, 206)
GRASS = [(96, 108, 52), (112, 120, 60), (86, 96, 46), (124, 126, 70)]
SKY = (150, 164, 178)


def blank(value=0, mode="L"):
    return Image.new(mode, (SIZE, SIZE), value)


def noise_field(blur, sigma=64):
    """Smooth random field spread over the whole 0-255 range; blur is the size of its features (pixels)"""
    f = Image.effect_noise((SIZE, SIZE), sigma).filter(ImageFilter.GaussianBlur(blur))
    return ImageOps.autocontrast(f, cutoff=1)


def layer(colour_a, colour_b, field):
    """colour_a where the field is 0, colour_b where it is 255"""
    return Image.composite(Image.new("RGB", (SIZE, SIZE), colour_b), Image.new("RGB", (SIZE, SIZE), colour_a), field)


def blurred(image, radius):
    return image.filter(ImageFilter.GaussianBlur(radius))


def threshold(field, low, high):
    """0 below low, 255 above high, a ramp between"""
    span = max(high - low, 1)
    return field.point(lambda v: max(0, min(255, int((v - low) * 255 / span))))


# ------------------------------------------------------------------------------------------------ the clay
img = Image.new("RGB", (SIZE, SIZE), CLAY)

# Dry, paler and damp, darker clay: broad tones, then medium patches, then small blotches
for blur, strength in ((180 * K, 1.0), (60 * K, 0.7), (18 * K, 0.5)):
    field = noise_field(blur)
    patch = layer(CLAY_DAMP, CLAY_DRY, field)
    img = Image.composite(patch, img, blank(int(255 * strength * 0.55)))

# The damper ground: where the clay stays wetter, and (below) where it has dried out most
damp = noise_field(110 * K)

# ------------------------------------------------------------------------------------------------ the height map
# 128 is level; lower is a hollow, higher a ridge. Everything with relief writes into it.
height = blank(128)
hd = ImageDraw.Draw(height)


def lighten_height(mask, amount):
    global height
    height = ImageChops.add(height, mask.point(lambda v: int(v * amount)))


def darken_height(mask, amount):
    global height
    height = ImageChops.subtract(height, mask.point(lambda v: int(v * amount)))


# ------------------------------------------------------------------------------------------------ furrows and tracks
# The harrow's furrows: fine straight lines along the field, slightly wandering, patchily worn away
furrows = blank()
fd = ImageDraw.Draw(furrows)
x = 4.0 * K
while x < SIZE:
    wander = rng.uniform(-0.6, 0.6) * K
    phase = rng.uniform(0, 6.28)
    pts = [(x + math.sin(t / 150.0 * K + phase) * 2.0 * K + wander * t / 400.0, t) for t in range(0, SIZE + 1, 16)]
    fd.line(pts, fill=int(rng.uniform(40, 110)), width=max(1, int(1.6 * K)))
    x += rng.uniform(7.0, 11.0) * K
furrows = blurred(furrows, 0.9 * K)
worn = threshold(noise_field(34 * K), 90, 170)
furrows = ImageChops.multiply(furrows, worn)
img = Image.composite(Image.new("RGB", (SIZE, SIZE), (118, 64, 42)), img, furrows.point(lambda v: v // 3))
lighten_height(furrows, 0.5)

# Wheel tracks and skids: pairs of long, curving darker streaks, some swept across the field
tracks = blank()
td = ImageDraw.Draw(tracks)
for _ in range(16):
    x0 = rng.uniform(0.15, 0.85) * SIZE
    y0 = rng.uniform(-0.1, 1.1) * SIZE
    heading = math.pi / 2 + rng.uniform(-0.5, 0.5)
    curve = rng.uniform(-0.0012, 0.0012)
    length = rng.uniform(0.35, 1.0) * SIZE
    spacing = rng.uniform(11, 15) * K
    left, right = [], []
    px, py, a = x0, y0, heading
    for _ in range(int(length / 10)):
        a += curve * 10
        px += math.cos(a) * 10
        py += math.sin(a) * 10
        nx, ny = -math.sin(a), math.cos(a)
        left.append((px + nx * spacing / 2, py + ny * spacing / 2))
        right.append((px - nx * spacing / 2, py - ny * spacing / 2))
    value = int(rng.uniform(45, 95))
    width = int(rng.uniform(3.5, 6.5) * K)
    td.line(left, fill=value, width=width)
    td.line(right, fill=value, width=width)
tracks = blurred(tracks, 2.2 * K)
tracks = ImageChops.multiply(tracks, threshold(noise_field(40 * K), 70, 150))
img = Image.composite(Image.new("RGB", (SIZE, SIZE), (108, 58, 38)), img, tracks)
darken_height(tracks, 0.4)

# ------------------------------------------------------------------------------------------------ cracks
# Dried clay cracks into plates: hairline cracks that run on, turning about 60 degrees and branching, much as the
# edges of a honeycomb, thicker and more of them where the ground has dried out most
cracks = blank()
cd = ImageDraw.Draw(cracks)


def crack(x, y, angle, depth):
    for _ in range(rng.randint(3, 6)):
        step = rng.uniform(22, 60) * K * (0.8 ** depth)
        nx, ny = x + math.cos(angle) * step, y + math.sin(angle) * step
        cd.line([(x, y), (nx, ny)], fill=255, width=max(1, int((1.8 - 0.5 * depth) * K)))
        x, y = nx, ny
        angle += rng.choice((-1, 1)) * math.radians(rng.uniform(45, 75))
        if depth < 2 and rng.random() < 0.35:
            crack(x, y, angle + rng.choice((-1, 1)) * math.radians(120), depth + 1)


for _ in range(230):
    crack(rng.uniform(0, SIZE), rng.uniform(0, SIZE), rng.uniform(0, 6.28), 0)
dry_zone = threshold(ImageChops.invert(damp), 120, 200)
cracks = ImageChops.multiply(cracks, dry_zone.point(lambda v: max(90, v)))
crack_core = blurred(cracks, 0.6 * K)
crack_halo = blurred(cracks, 2.6 * K)
img = Image.composite(Image.new("RGB", (SIZE, SIZE), (92, 48, 32)), img, crack_core.point(lambda v: int(v * 0.8)))
img = Image.composite(Image.new("RGB", (SIZE, SIZE), (124, 68, 46)), img, crack_halo.point(lambda v: int(v * 0.35)))
darken_height(crack_core, 0.7)
lighten_height(ImageChops.subtract(crack_halo, crack_core), 0.25)   # the curled lip of each plate

# ------------------------------------------------------------------------------------------------ puddles
# A few shallow puddles in the hollows: a dark wet rim, the sky's pale sheen across the water, a brighter streak where it
# catches the light. Flat, so nothing in the height map.
puddle_mask = blank()
pd = ImageDraw.Draw(puddle_mask)
for cx, cy, rx, ry in ((0.30, 0.74, 70, 38), (0.71, 0.27, 58, 30), (0.62, 0.80, 44, 24)):
    pts = []
    for i in range(48):
        a = i / 48.0 * 2 * math.pi
        r = 1.0 + 0.25 * math.sin(a * 3 + cx * 9) + 0.12 * math.sin(a * 5 + cy * 7)
        pts.append((cx * SIZE + math.cos(a) * rx * K * r, cy * SIZE + math.sin(a) * ry * K * r))
    pd.polygon(pts, fill=255)
puddle_mask = blurred(puddle_mask, 2.0 * K)
puddle_mask = puddle_mask.point(lambda v: 255 if v > 110 else int(v * 255 / 110 * 0.5))
rim = ImageChops.subtract(blurred(puddle_mask, 9 * K), puddle_mask)
# The water: dark and muddy where it is deep, the sky's pale sheen coming up towards the top of the picture, and a bright
# streak across the upper part of each puddle where it catches the light
gradient = Image.linear_gradient("L").resize((SIZE, SIZE)).transpose(Image.FLIP_TOP_BOTTOM)
water = layer((70, 62, 62), (150, 164, 182), gradient)
water = Image.blend(img, water, 0.72)
streak = blank()
sk = ImageDraw.Draw(streak)
for cx, cy, rx, ry in ((0.30, 0.74, 70, 38), (0.71, 0.27, 58, 30), (0.62, 0.80, 44, 24)):
    sk.ellipse([cx * SIZE - rx * 0.55 * K, cy * SIZE - ry * 0.6 * K, cx * SIZE + rx * 0.2 * K, cy * SIZE - ry * 0.2 * K], fill=190)
streak = ImageChops.multiply(blurred(streak, 5 * K), puddle_mask.point(lambda v: 255 if v > 200 else 0))
water = Image.composite(Image.new("RGB", (SIZE, SIZE), (214, 224, 236)), water, streak)
img = Image.composite(water, img, puddle_mask.point(lambda v: int(v * 0.95)))
img = Image.composite(Image.new("RGB", (SIZE, SIZE), (70, 38, 26)), img, rim.point(lambda v: int(v * 0.85)))

# ------------------------------------------------------------------------------------------------ grit and stones
draw = ImageDraw.Draw(img)
for _ in range(90000):
    x, y = rng.uniform(0, SIZE), rng.uniform(0, SIZE)
    shade = rng.uniform(-20, 20)
    base = img.getpixel((int(x) % SIZE, int(y) % SIZE))
    colour = tuple(max(0, min(255, int(c + shade))) for c in base)
    r = rng.uniform(0.4, 0.9) * K
    draw.ellipse([x - r, y - r, x + r, y + r], fill=colour)
stones = blank()
sd = ImageDraw.Draw(stones)
for _ in range(1800):
    x, y = rng.uniform(0.06, 0.94) * SIZE, rng.uniform(0, SIZE)
    r = rng.uniform(1.0, 2.4) * K
    base = img.getpixel((int(x) % SIZE, int(y) % SIZE))
    draw.ellipse([x + 0.7 * K, y + 0.9 * K, x + 0.7 * K + 2 * r, y + 0.9 * K + 1.6 * r], fill=tuple(int(c * 0.76) for c in base))
    draw.ellipse([x, y, x + 2 * r, y + 1.6 * r], fill=tuple(min(255, int(c * 1.06) + 3) for c in base))
    sd.ellipse([x, y, x + 2 * r, y + 1.6 * r], fill=255)
lighten_height(blurred(stones, 0.8 * K), 0.9)

# ------------------------------------------------------------------------------------------------ chalk
# Painted on, worn through in places, edges ragged, dirt walked into them. Lines about half a metre wide.
chalk_width = int(10 * K)


def worn_chalk(mask):
    mask = blurred(mask, 1.4 * K)
    wear = threshold(noise_field(10 * K, 90), 60, 100)
    wear = ImageChops.lighter(wear.point(lambda v: v // 2), threshold(noise_field(46 * K), 85, 140))
    return ImageChops.multiply(mask, wear)


chalk = blank()
cd = ImageDraw.Draw(chalk)
lo, hi = 0.14 * SIZE, 0.86 * SIZE
for a, b in (((lo, lo), (hi, lo)), ((hi, lo), (hi, hi)), ((hi, hi), (lo, hi)), ((lo, hi), (lo, lo))):
    # drawn in short strokes of different strengths, so that the paint is thicker in places
    length = math.hypot(b[0] - a[0], b[1] - a[1])
    n = int(length / (6 * K))
    for i in range(n):
        t0, t1 = i / n, (i + 1.3) / n
        p0 = (a[0] + (b[0] - a[0]) * t0, a[1] + (b[1] - a[1]) * t0)
        p1 = (a[0] + (b[0] - a[0]) * min(t1, 1.0), a[1] + (b[1] - a[1]) * min(t1, 1.0))
        cd.line([p0, p1], fill=int(rng.uniform(150, 240)), width=chalk_width + int(rng.uniform(-1.5, 1.5) * K))
c = SIZE / 2
ring = 0.05 * SIZE
cd.ellipse([c - ring, c - ring, c + ring, c + ring], outline=235, width=chalk_width)     # the pilot's ring
arm = 0.032 * SIZE
cd.line([(c - arm, c), (c + arm, c)], fill=225, width=int(chalk_width * 0.8))              # ... and its cross
cd.line([(c, c - arm), (c, c + arm)], fill=225, width=int(chalk_width * 0.8))
big = 0.26 * SIZE
for i in range(72):                                                                         # a dashed circle round it
    if i % 3 != 2:
        cd.arc([c - big, c - big, c + big, c + big], i * 5, i * 5 + 4, fill=int(rng.uniform(150, 235)), width=chalk_width)
for corner_x, corner_y in ((lo, lo), (hi, lo), (hi, hi), (lo, hi)):                         # a mark at each corner
    cd.line([(corner_x - 20 * K, corner_y - 20 * K), (corner_x + 20 * K, corner_y + 20 * K)], fill=225, width=int(chalk_width * 0.8))
chalk = worn_chalk(chalk)
# dirt in the paint: the clay shows through it a little
chalk_img = Image.blend(Image.new("RGB", (SIZE, SIZE), CHALK), img, 0.22)
img = Image.composite(chalk_img, img, chalk)
lighten_height(chalk, 0.12)

# ------------------------------------------------------------------------------------------------ grass at the edges
draw = ImageDraw.Draw(img)
for side in range(4):
    for _ in range(4600):
        t = rng.random() ** 2.5            # mostly close to the edge, never in past the chalk
        depth = (0.01 + 0.11 * t) * SIZE
        along = rng.uniform(0, SIZE)
        if side == 0:
            x, y, base_angle = depth, along, math.pi / 2
        elif side == 1:
            x, y, base_angle = SIZE - depth, along, math.pi / 2
        elif side == 2:
            x, y, base_angle = along, depth, 0.0
        else:
            x, y, base_angle = along, SIZE - depth, 0.0
        colour = rng.choice(GRASS)
        for _ in range(rng.randint(3, 7)):
            a = rng.uniform(-1.2, 1.2) + base_angle + (math.pi / 2 if base_angle == 0.0 else 0.0)
            ln = rng.uniform(2, 5) * K
            draw.line([(x, y), (x + math.cos(a) * ln * 0.5, y - math.sin(a) * ln)], fill=colour, width=max(1, int(K * 0.8)))

# ------------------------------------------------------------------------------------------------ relief and finish
# The height map, lit from the upper left: an emboss, softened, multiplied back over the colours
height = blurred(height, 0.7 * K)
emboss = height.filter(ImageFilter.Kernel((3, 3), [-2, -1, 0, -1, 1, 1, 0, 1, 2], scale=1, offset=128))
shade = emboss.point(lambda v: max(0, min(255, int(128 + (v - 128) * 1.1))))
shade_rgb = Image.merge("RGB", [shade.point(lambda v: int(190 + v * 0.25))] * 3)       # 190 .. 254: darkens, rarely brightens
img = ImageChops.multiply(img, shade_rgb)
img = Image.eval(img, lambda v: min(255, int(v * 1.2)))

# Fine grain all over: the clay multiplied by a faint noise
grain = Image.effect_noise((SIZE, SIZE), 40).filter(ImageFilter.GaussianBlur(0.6))
img = ImageChops.multiply(img, Image.merge("RGB", [grain.point(lambda v: min(255, 214 + v // 6))] * 3))
img = img.filter(ImageFilter.GaussianBlur(0.5))
img.save(OUT_PATH, optimize=True)
print("wrote", OUT_PATH, img.size)
