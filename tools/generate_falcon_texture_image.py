"""
Generates data/SystemData/Aeroplanes/Falcon/Falcon-Feathers.png: the falcon's 2048x1024 texture atlas (layout in
falcon_atlas.py), painted procedurally to approximate an adult peregrine falcon:
  - individual feather sprites (primaries, secondaries, tail) for the upper and under side of each, with a shaft,
    barbs and barring, cut out by their alpha channel
  - opaque plumage panels: slate-grey back and upper wing covered in overlapping, barred feathers, pale barred
    underwing and underparts, the black hood and moustache stripe with white cheeks, yellow cere/eye-ring/feet, the
    blue-grey beak, the eye and the talons
With "gyrfalcon" as its argument it paints Gyrfalcon/Gyrfalcon-Feathers.png instead, the same atlas for a white
morph gyrfalcon: white all over, the upperparts, wings and tail marked with dark brown arrowheads and bars, a finely
streaked crown, only a faint moustache and a sparsely spotted white breast.
Companion to generate_falcon_model.py, which maps Falcon.ac (and Gyrfalcon.ac) onto this atlas. Only needs Pillow.
Run from the repository root.
"""
import math
import os
import random
import sys

from PIL import Image, ImageDraw, ImageFilter

from falcon_atlas import ATLAS_W, ATLAS_H, REGIONS

GYRFALCON = len(sys.argv) > 1 and sys.argv[1] == "gyrfalcon"
if GYRFALCON:
    OUT_PATH = os.path.join("data", "SystemData", "Aeroplanes", "Gyrfalcon", "Gyrfalcon-Feathers.png")
else:
    OUT_PATH = os.path.join("data", "SystemData", "Aeroplanes", "Falcon", "Falcon-Feathers.png")
SS = 2  # supersampling, for smooth edges and fine detail

rng = random.Random(42)

# Palette (sRGB)
SLATE = (80, 90, 106)
SLATE_DARK = (52, 58, 70)
SLATE_PALE = (124, 136, 152)
HOOD = (28, 29, 34)
CREAM = (238, 230, 212)
BUFF = (224, 210, 186)
WHITE = (242, 239, 232)
BAR = (66, 62, 64)
YELLOW = (238, 188, 40)
YELLOW_DARK = (196, 146, 22)
BEAK_GREY = (126, 138, 158)
BEAK_DARK = (28, 28, 33)
# Gyrfalcon (white morph)
SNOW = (240, 238, 232)
SNOW_SHADE = (214, 212, 206)
GYR_MARK = (58, 46, 40)      # dark brown spots and bars
GYR_MARK_PALE = (120, 108, 100)


def mix(a, b, t):
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(3))


def vary(c, amount):
    f = 1.0 + rng.uniform(-amount, amount)
    return tuple(max(0, min(255, int(v * f))) for v in c)


def region_size(name):
    x0, y0, x1, y1 = REGIONS[name]
    return (x1 - x0) * SS, (y1 - y0) * SS


def new_layer(name, colour):
    """A supersampled RGB layer for a region. Painting is done on RGB images, where ImageDraw's RGBA ink blends."""
    w, h = region_size(name)
    img = Image.new("RGB", (w, h), colour)
    return img, ImageDraw.Draw(img, "RGBA"), w, h


def finish(layer, name, atlas, mask=None):
    """Downsample a supersampled region and paste it into the atlas. Feathers pass their outline as mask, which becomes
    a hard 0/255 alpha - as the shader's alpha test would make of it anyway, so what is painted is what is seen.
    Everything else is opaque."""
    x0, y0, x1, y1 = REGIONS[name]
    size = (x1 - x0, y1 - y0)
    small = layer.resize(size, Image.LANCZOS).convert("RGBA")
    if mask is not None:
        small.putalpha(mask.resize(size, Image.LANCZOS).point(lambda a: 255 if a >= 128 else 0))
    atlas.paste(small, (x0, y0))


#=======================================================================================================================
# Feathers
#=======================================================================================================================
FEATHERS = {
    # kind: (outline, upper base, upper bars, under base, under bars, number of bars)
    "primary":   ("pointed", SLATE_DARK, (40, 44, 54), (206, 200, 190), (92, 88, 90), 13),
    "secondary": ("rounded", SLATE, (58, 64, 78), (226, 218, 204), (96, 92, 92), 8),
    "tail":      ("square", (92, 102, 120), (46, 50, 60), (222, 214, 198), (86, 82, 84), 7),
}
if GYRFALCON:
    FEATHERS = {
        "primary":   ("pointed", (226, 222, 214), GYR_MARK, SNOW, GYR_MARK_PALE, 11),
        "secondary": ("rounded", SNOW, GYR_MARK, SNOW, GYR_MARK_PALE, 7),
        "tail":      ("square", SNOW, GYR_MARK, SNOW, GYR_MARK_PALE, 8),
    }


def feather_half_width(kind, s, upper_vane):
    """Half-width of the vane (0..1 of the available half-height) at s (0 = quill, 1 = tip)"""
    outline = FEATHERS[kind][0]
    if s < 0.05:
        w = 0.12                                    # bare quill
    elif s < 0.18:
        w = 0.12 + 0.88 * (s - 0.05) / 0.13
    else:
        w = 1.0
    if outline == "pointed":
        if s > 0.55:
            w *= max(0.0, 1.0 - ((s - 0.55) / 0.45) ** 1.7)
        if upper_vane:
            w *= 0.62                               # the narrow outer vane of a primary
    elif outline == "rounded":
        if s > 0.78:
            w *= math.sqrt(max(0.0, 1.0 - ((s - 0.78) / 0.22) ** 2))
        if upper_vane:
            w *= 0.85
    else:  # square-ended tail feather, just rounded off at the corners
        if s > 0.9:
            w *= math.sqrt(max(0.0, 1.0 - ((s - 0.9) / 0.1) ** 2))
    return w


def paint_feather(kind, upper, atlas):
    name = "%s_%s" % (kind, "upper" if upper else "under")
    _, up_base, up_bar, un_base, un_bar, num_bars = FEATHERS[kind]
    base = up_base if upper else un_base
    bar = up_bar if upper else un_bar
    # The background keeps the feather's own colour (only the alpha cuts it out), so mipmapping never pulls a dark
    # fringe in around the edge
    img, draw, w, h = new_layer(name, base)
    cy = h / 2.0
    max_hw = cy * 0.88

    # Gentle darkening towards the tip, as worn feathers do
    for x in range(0, w, 4):
        s = x / w
        draw.rectangle([x, 0, x + 4, h], fill=(0, 0, 0, int(46 * s * s)))

    # Barring: chevrons that follow the slope of the barbs (apex on the shaft, pointing back towards the quill),
    # starting clear of the quill
    slant = max_hw * (0.55 if upper else 0.8)
    start, end = 0.2 * w, (0.82 if kind == "tail" else 0.95) * w
    band = (end - start) / num_bars
    bar_alpha = (170 if upper else 70) if GYRFALCON else (70 if upper else 160)
    for b in range(num_bars):
        xb = start + b * band
        bw = band * (0.38 if upper else 0.45)
        draw.polygon([(xb, cy), (xb + slant, 0), (xb + slant + bw, 0), (xb + bw, cy),
                      (xb + slant + bw, h), (xb + slant, h)], fill=bar + (bar_alpha,))
    if kind == "tail" and not GYRFALCON:
        # Broad dark band just short of the tip, then a pale buff tip
        draw.rectangle([0.84 * w, 0, 0.93 * w, h], fill=mix(bar, (0, 0, 0), 0.3) + (190,))
        draw.rectangle([0.93 * w, 0, w, h], fill=BUFF + (255,))
    img = img.filter(ImageFilter.GaussianBlur(1.2 * SS))
    draw = ImageDraw.Draw(img, "RGBA")

    # Barbs: fine lines angled from the shaft towards the tip, each a slightly different shade
    for x in range(int(0.05 * w), w, 3 * SS):
        for side in (-1, 1):
            hw = feather_half_width(kind, x / w, side < 0) * max_hw
            if hw > 1:
                draw.line([(x, cy), (x + hw * 1.15, cy + side * hw)], fill=vary(base, 0.25) + (60,), width=SS)

    # Shaft (rachis): pale, tapering from the quill to the tip
    shaft_col = (196, 196, 190) if upper and not GYRFALCON else (246, 242, 232)
    top, bot = [], []
    for i in range(41):
        s = i / 40.0
        half = (2.6 - 2.0 * s) * SS
        top.append((s * w * 0.97, cy - half))
        bot.append((s * w * 0.97, cy + half))
    draw.polygon(top + bot[::-1], fill=shaft_col + (255,))

    # Outline, with a slightly darker edge for definition
    top, bot = [], []
    for i in range(121):
        s = i / 120.0
        top.append((s * w, cy - feather_half_width(kind, s, True) * max_hw))
        bot.append((s * w, cy + feather_half_width(kind, s, False) * max_hw))
    outline = top + bot[::-1]
    draw.line(outline + [outline[0]], fill=(0, 0, 0, 70), width=2 * SS)

    mask = Image.new("L", (w, h), 0)
    ImageDraw.Draw(mask).polygon(outline, fill=255)
    finish(img, name, atlas, mask)


#=======================================================================================================================
# Opaque plumage panels
#=======================================================================================================================
def shingles(draw, w, h, along_s, length, width, base, fringe, bar, num_bars):
    """Covers the panel in overlapping body feathers, like roof tiles: each a rounded feather with a pale fringe at
    its tip and a few dark bars parallel to it. Tips point towards +s (along_s) or +t (not along_s). Rows are drawn
    from the tip end back, so each row overlaps the bases of the one before, as on a real bird."""
    if along_s:
        def to_xy(a, b):
            return (a, b)
        extent_a, extent_b = w, h
    else:
        def to_xy(a, b):
            return (b, a)
        extent_a, extent_b = h, w

    def oval(ca, cb, ra, rb):
        p0, p1 = to_xy(ca - ra, cb - rb), to_xy(ca + ra, cb + rb)
        return [min(p0[0], p1[0]), min(p0[1], p1[1]), max(p0[0], p1[0]), max(p0[1], p1[1])]

    step_a, step_b = length * 0.5, width * 0.78
    rows = int(extent_a / step_a) + 3
    for r in range(rows, -1, -1):
        ca0 = r * step_a - length * 0.3
        b = -step_b + (r % 2) * step_b * 0.5
        while b < extent_b + step_b:
            ca = ca0 + rng.uniform(-0.06, 0.06) * length
            cb = b + rng.uniform(-0.08, 0.08) * width
            ra, rb = length * 0.5, width * 0.5
            draw.ellipse(oval(ca, cb, ra, rb), fill=vary(fringe, 0.06) + (255,))
            draw.ellipse(oval(ca - ra * 0.16, cb, ra * 0.92, rb * 0.92), fill=vary(base, 0.07) + (255,))
            for k in range(num_bars):
                back = ra * (0.32 + 0.3 * k)
                arc_box = oval(ca - back, cb, ra * 0.8, rb * 0.82)
                start, end = (-55, 55) if along_s else (35, 145)
                draw.arc(arc_box, start, end, fill=bar + (110,), width=int(2.2 * SS))
            b += step_b


def paint_back(atlas):
    img, draw, w, h = new_layer("back", SLATE)
    shingles(draw, w, h, True, 40 * SS, 34 * SS, SLATE, SLATE_PALE, SLATE_DARK, 2)
    for x in range(0, w, 2):
        s = x / w
        if s < 0.06:     # merging into the black of the hood at the nape
            draw.rectangle([x, 0, x + 2, h], fill=HOOD + (int(110 * (1.0 - s / 0.06)),))
        elif s > 0.74:   # paler blue-grey rump
            draw.rectangle([x, 0, x + 2, h], fill=SLATE_PALE + (int(90 * min(1.0, (s - 0.74) / 0.12)),))
    img = img.filter(ImageFilter.GaussianBlur(0.7 * SS))
    finish(img, "back", atlas)


def paint_wing_upper(atlas):
    img, draw, w, h = new_layer("wing_upper", SLATE)
    shingles(draw, w, h, False, 44 * SS, 40 * SS, SLATE, SLATE_PALE, SLATE_DARK, 2)
    # Dark leading edge, and the hand coverts towards the tip a little darker than the arm
    for y in range(0, int(0.14 * h), 2):
        draw.rectangle([0, y, w, y + 2], fill=SLATE_DARK + (int(200 * (1.0 - y / (0.14 * h))),))
    for x in range(int(0.55 * w), w, 2):
        draw.rectangle([x, 0, x + 2, h], fill=SLATE_DARK + (int(70 * (x / w - 0.55) / 0.45),))
    img = img.filter(ImageFilter.GaussianBlur(0.7 * SS))
    finish(img, "wing_upper", atlas)


def paint_wing_under(atlas):
    img, draw, w, h = new_layer("wing_under", (226, 220, 208))
    # Dense dark barring of the underwing coverts: rows of small, irregular chevrons
    row = 0
    for y in range(0, h, 13 * SS):
        for x in range((row % 2) * 9 * SS, w, 18 * SS):
            x1 = x + rng.uniform(-3, 3) * SS
            y1 = y + rng.uniform(-2, 2) * SS
            size = rng.uniform(0.8, 1.15)
            draw.polygon([(x1, y1), (x1 + 7 * SS * size, y1 + 4 * SS * size), (x1 + 14 * SS * size, y1),
                          (x1 + 14 * SS * size, y1 + 3 * SS * size), (x1 + 7 * SS * size, y1 + 7 * SS * size),
                          (x1, y1 + 3 * SS * size)], fill=vary(BAR, 0.15) + (150,))
        row += 1
    for y in range(0, int(0.15 * h), 2):   # buff wash along the leading edge
        draw.rectangle([0, y, w, y + 2], fill=BUFF + (int(150 * (1.0 - y / (0.15 * h))),))
    img = img.filter(ImageFilter.GaussianBlur(0.9 * SS))
    finish(img, "wing_under", atlas)


def paint_breast(atlas):
    img, draw, w, h = new_layer("breast", CREAM)
    # Greyer, more heavily marked flanks either side of the pale belly
    for y in range(0, h, 2):
        f = abs(y / h - 0.5) * 2.0
        if f > 0.6:
            draw.rectangle([0, y, w, y + 2], fill=(196, 194, 192, int(190 * (f - 0.6) / 0.4)))
    # Upper breast: plain, with small dark teardrop spots appearing further back
    for _ in range(70):
        s = rng.uniform(0.14, 0.36)
        x, y = s * w, rng.uniform(0.06, 0.94) * h
        r = (1.2 + 2.6 * (s - 0.14) / 0.22) * SS
        draw.ellipse([x - r * 1.8, y - r, x + r * 1.8, y + r], fill=BAR + (170,))
    # Belly and flanks: wavy dark bars running across the body (constant s)
    x = 0.36 * w
    while x < w:
        thick = (2.0 + 1.2 * (x / w)) * SS
        phase = rng.uniform(0, 6)
        pts = [(x + math.sin(i * 0.9 + phase) * 1.6 * SS, i / 24.0 * h) for i in range(25)]
        draw.line(pts, fill=vary(BAR, 0.1) + (180,), width=int(thick))
        x += (10 + rng.uniform(-2, 2)) * SS
    img = img.filter(ImageFilter.GaussianBlur(0.8 * SS))
    finish(img, "breast", atlas)


def paint_head(atlas):
    """Side view of the head: s = front (beak) to back (nape), x 0.312 -> 0.160 m, t = top to bottom, z 0.04 ->
    -0.10 m (see generate_falcon_model.py), so 1 m is w/0.152 across and h/0.14 down."""
    img, draw, w, h = new_layer("head", HOOD)
    sx, sy = w / 0.152, h / 0.14

    def pt(s, t):
        return (s * w, t * h)

    # White cheek patch behind the moustache stripe, and the white throat below the beak
    draw.ellipse([0.56 * w, 0.42 * h, 0.95 * w, 0.84 * h], fill=WHITE + (255,))
    draw.polygon([pt(0.02, 0.50), pt(0.40, 0.60), pt(0.40, 1.0), pt(0.0, 1.0)], fill=WHITE + (255,))
    draw.rectangle([0, 0.80 * h, 0.92 * w, h], fill=CREAM + (255,))
    # The broad black moustache stripe, dropping from the eye down across the cheek - stopping short of the throat,
    # which stays pale right across underneath
    draw.polygon([pt(0.34, 0.36), pt(0.58, 0.36), pt(0.60, 0.62), pt(0.53, 0.79), pt(0.42, 0.79), pt(0.36, 0.66)],
                 fill=HOOD + (255,))
    # Fine dark streaks on the white
    for _ in range(60):
        x, y = rng.uniform(0.6, 0.92) * w, rng.uniform(0.5, 0.82) * h
        draw.line([(x, y), (x + 1.5 * SS, y + 4 * SS)], fill=BAR + (90,), width=SS)
    # Eye, with its bare yellow eye-ring
    ex, ey = (0.312 - 0.243) * sx, (0.04 + 0.006) * sy
    for r, col in ((0.0165, YELLOW), (0.011, (30, 22, 18))):
        draw.ellipse([ex - r * sx, ey - r * sy, ex + r * sx, ey + r * sy], fill=col + (255,))
    img = img.filter(ImageFilter.GaussianBlur(0.9 * SS))
    finish(img, "head", atlas)


def paint_yellow(atlas):
    img, draw, w, h = new_layer("yellow", YELLOW)
    # Scaly skin of the legs and cere
    step = 14 * SS
    for y in range(0, h + step, step):
        for x in range((y // step) % 2 * step // 2, w + step, step):
            draw.ellipse([x - step * 0.55, y - step * 0.45, x + step * 0.55, y + step * 0.45],
                         outline=YELLOW_DARK + (130,), width=SS)
    img = img.filter(ImageFilter.GaussianBlur(0.7 * SS))
    finish(img, "yellow", atlas)


def paint_beak(atlas):
    img, draw, w, h = new_layer("beak", BEAK_GREY)
    for x in range(0, w, 2):
        s = x / w
        c = BEAK_GREY if s < 0.5 else mix(BEAK_GREY, BEAK_DARK, min(1.0, (s - 0.5) / 0.35))
        draw.rectangle([x, 0, x + 2, h], fill=c)
    draw.rectangle([0, 0.22 * h, w, 0.3 * h], fill=(255, 255, 255, 30))   # a soft highlight along the ridge
    img = img.filter(ImageFilter.GaussianBlur(2 * SS))
    finish(img, "beak", atlas)


def paint_eye(atlas):
    img, draw, w, h = new_layer("eye", (24, 16, 12))
    draw.ellipse([0.1 * w, 0.1 * h, 0.9 * w, 0.9 * h], fill=(46, 30, 20))
    draw.ellipse([0.3 * w, 0.3 * h, 0.7 * w, 0.7 * h], fill=(8, 6, 6))
    draw.ellipse([0.26 * w, 0.2 * h, 0.42 * w, 0.36 * h], fill=(255, 255, 255, 220))
    img = img.filter(ImageFilter.GaussianBlur(1.5 * SS))
    finish(img, "eye", atlas)


def paint_talon(atlas):
    img, draw, w, h = new_layer("talon", (18, 18, 20))
    for x in range(0, w, 2):
        draw.rectangle([x, 0, x + 2, h], fill=mix((60, 60, 66), (14, 14, 16), x / w))
    finish(img, "talon", atlas)



#=======================================================================================================================
# Gyrfalcon (white morph) panels
#=======================================================================================================================
def arrowheads(draw, w, h, along_s, length, width):
    """White body feathers overlapping like roof tiles (as shingles), each with a dark brown arrowhead near its tip,
    as on the back and wings of a white gyrfalcon. Tips point towards +s (along_s) or +t."""
    if along_s:
        def to_xy(a, b):
            return (a, b)
        extent_a, extent_b = w, h
    else:
        def to_xy(a, b):
            return (b, a)
        extent_a, extent_b = h, w

    step_a, step_b = length * 0.5, width * 0.78
    rows = int(extent_a / step_a) + 3
    for r in range(rows, -1, -1):
        ca0 = r * step_a - length * 0.3
        b = -step_b + (r % 2) * step_b * 0.5
        while b < extent_b + step_b:
            ca = ca0 + rng.uniform(-0.06, 0.06) * length
            cb = b + rng.uniform(-0.08, 0.08) * width
            ra, rb = length * 0.5, width * 0.5
            p0, p1 = to_xy(ca - ra, cb - rb), to_xy(ca + ra, cb + rb)
            draw.ellipse([min(p0[0], p1[0]), min(p0[1], p1[1]), max(p0[0], p1[0]), max(p0[1], p1[1])],
                         fill=vary(SNOW, 0.03) + (255,), outline=SNOW_SHADE + (255,), width=SS)
            # The arrowhead: apex towards the tip, a little way in from it, each a slightly different size
            size = rng.uniform(0.75, 1.15)
            tip, back, half = ca + ra * 0.55, ca + ra * (0.55 - 0.42 * size), rb * 0.36 * size
            notch = ca + ra * (0.55 - 0.25 * size)
            draw.polygon([to_xy(tip, cb), to_xy(back, cb - half), to_xy(notch, cb), to_xy(back, cb + half)],
                         fill=vary(GYR_MARK, 0.12) + (230,))
            b += step_b


def paint_back_gyrfalcon(atlas):
    img, draw, w, h = new_layer("back", SNOW)
    arrowheads(draw, w, h, True, 40 * SS, 34 * SS)
    img = img.filter(ImageFilter.GaussianBlur(0.7 * SS))
    finish(img, "back", atlas)


def paint_wing_upper_gyrfalcon(atlas):
    img, draw, w, h = new_layer("wing_upper", SNOW)
    arrowheads(draw, w, h, False, 44 * SS, 40 * SS)
    # The hand coverts towards the tip more heavily marked
    for x in range(int(0.6 * w), w, 2):
        draw.rectangle([x, 0, x + 2, h], fill=GYR_MARK + (int(60 * (x / w - 0.6) / 0.4),))
    img = img.filter(ImageFilter.GaussianBlur(0.7 * SS))
    finish(img, "wing_upper", atlas)


def paint_wing_under_gyrfalcon(atlas):
    img, draw, w, h = new_layer("wing_under", SNOW)
    # Only a few small, pale marks on the underwing coverts
    for _ in range(90):
        x, y = rng.uniform(0, w), rng.uniform(0.15, 1.0) * h
        r = rng.uniform(1.5, 3.0) * SS
        draw.ellipse([x - r * 1.6, y - r, x + r * 1.6, y + r], fill=GYR_MARK_PALE + (110,))
    img = img.filter(ImageFilter.GaussianBlur(0.9 * SS))
    finish(img, "wing_under", atlas)


def paint_breast_gyrfalcon(atlas):
    img, draw, w, h = new_layer("breast", SNOW)
    # Small dark teardrops, sparse on the breast and a little bolder towards the flanks and back
    for _ in range(170):
        s = rng.uniform(0.12, 0.98)
        x, y = s * w, rng.uniform(0.03, 0.97) * h
        flank = abs(y / h - 0.5) * 2.0
        r = (1.0 + 1.6 * s + 1.2 * flank) * SS
        draw.ellipse([x - r * 2.2, y - r, x + r * 2.2, y + r], fill=vary(GYR_MARK, 0.15) + (int(120 + 80 * flank),))
    img = img.filter(ImageFilter.GaussianBlur(0.8 * SS))
    finish(img, "breast", atlas)


def paint_head_gyrfalcon(atlas):
    """As paint_head, for the gyrfalcon: a white head with a finely streaked crown and nape, a dark smudge behind the
    eye and only a faint, thin moustache"""
    img, draw, w, h = new_layer("head", SNOW)
    sx, sy = w / 0.152, h / 0.14

    def pt(s, t):
        return (s * w, t * h)

    # Fine dark streaks over the crown and nape, thinning out down the cheek
    for _ in range(260):
        x, y = rng.uniform(0.0, 1.0) * w, rng.uniform(0.0, 0.7) * h
        alpha = int(170 * max(0.0, 1.0 - y / (0.7 * h)) + 40)
        draw.line([(x, y), (x + 3 * SS, y + 1.2 * SS)], fill=vary(GYR_MARK, 0.15) + (alpha,), width=int(1.5 * SS))
    # A thin, faint moustache stripe under the eye, and a dark smudge behind it
    draw.polygon([pt(0.36, 0.44), pt(0.46, 0.44), pt(0.47, 0.66), pt(0.42, 0.72), pt(0.38, 0.62)],
                 fill=GYR_MARK_PALE + (150,))
    draw.ellipse([0.52 * w, 0.30 * h, 0.72 * w, 0.44 * h], fill=GYR_MARK_PALE + (120,))
    # Eye, with its bare yellow eye-ring
    ex, ey = (0.312 - 0.243) * sx, (0.04 + 0.006) * sy
    for r, col in ((0.0165, YELLOW), (0.011, (30, 22, 18))):
        draw.ellipse([ex - r * sx, ey - r * sy, ex + r * sx, ey + r * sy], fill=col + (255,))
    img = img.filter(ImageFilter.GaussianBlur(0.9 * SS))
    finish(img, "head", atlas)

#=======================================================================================================================
atlas = Image.new("RGBA", (ATLAS_W, ATLAS_H), (0, 0, 0, 0))
# Opaque filler between the feather sprites and the plumage panels (see falcon_atlas.py)
ImageDraw.Draw(atlas).rectangle([0, 256, ATLAS_W, ATLAS_H], fill=(SNOW if GYRFALCON else SLATE) + (255,))

for kind in FEATHERS:
    for upper in (True, False):
        paint_feather(kind, upper, atlas)
if GYRFALCON:
    paint_back_gyrfalcon(atlas)
    paint_wing_upper_gyrfalcon(atlas)
    paint_wing_under_gyrfalcon(atlas)
    paint_breast_gyrfalcon(atlas)
    paint_head_gyrfalcon(atlas)
else:
    paint_back(atlas)
    paint_wing_upper(atlas)
    paint_wing_under(atlas)
    paint_breast(atlas)
    paint_head(atlas)
paint_yellow(atlas)
paint_beak(atlas)
paint_eye(atlas)
paint_talon(atlas)

atlas.save(OUT_PATH, optimize=True)
print("wrote", OUT_PATH, atlas.size)
