#!/usr/bin/env python3
"""Paints the texture atlases of the FalconryRC intro's dolls (layout in munecos_atlas.py): data/SystemData/Objects/
Munecos/Cetrero.png and Piloto.png. Companion to generate_munecos.py, which maps the models onto them.

Every material is painted procedurally: a base colour with soft mottling, a faint grain, and the weave or surface of
the material - linen with its slubs, diagonal twill for the breeches, denim (an indigo warp over a pale weft in a steep
twill, with slubs and worn, faded patches), a fine knit for the T-shirt and ribbing for its bands (a line of stitching
along each edge), fuzzy felt for the hat, grained and creased leather, brushed metal, glossy plastic, barred
feathers, a twisted cord, a woven lanyard, rubber soles with tread. Cloth and leather are lit as relief, so they look
draped and worn: the cloth's folds hang along the body and limbs (the way the tiles are laid on them, see
generate_munecos.py) with a few smaller creases across, and the leather has its grain and creases. The weaves and the grain are kept fine and faint, and the grain softened:
seen close up (the intro zooms in on the dolls) a strong pixel-sized pattern reads as speckle, and from further off
it only shimmers. The face tile is the head's own map (by longitude and latitude) with the
face painted on: eyes with iris and pupil, eyelids, eyebrows, nostrils, lips, a little colour in the cheeks, the
hairline all round the head, and on the falconer a short beard and moustache.

Only needs Pillow. Deterministic (fixed seeds). Run from the repository root.
"""
import math
import os
import random

from PIL import Image, ImageDraw, ImageFilter

from munecos_atlas import ATLAS, LAYOUTS, TILE, tile_rect

OUT_DIR = os.path.join("data", "SystemData", "Objects", "Munecos")
K = TILE // 256   # the patterns below were laid out for 256-pixel tiles: everything in pixels is scaled by this


# ======================================================================================================================
# Noise
# ======================================================================================================================
def value_noise(w, h, cell_x, cell_y, rng):
    """Smooth random values 0..1 varying over about cell_x by cell_y pixels: a coarse random grid, smoothly enlarged"""
    gw, gh = max(2, w // cell_x + 2), max(2, h // cell_y + 2)
    grid = Image.new("L", (gw, gh))
    grid.putdata([rng.randrange(256) for _ in range(gw * gh)])
    big = grid.resize((gw * cell_x, gh * cell_y), Image.BICUBIC).crop((0, 0, w, h))
    return [v / 255.0 for v in big.tobytes()]


def fine_noise(w, h, rng, soften=0.8):
    """Per-pixel random values 0..1, a little blurred (by soften pixels) and stretched back out to the full range, so
    the grain is soft rather than a pixel-sharp speckle"""
    img = Image.new("L", (w, h))
    img.putdata([rng.randrange(256) for _ in range(w * h)])
    if soften > 0:
        img = img.filter(ImageFilter.GaussianBlur(soften))
        lo, hi = img.getextrema()
        img = img.point(lambda v: int((v - lo) * 255 / max(hi - lo, 1)))
    return [v / 255.0 for v in img.tobytes()]


def relief(w, h, rng, layers, light=(-0.55, -0.83), strength=9.0):
    """Shading (a multiplier about 1) of a surface in relief: the height is a sum of layers (cell_x, cell_y, weight,
    ridged) of smooth noise - ridged ones are folded into sharp creases - lit from light (a direction in the tile,
    x right, y down; how strongly by strength) and darker down in the hollows"""
    height = [0.0] * (w * h)
    for cell_x, cell_y, weight, ridged in layers:
        n = value_noise(w, h, cell_x, cell_y, rng)
        for i, v in enumerate(n):
            height[i] += weight * ((1.0 - abs(2.0 * v - 1.0)) if ridged else v)
    total = sum(weight for _, _, weight, _ in layers) or 1.0
    mean = sum(height) / len(height)
    lx, ly = light
    out = [1.0] * (w * h)
    for y in range(h):
        y0, y1 = (y - 1) % h, (y + 1) % h
        for x in range(w):
            x0, x1 = (x - 1) % w, (x + 1) % w
            i = y * w + x
            gx = (height[y * w + x1] - height[y * w + x0]) / total
            gy = (height[y1 * w + x] - height[y0 * w + x]) / total
            out[i] = 1.0 - (gx * lx + gy * ly) * strength / K + 0.35 * (height[i] - mean) / total
    return out


# Folds in cloth hanging along the body and limbs (long, along the tile's height), with smaller creases across
DRAPE = [(14, 70, 1.0, True), (30, 110, 0.7, False), (40, 9, 0.25, True)]


def clamp8(v):
    return 0 if v < 0 else 255 if v > 255 else int(v)


def paint(w, h, colour_at):
    img = Image.new("RGB", (w, h))
    img.putdata([colour_at(i % w, i // w, i) for i in range(w * h)])
    return img


def lerp3(a, b, t):
    return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t)


def shaded(base, s):
    return (clamp8(base[0] * s), clamp8(base[1] * s), clamp8(base[2] * s))


# ======================================================================================================================
# Materials. Each returns a w x h RGB image.
# ======================================================================================================================
def cloth(w, h, base, weave, rng, grain=0.10, mottle=0.08, folds=0.10, drape=0.5, slubs=0.0):
    """A woven or knitted fabric: soft grain, mottling, broad folds, a faint weave, its drape (folds in relief, see
    DRAPE) and, for linen, slubs - the odd thicker, paler thread. The grain and mottle given are the old, stronger
    values: they're scaled down here."""
    f = fine_noise(w, h, rng)
    m = value_noise(w, h, 10 * K, 10 * K, rng)
    folds_n = value_noise(w, h, 90 * K, 40 * K, rng)
    draped = relief(w, h, rng, [(cx * K, cy * K, wt, r) for cx, cy, wt, r in DRAPE]) if drape > 0 else None
    slub = value_noise(w, h, 1, 18 * K, rng) if slubs > 0 else None
    slub_x = value_noise(w, h, 18 * K, 1, rng) if slubs > 0 else None

    def weave_at(x, y):
        # smooth (sine) threads rather than hard-edged blocks, about a millimetre or two apart
        if weave == "plain":    # over-under: a fine checker of threads
            return 0.018 * math.sin(x * 1.6) * math.sin(y * 1.6)
        if weave == "twill":    # diagonal ribs
            return 0.03 * math.sin((x + y) * 0.8)
        if weave == "knit":     # vertical ribs of loops
            return 0.028 * math.sin(x * 1.3) + 0.01 * math.sin(y * 1.3)
        if weave == "canvas":   # coarser plain weave
            return 0.03 * math.sin(x * 1.0) * math.sin(y * 1.0)
        return 0.0

    def at(x, y, i):
        s = (1.0 + 0.5 * grain * (f[i] - 0.5) * 2 + 0.8 * mottle * (m[i] - 0.5) * 2 + folds * (folds_n[i] - 0.5) * 2
             + weave_at(x, y))
        if draped:
            s += drape * (draped[i] - 1.0)
        if slub:
            s += slubs * (max(0.0, slub[i] - 0.82) + max(0.0, slub_x[i] - 0.84)) * 4.0
        return shaded(base, s)
    return paint(w, h, at)


def ribbing(w, h, base, rng):
    """Knitted ribbing for the T-shirt's bands: bold ribs along the band (across the tile), with a line of stitching
    along each edge of the band - the bands are narrow strips laid along the top of the tile"""
    f = fine_noise(w, h, rng)
    m = value_noise(w, h, 12 * K, 12 * K, rng)

    def at(x, y, i):
        rib = 0.07 * math.sin(x * 2.2 / K)
        # the bands are about 2-3cm wide (10-15 pixels at 512 per metre, from the top of the tile): stitching just
        # inside each edge, a row of short dashes
        stitch = 0.0
        yk = y / K
        for row in (2.5, 11.0):
            if abs(yk - row) < 0.8 and (x // (3 * K)) % 2 == 0:
                stitch = -0.10
        return shaded(base, 0.94 + rib + stitch + 0.05 * (f[i] - 0.5) + 0.04 * (m[i] - 0.5))
    return paint(w, h, at)


def denim(w, h, rng):
    """Jeans: an indigo warp over a pale weft in a steep twill, the warp's slubs (uneven threads) streaking it along its
    length, faded in broad patches and worn paler along the folds' ridges, which hang along the legs"""
    blue, pale = (40, 60, 106), (158, 168, 190)
    f = fine_noise(w, h, rng)
    fade = value_noise(w, h, 70 * K, 50 * K, rng)
    streak = value_noise(w, h, 2 * K, 34 * K, rng)
    slub = value_noise(w, h, 1, 22 * K, rng)
    draped = relief(w, h, rng, [(cx * K, cy * K, wt, r) for cx, cy, wt, r in DRAPE])

    def at(x, y, i):
        # the twill's ribs run steeply, about one every 1.5 pixels across: where the pale weft shows between the warp
        twill = 0.5 + 0.5 * math.sin((x * 1.0 + y * 0.45) * 1.9)
        worn = max(0.0, draped[i] - 1.0)
        t = (0.07 * twill + 0.16 * fade[i] + 0.10 * streak[i] + 0.10 * max(0.0, slub[i] - 0.75) * 4.0 + 0.04 * f[i]
             + 0.9 * worn)
        return shaded(lerp3(blue, pale, min(t, 1.0)), 0.95 + 0.06 * f[i] + 0.55 * (draped[i] - 1.0))
    return paint(w, h, at)


def leather(w, h, base, rng, creases=60, sheen=0.10):
    """Mottled, grained leather, with creases and the odd scuff"""
    f = fine_noise(w, h, rng)
    m = value_noise(w, h, 18 * K, 18 * K, rng)
    broad = value_noise(w, h, 80 * K, 80 * K, rng)
    lines = Image.new("L", (w, h), 128)
    d = ImageDraw.Draw(lines)
    for _ in range(creases * K * K):
        x, y = rng.uniform(0, w), rng.uniform(0, h)
        a = rng.uniform(0, math.pi)
        length = rng.uniform(10, 45) * K
        pts = []
        for k in range(6):
            pts.append((x, y))
            a += rng.uniform(-0.4, 0.4)
            x += math.cos(a) * length / 5
            y += math.sin(a) * length / 5
        d.line(pts, fill=rng.choice((80, 92, 165)), width=K)
    lines = lines.filter(ImageFilter.GaussianBlur(0.8 * K))
    crease = [(v - 128) / 128.0 for v in lines.tobytes()]
    # The grain: a fine pebbling, in relief
    grain = relief(w, h, rng, [(2 * K, 2 * K, 1.0, False), (6 * K, 5 * K, 0.5, True)], strength=1.2)

    def at(x, y, i):
        s = (1.0 + 0.06 * (f[i] - 0.5) + 0.16 * (m[i] - 0.5) + sheen * (broad[i] - 0.5) * 2 + 0.30 * crease[i]
             + 0.5 * (grain[i] - 1.0))
        return shaded(base, s)
    return paint(w, h, at)


def skin(w, h, base, rng):
    f = fine_noise(w, h, rng)
    m = value_noise(w, h, 24 * K, 24 * K, rng)
    blush = (196, 120, 104)

    def at(x, y, i):
        c = lerp3(base, blush, 0.12 * m[i])
        return shaded(c, 0.97 + 0.03 * (f[i] - 0.5) + 0.06 * (m[i] - 0.5))
    return paint(w, h, at)


def hair(w, h, base, rng):
    """Strands: noise stretched along the hair"""
    strands = value_noise(w, h, 2 * K, 60 * K, rng)
    clumps = value_noise(w, h, 16 * K, 90 * K, rng)
    f = fine_noise(w, h, rng)

    def at(x, y, i):
        return shaded(base, 0.75 + 0.45 * strands[i] + 0.25 * (clumps[i] - 0.5) + 0.10 * (f[i] - 0.5))
    return paint(w, h, at)


def brushed_metal(w, h, base, rng):
    brush = value_noise(w, h, 80 * K, 1, rng)
    f = fine_noise(w, h, rng)

    def at(x, y, i):
        highlight = 0.25 * math.exp(-((y / h - 0.35) ** 2) / 0.02)
        return shaded(base, 0.85 + 0.20 * brush[i] + 0.05 * f[i] + highlight)
    return paint(w, h, at)


def brass(w, h, rng):
    base = (184, 150, 72)
    m = value_noise(w, h, 30 * K, 30 * K, rng)
    f = fine_noise(w, h, rng)

    def at(x, y, i):
        glint = 0.35 * math.exp(-(((x + y) / (w + h) - 0.45) ** 2) / 0.01)
        return shaded(base, 0.80 + 0.25 * m[i] + 0.06 * f[i] + glint)
    return paint(w, h, at)


def plastic(w, h, base, rng):
    """Glossy dark plastic: almost uniform, with a soft sheen and a faint speckle"""
    sheen = value_noise(w, h, 120 * K, 120 * K, rng)
    f = fine_noise(w, h, rng)

    def at(x, y, i):
        return shaded(base, 0.90 + 0.35 * sheen[i] + 0.05 * f[i])
    return paint(w, h, at)


def feathers(w, h, rng):
    """Brown feathers barred in darker bands, each with a pale shaft"""
    light, dark = (150, 124, 92), (70, 54, 40)
    f = fine_noise(w, h, rng)
    wobble = value_noise(w, h, 40 * K, 40 * K, rng)

    def at(x, y, i):
        bar = 0.5 + 0.5 * math.sin((y / K + 12 * wobble[i]) * 0.35)
        c = lerp3(dark, light, bar)
        if ((x // K) % 24) in (11, 12):
            c = lerp3(c, (220, 210, 190), 0.6)
        return shaded(c, 0.9 + 0.2 * f[i])
    return paint(w, h, at)


def cord(w, h, base, rng):
    """A twisted cord: diagonal strands"""
    f = fine_noise(w, h, rng)

    def at(x, y, i):
        twist = 0.5 + 0.5 * math.sin((x * 0.6 + y * 0.9) / K)
        return shaded(base, 0.80 + 0.25 * twist + 0.08 * f[i])
    return paint(w, h, at)


def lanyard(w, h, rng):
    """A woven strap: orange, with a darker stripe along each edge and a tiny herringbone"""
    base, stripe = (240, 128, 24), (160, 60, 10)
    f = fine_noise(w, h, rng)

    def at(x, y, i):
        xk, yk = x // K, y // K
        c = stripe if (yk % 32) < 4 else base
        herring = 0.04 if ((xk + (yk if (xk // 4) & 1 else -yk)) >> 1) & 1 else -0.04
        return shaded(c, 0.95 + herring + 0.08 * (f[i] - 0.5))
    return paint(w, h, at)


def rubber_soles(w, h, rng):
    """Grey rubber with a tread of ridges"""
    base = (92, 92, 96)
    f = fine_noise(w, h, rng)

    def at(x, y, i):
        tread = -0.25 if ((y // K) % 10) < 3 else 0.0
        return shaded(base, 1.0 + tread + 0.15 * (f[i] - 0.5))
    return paint(w, h, at)


def trainers(w, h, rng):
    """White trainers: smooth leather and a perforated mesh, with a faint grubbiness"""
    base = (236, 236, 232)
    dirt = value_noise(w, h, 40 * K, 40 * K, rng)
    f = fine_noise(w, h, rng)

    def at(x, y, i):
        hole = -0.14 if ((x // K) % 8) in (3, 4) and ((y // K) % 8) in (3, 4) and y > h // 2 else 0.0
        return shaded(base, 0.93 + hole - 0.12 * dirt[i] * dirt[i] + 0.05 * (f[i] - 0.5))
    return paint(w, h, at)


# ======================================================================================================================
# The face: the head's map by longitude (across, 0 = front, in the middle) and latitude (down from the crown)
# ======================================================================================================================
def face(w, h, skin_base, hair_base, rng, beard, eye_colour, brow_scale=1.0):
    ss = 3  # drawn larger and reduced, for smooth edges
    W, H = w * ss, h * ss
    img = skin(w, h, skin_base, rng).resize((W, H), Image.BICUBIC)
    hair_img = hair(w, h, hair_base, rng).resize((W, H), Image.BICUBIC)

    def px(lon, lat):
        return ((lon + 180.0) / 360.0 * W, (90.0 - lat) / 180.0 * H)

    def smooth(a, b, x):
        t = min(max((x - a) / (b - a), 0.0), 1.0)
        return t * t * (3.0 - 2.0 * t)

    def hairline(lon):
        """Latitude (degrees) below which the head is bare skin, all smooth round the head: high on the forehead,
        sweeping down the temples, a sideburn in front of each ear, and low at the nape"""
        a = abs(lon)
        line = 30.0 - 22.0 * smooth(35.0, 80.0, a) - 40.0 * smooth(100.0, 175.0, a)
        line -= 16.0 * math.exp(-((a - 84.0) / 6.0) ** 2)    # the sideburn
        # A gently irregular edge rather than a ruled line
        r = math.radians(lon)
        return line + 1.2 * math.sin(r * 9.0) + 0.8 * math.sin(r * 23.0 + 1.0)

    # Hair: everywhere above the hairline, with a soft edge
    mask = Image.new("L", (W, H), 0)
    mpx = mask.load()
    edges = [hairline(360.0 * x / W - 180.0) for x in range(W)]
    for y in range(H):
        lat = 90.0 - 180.0 * y / H
        for x in range(W):
            edge = edges[x]
            if lat > edge + 1.5:
                mpx[x, y] = 255
            elif lat > edge - 1.5:
                mpx[x, y] = int(255 * (lat - edge + 1.5) / 3.0)
    mask = mask.filter(ImageFilter.GaussianBlur(ss * 1.2 * K))
    img = Image.composite(hair_img, img, mask)

    d = ImageDraw.Draw(img)
    eyelid = tuple(int(c * 0.45) for c in hair_base)

    def ellipse(lon, lat, half_lon, half_lat, fill):
        x0, y0 = px(lon - half_lon, lat + half_lat)
        x1, y1 = px(lon + half_lon, lat - half_lat)
        d.ellipse((x0, y0, x1, y1), fill=fill)

    for side in (1, -1):
        lon = 22.0 * side
        # Eye: the white, the iris and pupil, a dark upper lid and lashes
        ellipse(lon, 11.0, 7.5, 2.6, (238, 236, 228))
        ellipse(lon, 11.0, 2.6, 2.6, eye_colour)
        ellipse(lon, 11.0, 1.1, 1.1, (20, 16, 14))
        ellipse(lon + 0.8 * side, 11.9, 0.5, 0.5, (250, 250, 250))  # catchlight
        x0, y0 = px(lon - 8.0, 13.0)
        x1, y1 = px(lon + 8.0, 9.0)
        d.arc((x0, y0, x1, y1 + (y1 - y0) * 0.6), 190, 350, fill=eyelid, width=ss * 2 * K)
        # A crease below, and a little shadow in the eye socket
        x0, y0 = px(lon - 6.0, 9.5)
        x1, y1 = px(lon + 6.0, 7.0)
        d.arc((x0, y0, x1, y1), 20, 160, fill=tuple(int(c * 0.82) for c in skin_base), width=ss * K)
        # Eyebrow: a thick arc over the eye, thinning to the outside
        brow = tuple(int(c * 0.8) for c in hair_base)
        for k in range(25):
            t = k / 24.0
            blon = lon + side * (-9.0 + 19.0 * t)
            blat = 18.0 + 2.0 * math.sin(math.pi * t) - 1.5 * t
            r = (1.6 - 0.8 * t) * brow_scale
            ellipse(blon, blat, r * 1.2, r, brow)
        # Nostril
        ellipse(4.5 * side, -7.0, 1.5, 1.0, tuple(int(c * 0.5) for c in skin_base))
        # Cheek colour
        cheek = Image.new("L", (W, H), 0)
        ImageDraw.Draw(cheek).ellipse((*px(lon + 6 * side - 9, -6), *px(lon + 6 * side + 9, -20)), fill=70)
        cheek = cheek.filter(ImageFilter.GaussianBlur(ss * 6 * K))
        img = Image.composite(Image.new("RGB", (W, H), (200, 110, 100)), img, cheek)
        d = ImageDraw.Draw(img)

    # Mouth: lips, with the dark line between them
    lips = (172, 94, 86)
    ellipse(0.0, -23.0, 11.0, 2.4, lips)
    x0, y0 = px(-11.0, -22.6)
    x1, y1 = px(11.0, -22.6)
    d.line(((x0, y0), ((x0 + x1) / 2, y0 + ss * K), (x1, y1)), fill=(98, 46, 44), width=ss * K)

    if beard:
        # A short beard and moustache: dense dark speckle on the jaw, chin and upper lip, leaving the lips clear
        beard_img = hair(w, h, tuple(int(c * 0.9) for c in hair_base), rng).resize((W, H), Image.BICUBIC)
        bmask = Image.new("L", (W, H), 0)
        bd = ImageDraw.Draw(bmask)
        bpx = bmask.load()
        for _ in range(30000 * K * K):
            lon = rng.uniform(-90, 90)
            lat = rng.uniform(-70, -5)
            a = abs(lon) / 90.0
            # The beard follows the jaw: from the sideburns down in front of the ears, along the jaw line to the
            # chin, between the cheeks (high at the sides, lower towards the mouth) and under the chin; thinning out
            # towards its edges. Plus the moustache over the lip, and never on the lips themselves.
            cheek_line = -14.0 - 12.0 * (1.0 - a)
            jaw_line = -38.0 - 22.0 * (1.0 - a * a)
            inside = min(cheek_line - lat, lat - jaw_line, (90.0 - abs(lon)) * 0.5)
            on_jaw = inside > 0 and rng.random() < min(inside / 5.0, 1.0)
            on_lip = -21.0 > lat > -25.5 and abs(lon) < 11
            on_tache = -20.5 < lat < -15.5 and abs(lon) < 13 - (lat + 20.5) * 0.4
            if (on_jaw and not on_lip) or on_tache:
                x, y = px(lon, lat)
                bd.ellipse((x - 1.5 * K, y - 1.5 * K, x + 1.5 * K, y + 1.5 * K), fill=rng.randrange(150, 256))
        bmask = bmask.filter(ImageFilter.GaussianBlur(ss * 0.6 * K))
        img = Image.composite(beard_img, img, bmask)

    return img.resize((w, h), Image.LANCZOS)


# ======================================================================================================================
def build(doll, painters):
    atlas = Image.new("RGB", (ATLAS, ATLAS), (128, 128, 128))
    for material in LAYOUTS[doll]:
        x0, y0, x1, y1 = tile_rect(doll, material)
        tile = painters[material](x1 - x0, y1 - y0)
        atlas.paste(tile, (x0, y0))
    path = os.path.join(OUT_DIR, doll + ".png")
    atlas.save(path, optimize=True)
    print("wrote", path)


def cetrero():
    rng = random.Random(1)
    skin_base, hair_base = (214, 160, 128), (66, 44, 28)
    build("Cetrero", {
        "face": lambda w, h: face(w, h, skin_base, hair_base, rng, beard=True, eye_colour=(84, 64, 38)),
        "skin": lambda w, h: skin(w, h, skin_base, rng),
        "hair": lambda w, h: hair(w, h, hair_base, rng),
        "hat": lambda w, h: cloth(w, h, (52, 70, 46), "felt", rng, grain=0.16, mottle=0.12, folds=0.06, drape=0.0),
        "shirt": lambda w, h: cloth(w, h, (226, 216, 186), "plain", rng, grain=0.06, mottle=0.03, folds=0.05,
                                    drape=0.55, slubs=0.05),
        "waistcoat": lambda w, h: leather(w, h, (112, 66, 34), rng),
        "strap": lambda w, h: leather(w, h, (62, 40, 22), rng, creases=40),
        "breeches": lambda w, h: cloth(w, h, (120, 112, 80), "twill", rng, folds=0.06, drape=0.6),
        "boots": lambda w, h: leather(w, h, (58, 36, 20), rng, creases=90, sheen=0.16),
        "glove": lambda w, h: leather(w, h, (198, 152, 92), rng, creases=70),
        "bag": lambda w, h: cloth(w, h, (92, 82, 50), "canvas", rng, drape=0.3),
        "buckle": lambda w, h: brass(w, h, rng),
        "cord": lambda w, h: cord(w, h, (222, 208, 172), rng),
        "feathers": lambda w, h: feathers(w, h, rng),
    })


def piloto():
    rng = random.Random(2)
    skin_base, hair_base = (210, 156, 122), (40, 30, 22)
    build("Piloto", {
        "face": lambda w, h: face(w, h, skin_base, hair_base, rng, beard=False, eye_colour=(70, 96, 110),
                                  brow_scale=0.85),
        "skin": lambda w, h: skin(w, h, skin_base, rng),
        "hair": lambda w, h: hair(w, h, hair_base, rng),
        "cap": lambda w, h: cloth(w, h, (196, 40, 32), "twill", rng, folds=0.06, drape=0.15),
        "tshirt": lambda w, h: cloth(w, h, (40, 132, 168), "knit", rng, mottle=0.04, folds=0.05, drape=0.6),
        "tshirt_rib": lambda w, h: ribbing(w, h, (36, 122, 156), rng),
        "jeans": lambda w, h: denim(w, h, rng),
        "belt": lambda w, h: leather(w, h, (40, 28, 20), rng, creases=40),
        "trainers": lambda w, h: trainers(w, h, rng),
        "soles": lambda w, h: rubber_soles(w, h, rng),
        "radio": lambda w, h: plastic(w, h, (30, 31, 34), rng),
        "metal": lambda w, h: brushed_metal(w, h, (176, 178, 184), rng),
        "lanyard": lambda w, h: lanyard(w, h, rng),
    })


if __name__ == "__main__":
    os.makedirs(OUT_DIR, exist_ok=True)
    cetrero()
    piloto()
