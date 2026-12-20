#!/usr/bin/env python3
"""Paints the trees of FalconryRC, data/SystemData/Textures/Trees.png (see source/PicaSim/TreeField.cpp). Pillow only.

An atlas of 4 x 2 cells, each a square with the tree standing on the bottom edge, in the middle, lit from the upper left,
the transparent parts of it see-through:
    0 1 2 3     round broadleaf trees (three of them), a poplar
    4 5 6 -     two pines, a bush (and the last cell is empty)
and data/SystemData/Textures/TreeShadow.png, a soft blob that is the shadow on the ground.
Everything is painted by this script, from nothing: no third-party picture or model is used. Each tree is built the way
foliage is: a dark mass inside, and over it thousands of small clusters of leaves, brighter the more they face the sun,
ragged at the edge and with gaps of sky showing through.

Usage:  python tools/generate_rocrow_trees.py   (from the repository root)
"""
import math
import random

from PIL import Image, ImageChops, ImageDraw, ImageFilter

CELL = 512
SS = 2                         # painted at twice the size, and shrunk
OUT = "data/SystemData/Textures/Trees.png"
OUT_SHADOW = "data/SystemData/Textures/TreeShadow.png"
LIGHT = (-0.55, -0.70)         # towards the sun in the picture (x right, y down): up and to the left


def clamp(v, a=0.0, b=1.0):
    return max(a, min(b, v))


def mix(a, b, t):
    return tuple(a[i] + (b[i] - a[i]) * t for i in range(3))


def shade(base, dark, bright, light):
    """base colour, taken towards dark (light 0) or bright (light 1) - light 0.5 is the colour itself"""
    if light < 0.5:
        return mix(dark, base, light * 2.0)
    return mix(base, bright, (light - 0.5) * 2.0)


class Canvas:
    def __init__(self):
        size = CELL * SS
        self.size = size
        self.rgb = Image.new("RGB", (size, size), (60, 85, 40))
        self.mask = Image.new("L", (size, size), 0)
        self.d_rgb = ImageDraw.Draw(self.rgb)
        self.d_mask = ImageDraw.Draw(self.mask)

    def ellipse(self, cx, cy, rx, ry, colour, alpha=255):
        box = (cx - rx, cy - ry, cx + rx, cy + ry)
        self.d_rgb.ellipse(box, fill=tuple(int(max(0, min(255, c))) for c in colour))
        self.d_mask.ellipse(box, fill=alpha)

    def hole(self, cx, cy, rx, ry):
        self.d_mask.ellipse((cx - rx, cy - ry, cx + rx, cy + ry), fill=0)

    def line(self, p0, p1, width, colour):
        c = tuple(int(max(0, min(255, v))) for v in colour)
        self.d_rgb.line([p0, p1], fill=c, width=width)
        self.d_mask.line([p0, p1], fill=255, width=width)
        r = width / 2.0
        for p in (p0, p1):
            self.ellipse(p[0], p[1], r, r, c)

    def result(self, seed):
        img = self.rgb.convert("RGBA")
        img.putalpha(self.mask)
        img = img.resize((CELL, CELL), Image.LANCZOS)
        return keep_attached(img, seed)


def keep_attached(img, seed):
    """Only what holds together with the tree's foot (seed, in the shrunk picture) is kept: a cluster of leaves standing
    off on its own, with nothing joining it to the branches, would float in the air"""
    alpha = img.getchannel("A")
    apx = alpha.load()
    w, h = img.size
    sx, sy = seed
    while sy > 0 and apx[sx, sy] < 24:
        sy -= 1
    keep = bytearray(w * h)
    stack = [(sx, sy)]
    keep[sy * w + sx] = 1
    while stack:
        x, y = stack.pop()
        for nx, ny in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if 0 <= nx < w and 0 <= ny < h and not keep[ny * w + nx] and apx[nx, ny] >= 24:
                keep[ny * w + nx] = 1
                stack.append((nx, ny))
    removed = 0
    for y in range(h):
        for x in range(w):
            if apx[x, y] and not keep[y * w + x]:
                # (the soft rim of what is kept stays)
                near = any(0 <= x + dx < w and 0 <= y + dy < h and keep[(y + dy) * w + x + dx]
                           for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
                if not near:
                    apx[x, y] = 0
                    removed += 1
    img.putalpha(alpha)
    return img


def branch(cv, p0, p1, w0, w1, colour):
    """A branch tapering from p0 to p1, a little crooked"""
    steps = 8
    prev = p0
    for i in range(1, steps + 1):
        t = i / float(steps)
        x = p0[0] + (p1[0] - p0[0]) * t + math.sin(t * 7.0 + p0[0] * 0.01) * 3 * SS * (1 - t)
        y = p0[1] + (p1[1] - p0[1]) * t
        cv.line(prev, (x, y), max(1, int((w0 + (w1 - w0) * t) * SS)), colour)
        prev = (x, y)


def dot_cluster(cv, rng, cx, cy, radius, count, base, dark, bright, crown, light_bias=0.0, size=(7, 14), flat=1.0):
    """A cluster of leaves: small two-tone blobs scattered about (cx, cy), the lighter the nearer the sun's side of the
    cluster and of the crown it is in. crown = (ccx, ccy, crx, cry): the whole crown, for its overall shading."""
    dots = []
    for _ in range(count):
        a = rng.uniform(0, 2 * math.pi)
        r = radius * math.sqrt(rng.random())
        x = cx + math.cos(a) * r
        y = cy + math.sin(a) * r * flat
        # How much it faces the sun: the cluster's own side, and the crown's
        lx = (x - cx) / max(radius, 1.0)
        ly = (y - cy) / max(radius * flat, 1.0)
        local = lx * LIGHT[0] + ly * LIGHT[1]
        nx = (x - crown[0]) / crown[2]
        ny = (y - crown[1]) / crown[3]
        overall = nx * LIGHT[0] + ny * LIGHT[1]
        light = clamp(0.50 + 0.20 * local + 0.46 * overall + light_bias + rng.uniform(-0.09, 0.09))
        dots.append((light, x, y))
    dots.sort()
    for light, x, y in dots:
        s = rng.uniform(size[0], size[1]) * SS
        jitter = rng.uniform(-0.06, 0.06)
        col = shade((base[0] * (1 + jitter), base[1] * (1 - jitter * 0.5), base[2]), dark, bright, light)
        shadow = mix(dark, base, 0.25)
        # a darker leaf-edge under it, then the leaf lit
        cv.ellipse(x + s * 0.10, y + s * 0.15, s, s * 0.85, mix(shadow, col, 0.45))
        cv.ellipse(x, y, s * 0.86, s * 0.72, col)
        if light > 0.7 and rng.random() < 0.5:
            cv.ellipse(x + LIGHT[0] * s * 0.25, y + LIGHT[1] * s * 0.25, s * 0.35, s * 0.28, mix(col, bright, 0.55))


def raggedness(cv, rng, crown, count, base, dark, bright, spread=1.0):
    """Little tufts out round the edge of the crown, and gaps of sky in it near the edge"""
    ccx, ccy, crx, cry = crown
    for _ in range(count):
        a = rng.uniform(0, 2 * math.pi)
        r = rng.uniform(0.86, 0.98 * spread)
        x = ccx + math.cos(a) * crx * r
        y = ccy + math.sin(a) * cry * r
        light = clamp(0.42 + 0.34 * (math.cos(a) * LIGHT[0] + math.sin(a) * LIGHT[1]) + rng.uniform(-0.10, 0.10))
        s = rng.uniform(3.0, 6.5) * SS
        cv.ellipse(x, y, s, s * 0.8, shade(base, dark, bright, light))
    for _ in range(count // 8):
        a = rng.uniform(0, 2 * math.pi)
        r = rng.uniform(0.80, 1.0)
        x = ccx + math.cos(a) * crx * r
        y = ccy + math.sin(a) * cry * r
        cv.hole(x, y, rng.uniform(2.5, 6) * SS, rng.uniform(2, 5) * SS)


def trunk(cv, rng, x0, y0, x1, y1, w0, w1, colour, branches):
    """A tapering trunk from (x0, y0) at the base up to (x1, y1), and branches (list of (fraction up, dx, dy, width))"""
    steps = 40
    prev = (x0, y0)
    for i in range(1, steps + 1):
        t = i / float(steps)
        x = x0 + (x1 - x0) * t + math.sin(t * 5.0 + x0) * 4 * SS
        y = y0 + (y1 - y0) * t
        w = (w0 + (w1 - w0) * t) * SS
        light = 0.45 + 0.1 * math.sin(t * 9.0)
        cv.line(prev, (x, y), max(1, int(w)), mix((colour[0] * 0.5, colour[1] * 0.5, colour[2] * 0.5), colour, light))
        # the lit left side of the bark
        cv.line((prev[0] - w * 0.22, prev[1]), (x - w * 0.22, y), max(1, int(w * 0.35)),
                (colour[0] * 1.25, colour[1] * 1.2, colour[2] * 1.15))
        prev = (x, y)
    for frac, dx, dy, width in branches:
        bx = x0 + (x1 - x0) * frac
        by = y0 + (y1 - y0) * frac
        cv.line((bx, by), (bx + dx * SS, by + dy * SS), max(1, int(width * SS)), (colour[0] * 0.8, colour[1] * 0.8, colour[2] * 0.8))


def broadleaf(seed, base, size=1.0, wide=1.0, light_bias=0.0):
    rng = random.Random(seed)
    cv = Canvas()
    s = CELL * SS
    cx = s * 0.5
    ground = s * 0.985
    crown = (cx, s * 0.40, s * 0.36 * wide * size, s * 0.325 * size)
    dark = (base[0] * 0.30, base[1] * 0.34, base[2] * 0.40)
    bright = (min(255, base[0] * 1.45 + 25), min(255, base[1] * 1.38 + 22), min(255, base[2] * 1.15 + 10))
    top_trunk = s * 0.68
    trunk(cv, rng, cx, ground, cx + rng.uniform(-12, 12) * SS, top_trunk, 16, 8, (78, 62, 46), [
        (0.55, -70 * wide, -80, 5), (0.62, 80 * wide, -90, 5), (0.78, -40, -90, 4), (0.8, 55, -70, 4)])
    ccx, ccy, crx, cry = crown
    # Lumps of foliage, the upper ones drawn last so the sun is on them
    lumps = []
    for _ in range(62):
        a = rng.uniform(0, 2 * math.pi)
        r = math.sqrt(rng.random()) * 0.90
        lumps.append((ccy + math.sin(a) * cry * r, ccx + math.cos(a) * crx * r))
    lumps.sort(reverse=True)
    # Boughs from the top of the trunk out to the lumps, so every one is held up (they show through the gaps)
    bark = (60, 48, 36)
    fork = (cx, top_trunk)
    for i, (y, x) in enumerate(lumps):
        if i % 2 == 0:
            branch(cv, fork, (x, y), 5.5 if i < 12 else 3.5, 1.5, bark)
    # The dark mass inside the crown
    for _ in range(26):
        a = rng.uniform(0, 2 * math.pi)
        r = math.sqrt(rng.random()) * 0.55
        x = ccx + math.cos(a) * crx * r
        y = ccy + math.sin(a) * cry * r + cry * 0.06
        cv.ellipse(x, y, crx * 0.26, cry * 0.26, dark)
    for y, x in lumps:
        rad = rng.uniform(0.15, 0.23) * crx
        dot_cluster(cv, rng, x, y, rad, 230, base, dark, bright, crown, light_bias, (4.5, 10), 0.85)
    raggedness(cv, rng, crown, 420, base, dark, bright)
    return cv.result((CELL // 2, CELL - 4))


def poplar(seed, base):
    rng = random.Random(seed)
    cv = Canvas()
    s = CELL * SS
    cx = s * 0.5
    crown = (cx, s * 0.48, s * 0.17, s * 0.39)
    dark = (base[0] * 0.30, base[1] * 0.34, base[2] * 0.40)
    bright = (min(255, base[0] * 1.45 + 25), min(255, base[1] * 1.38 + 22), min(255, base[2] * 1.15 + 10))
    trunk(cv, rng, cx, s * 0.985, cx, s * 0.80, 12, 8, (82, 68, 52), [])
    ccx, ccy, crx, cry = crown
    # the trunk carries on up inside the crown, with branches swept up off it
    branch(cv, (cx, s * 0.80), (cx, ccy - cry * 0.8), 7, 2, (66, 54, 42))
    for k in range(10):
        y0 = s * 0.80 - (s * 0.80 - (ccy - cry * 0.7)) * (k + 0.5) / 10.0
        side = -1 if k % 2 else 1
        branch(cv, (cx, y0), (cx + side * crx * 0.7, y0 - cry * 0.18), 3, 1.2, (66, 54, 42))
    for _ in range(18):
        y = ccy + rng.uniform(-0.8, 0.85) * cry
        half = crx * math.sqrt(max(0.05, 1 - ((y - ccy) / cry) ** 2))
        cv.ellipse(ccx + rng.uniform(-0.4, 0.4) * half, y, half * 0.7, cry * 0.13, dark)
    lumps = []
    for i in range(34):
        y = ccy + rng.uniform(-0.9, 0.85) * cry
        half = crx * math.sqrt(max(0.04, 1 - ((y - ccy) / cry) ** 2))
        lumps.append((y, ccx + rng.uniform(-0.65, 0.65) * half))
    lumps.sort(reverse=True)
    for y, x in lumps:
        dot_cluster(cv, rng, x, y, rng.uniform(0.7, 1.0) * crx * 0.75, 170, base, dark, bright, crown, 0.0, (4, 9), 1.3)
    raggedness(cv, rng, crown, 300, base, dark, bright)
    return cv.result((CELL // 2, CELL - 4))


def pine(seed, base, tiers=9, size=1.0):
    rng = random.Random(seed)
    cv = Canvas()
    s = CELL * SS
    cx = s * 0.5
    crown = (cx, s * 0.50, s * 0.23 * size, s * 0.46)
    dark = (base[0] * 0.28, base[1] * 0.34, base[2] * 0.36)
    bright = (min(255, base[0] * 1.6 + 20), min(255, base[1] * 1.45 + 20), min(255, base[2] * 1.3 + 12))
    trunk(cv, rng, cx, s * 0.985, cx, s * 0.22, 14, 4, (74, 56, 42), [])
    top = s * 0.04
    bottom = s * 0.80
    # Tiers of drooping boughs, the lowest widest, drawn from the top down so the lower ones overlap the upper
    for k in range(tiers):
        t = k / float(tiers - 1)
        y = top + (bottom - top) * (0.06 + 0.94 * t)
        half = crown[2] * (0.10 + 0.92 * t) * (1.0 + rng.uniform(-0.06, 0.06))
        for side in (-1, 1):
            branch(cv, (cx, y - s * 0.01), (cx + side * half * 0.95, y + s * 0.03), 3.5, 1.2, (58, 44, 34))
        for side in range(-3, 4):
            x = cx + side * half / 3.2
            yy = y + abs(side) * (s * 0.012) + rng.uniform(-4, 4) * SS
            rad = half * 0.42
            # per-bough dark underside
            cv.ellipse(x, yy + rad * 0.12, rad * 0.8, rad * 0.42, dark)
        for side in range(-3, 4):
            x = cx + side * half / 3.2
            yy = y + abs(side) * (s * 0.012) + rng.uniform(-4, 4) * SS
            rad = half * 0.40
            dot_cluster(cv, rng, x, yy, rad, 90, base, dark, bright, crown, -0.04 + 0.04 * (1 - t), (3.5, 8), 0.55)
    return cv.result((CELL // 2, CELL - 4))


def bush(seed, base):
    rng = random.Random(seed)
    cv = Canvas()
    s = CELL * SS
    cx = s * 0.5
    crown = (cx, s * 0.80, s * 0.40, s * 0.17)
    dark = (base[0] * 0.30, base[1] * 0.34, base[2] * 0.40)
    bright = (min(255, base[0] * 1.45 + 25), min(255, base[1] * 1.38 + 22), min(255, base[2] * 1.15 + 10))
    ccx, ccy, crx, cry = crown
    for _ in range(14):
        cv.ellipse(ccx + rng.uniform(-0.6, 0.6) * crx, ccy + rng.uniform(-0.1, 0.3) * cry, crx * 0.22, cry * 0.4, dark)
    lumps = [(ccy + rng.uniform(-0.65, 0.55) * cry, ccx + rng.uniform(-0.8, 0.8) * crx) for _ in range(16)]
    lumps.sort(reverse=True)
    for y, x in lumps:
        dot_cluster(cv, rng, x, y, rng.uniform(0.16, 0.26) * crx, 150, base, dark, bright, crown, 0.0, (4, 8.5), 0.8)
    raggedness(cv, rng, crown, 180, base, dark, bright)
    return cv.result((CELL // 2, int(CELL * 0.82)))


def shadow_blob():
    """A soft dark ellipse - the shadow on the ground, drawn flat and stretched by the game"""
    img = Image.new("RGBA", (CELL, CELL), (20, 28, 15, 0))
    mask = Image.new("L", (CELL, CELL), 0)
    d = ImageDraw.Draw(mask)
    d.ellipse((CELL * 0.12, CELL * 0.12, CELL * 0.88, CELL * 0.88), fill=255)
    mask = mask.filter(ImageFilter.GaussianBlur(CELL * 0.11))
    img.putalpha(mask)
    return img


def main():
    cells = [
        broadleaf(11, (64, 90, 38), 1.0, 1.0, 0.00),
        broadleaf(23, (76, 98, 40), 1.06, 1.12, 0.03),
        broadleaf(37, (84, 96, 38), 0.94, 0.95, -0.02),
        poplar(5, (60, 90, 38)),
        pine(7, (34, 62, 46), 9, 1.0),
        pine(19, (40, 68, 46), 8, 0.9),
        bush(3, (72, 96, 40)),
    ]
    atlas = Image.new("RGBA", (CELL * 4, CELL * 2), (60, 85, 40, 0))
    for i, cell in enumerate(cells):
        # Where it is see-through, keep a leaf colour under it, so that no dark fringe shows when it is drawn smoothed
        r, g, b, a = cell.split()
        fill = Image.new("RGBA", cell.size, (62, 90, 42, 0))
        cell = Image.alpha_composite(fill, cell)
        cell.putalpha(a)
        atlas.paste(cell, ((i % 4) * CELL, (i // 4) * CELL))
    # A palette keeps it small: 256 colours (with their see-through) are plenty for painted foliage
    quant = atlas.quantize(colors=255, method=Image.FASTOCTREE, dither=Image.NONE)
    quant.save(OUT, optimize=True)
    shadow = shadow_blob().resize((128, 128), Image.LANCZOS)
    shadow.save(OUT_SHADOW, optimize=True)
    print("saved", OUT, OUT_SHADOW)


if __name__ == "__main__":
    main()
