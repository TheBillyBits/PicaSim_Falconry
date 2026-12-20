#!/usr/bin/env python3
"""Generates the FalconryRC Crow's 3D model and its feather texture (run from the repository root):

  data/SystemData/Aeroplanes/RocrowCrow/Crow.ac            - the model
  data/SystemData/Aeroplanes/RocrowCrow/Crow-Feathers.png  - its texture atlas (1024x1024)

and switches its Aeroplane.xml to cull back faces.

A tailless flying wing shaped like a crow, glossy black on top and mid grey underneath so the pilot can tell
which way up it is - grey rather than white, so its underside isn't mistaken for a falcon's pale one. Every part is a closed shell with its faces pointing outwards, so the game can cull the faces
turned away from the camera: the top and bottom of a wing, only a centimetre or two apart, then never fight over
the same pixels (which made the pale underside flicker through the black top from a distance). The wings have a
real aerofoil section (rounded leading edge, cambered, thinning towards the tips), the body is a smooth loft from
the beak to the tail with the eyes and beak painted on, the five primary feathers fan out from each wingtip and
curl up at their ends, and the rounded tail is a fan of feathers.

The planform, the elevon hinge line and the pusher propeller are where they were (see generate_rocrow_models.py,
which still writes the Crow's Aeroplane.xml), so the physics and the control surfaces are unchanged. Built in the
physics frame - metres, X forward, Y left, Z up - and converted to AC3D axes on output. Pillow only.
"""
import math
import os
import random
import re

from PIL import Image, ImageDraw, ImageFilter

OUT_DIR = os.path.join("data", "SystemData", "Aeroplanes", "RocrowCrow")
TEXTURE = "Crow-Feathers.png"

# ======================================================================================================================
# Texture atlas layout (1024x1024; (x0, y0, x1, y1) in pixels from the top left). uv(region, s, t): s runs across the
# region from its left edge, t down from its top edge.
# ======================================================================================================================
ATLAS = 1024
REGIONS = {
    "wing_top":      (0, 0, 512, 512),       # s = root to tip, t = leading to trailing edge
    "wing_under":    (512, 0, 1024, 512),    # as wing_top, seen from below
    "body":          (0, 512, 512, 768),     # s = beak tip to tail, t = round the body from the belly, over the back
    "tail_top":      (512, 512, 768, 768),   # s = root to tip, t = across from right to left
    "tail_under":    (768, 512, 1024, 768),
    "primary_top":   (0, 768, 512, 832),     # s = base to tip, t = across
    "primary_under": (0, 832, 512, 896),
    "prop":          (512, 768, 576, 832),
}
INSET = 0.02  # lookups kept this far in from a region's edges, so mipmapping never blends in the next region


def uv(region, s, t):
    x0, y0, x1, y1 = REGIONS[region]
    s = min(max(s, INSET), 1.0 - INSET)
    t = min(max(t, INSET), 1.0 - INSET)
    # PicaSim flips V when it loads a model, so AC3D's v runs up from the bottom of the image
    return (x0 + s * (x1 - x0)) / ATLAS, 1.0 - (y0 + t * (y1 - y0)) / ATLAS


# ======================================================================================================================
# Vector helpers
# ======================================================================================================================
def add(a, b):
    return (a[0] + b[0], a[1] + b[1], a[2] + b[2])


def sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def mul(a, s):
    return (a[0] * s, a[1] * s, a[2] * s)


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def length(a):
    return math.sqrt(dot(a, a))


def lerp(a, b, t):
    return a + (b - a) * t


def ac(p):
    return (-p[1], p[2], -p[0])


# ======================================================================================================================
# Model
# ======================================================================================================================
class Obj:
    def __init__(self, name, crease=55.0):
        self.name = name
        self.crease = crease
        self.verts = []
        self.faces = []

    def v(self, p):
        self.verts.append(p)
        return len(self.verts) - 1

    def face(self, idx, uvs, outward):
        """Adds a polygon, its winding flipped if need be so its normal points along outward. PicaSim takes a face's
        normal from its first three vertices (and drops the face if they are in a line), so the vertices are also
        rotated until those three make a proper triangle."""
        idx, uvs = list(idx), list(uvs)
        for r in range(len(idx)):
            i3 = idx[r:] + idx[:r]
            a, b, c = (self.verts[i] for i in i3[:3])
            n = cross(sub(b, a), sub(c, a))
            if length(n) > 1e-12:
                idx, uvs = i3, uvs[r:] + uvs[:r]
                break
        else:
            return  # degenerate
        a, b, c = (self.verts[i] for i in idx[:3])
        if dot(cross(sub(b, a), sub(c, a)), outward) < 0.0:
            idx, uvs = idx[::-1], uvs[::-1]
            # the reversed order's first three must not be in a line either
            for r in range(len(idx)):
                i3 = idx[r:] + idx[:r]
                a, b, c = (self.verts[i] for i in i3[:3])
                if length(cross(sub(b, a), sub(c, a))) > 1e-12:
                    idx, uvs = i3, uvs[r:] + uvs[:r]
                    break
        self.faces.append((idx, uvs))

    def lines(self):
        out = ["OBJECT poly", 'name "%s"' % self.name, "crease %.6f" % self.crease, 'texture "%s"' % TEXTURE,
               "texrep 1 1", "numvert %d" % len(self.verts)]
        out += ["%.6f %.6f %.6f" % ac(p) for p in self.verts]
        out.append("numsurf %d" % len(self.faces))
        for idx, uvs in self.faces:
            out += ["SURF 0x10", "mat 0", "refs %d" % len(idx)]
            out += ["%d %.6f %.6f" % (i, u, v) for i, (u, v) in zip(idx, uvs)]
        out.append("kids 0")
        return out


def write_ac(objs, path):
    out = ["AC3Db", 'MATERIAL "plumage" rgb 1 1 1  amb 0.3 0.3 0.3  emis 0 0 0  spec 0.1 0.1 0.1  shi 32  trans 0',
           "OBJECT world", "kids %d" % len(objs)]
    for o in objs:
        out += o.lines()
    with open(path, "w", newline="\n") as f:
        f.write("\n".join(out) + "\n")
    print("wrote", path, {o.name: (len(o.verts), len(o.faces)) for o in objs})


# ----------------------------------------------------------------------------------------------------------------------
# The wing planform (as the original Crow, see generate_rocrow_models.py), as functions of the span y (left wing)
# ----------------------------------------------------------------------------------------------------------------------
LE_PTS = [(0.10, 0.03), (0.075, 0.20), (0.01, 0.40), (-0.05, 0.55)]
TE_PTS = [(-0.22, 0.03), (-0.24, 0.25), (-0.235, 0.40), (-0.20, 0.53)]
ELEVON_HINGE = ((-0.15, 0.10), (-0.13, 0.52))     # root, tip (x, y)
ELEVON_Y = (0.10, 0.52)
FINGER_TIPS = [(-0.02, 0.63), (-0.09, 0.645), (-0.16, 0.64), (-0.23, 0.62), (-0.29, 0.585)]
Y_TIP = 0.535
WING_YS = [0.0, 0.03, 0.06, 0.10, 0.15, 0.20, 0.25, 0.30, 0.35, 0.40, 0.45, 0.49, 0.52, Y_TIP]


def spline_x(pts, y):
    """Catmull-Rom through the (x, y) points, as x(y); straight on beyond the ends"""
    ys = [p[1] for p in pts]
    if y <= ys[0]:
        (x0, y0), (x1, y1) = pts[0], pts[1]
        return x0 + (x1 - x0) * (y - y0) / (y1 - y0)
    if y >= ys[-1]:
        (x0, y0), (x1, y1) = pts[-2], pts[-1]
        return x1 + (x1 - x0) * (y - y1) / (y1 - y0)
    i = max(k for k in range(len(pts) - 1) if ys[k] <= y)
    p0 = pts[i - 1][0] if i > 0 else 2 * pts[i][0] - pts[i + 1][0]
    p1, p2 = pts[i][0], pts[i + 1][0]
    p3 = pts[i + 2][0] if i + 2 < len(pts) else 2 * pts[i + 1][0] - pts[i][0]
    u = (y - ys[i]) / (ys[i + 1] - ys[i])
    return 0.5 * (2 * p1 + (-p0 + p2) * u + (2 * p0 - 5 * p1 + 4 * p2 - p3) * u * u + (-p0 + 3 * p1 - 3 * p2 + p3) * u ** 3)


def le_x(y):
    return spline_x(LE_PTS, y)


def te_x(y):
    return spline_x(TE_PTS, y)


def hinge_x(y):
    (x0, y0), (x1, y1) = ELEVON_HINGE
    return x0 + (x1 - x0) * (y - y0) / (y1 - y0)


def hinge_f(y):
    """The elevon hinge line (carried on straight across the whole span) as a fraction of the chord"""
    return (le_x(y) - hinge_x(y)) / (le_x(y) - te_x(y))


def half_thickness(f):
    """NACA 4-digit thickness form (closed trailing edge), per unit thickness ratio and chord"""
    return 5.0 * (0.2969 * math.sqrt(f) - 0.1260 * f - 0.3516 * f ** 2 + 0.2843 * f ** 3 - 0.1036 * f ** 4)


def wing_point(y, f, top):
    """A point on the wing surface at span y, chord fraction f (0 = leading edge)"""
    le, te = le_x(y), te_x(y)
    chord = le - te
    span = min(abs(y) / Y_TIP, 1.0)
    ratio = lerp(0.10, 0.06, span)               # thickness/chord: thick at the root, thinner at the tips
    camber = 0.025 * chord * 4.0 * f * (1.0 - f)
    h = ratio * chord * half_thickness(f) + 0.0006 * f   # a millimetre or so left at the trailing edge
    return (le - f * chord, y, camber + (h if top else -h))


def wing_samples(n, dense_front):
    if dense_front:
        return [1.0 - math.cos(0.5 * math.pi * k / n) for k in range(n + 1)]   # bunched up at the leading edge
    return [k / n for k in range(n + 1)]


def wing_shell(o, side, ys, fa, fb, n, caps):
    """One closed piece of a wing between span stations ys, over the chord from fa(y) to fb(y) (functions of y).
    side is +1 for the left wing, -1 for the right. caps: which ends get an end face ("root", "tip")."""
    dense = fa(ys[0]) == 0.0
    g = wing_samples(n, dense)
    rows_t, rows_b = [], []
    for y in ys:
        a, b = fa(y), fb(y)
        fs = [a + (b - a) * gk for gk in g]
        top, bot = [], []
        for k, f in enumerate(fs):
            pt = wing_point(y, f, True)
            pt = (pt[0], side * pt[1], pt[2])
            if f == 0.0:
                vi = o.v(pt)
                top.append((vi, f))
                bot.append((vi, f))          # the leading edge is shared, so it shades round smoothly
                continue
            pb = wing_point(y, f, False)
            pb = (pb[0], side * pb[1], pb[2])
            top.append((o.v(pt), f))
            bot.append((o.v(pb), f))
        rows_t.append(top)
        rows_b.append(bot)

    def suv(region, y, f):
        return uv(region, abs(y) / Y_TIP, f)

    for i in range(len(ys) - 1):
        y0, y1 = ys[i], ys[i + 1]
        for k in range(n):
            for rows, region, out in ((rows_t, "wing_top", (0, 0, 1)), (rows_b, "wing_under", (0, 0, -1))):
                q = [rows[i][k], rows[i + 1][k], rows[i + 1][k + 1], rows[i][k + 1]]
                yy = [y0, y1, y1, y0]
                idx = [p[0] for p in q]
                o.face(idx, [suv(region, yy[j], q[j][1]) for j in range(4)], out)
        # the aft face (trailing edge, or the hinge line), and the front face if this piece starts at the hinge
        aft = [rows_t[i][n][0], rows_t[i + 1][n][0], rows_b[i + 1][n][0], rows_b[i][n][0]]
        o.face(aft, [suv("wing_top", y0, 0.98)] * 4, (-1, 0, 0))
        if not dense:
            front = [rows_t[i][0][0], rows_t[i + 1][0][0], rows_b[i + 1][0][0], rows_b[i][0][0]]
            o.face(front, [suv("wing_top", y0, 0.98)] * 4, (1, 0, 0))
    for end, j, out in (("root", 0, (0, -side, 0)), ("tip", len(ys) - 1, (0, side, 0))):
        if end not in caps:
            continue
        # round the section: along the top, then back along the bottom (whose leading edge, if any, is the top's)
        bottom = rows_b[j][1:] if dense else rows_b[j]
        ring = [p[0] for p in rows_t[j]] + [p[0] for p in reversed(bottom)]
        o.face(ring, [uv("wing_top", 0.5, 0.5)] * len(ring), out)


def feather(o, base_l, base_r, tip, region_top, region_under, curl, thick0):
    """A primary feather from its base (left and right corners, inside the wingtip) to its tip: a thin closed shell,
    tapering, with a raised shaft along the middle and a rounded end, curling up by curl at the tip"""
    base = mul(add(base_l, base_r), 0.5)
    along = sub(tip, base)
    half_w = 0.5 * length(sub(base_r, base_l))
    across = mul(sub(base_l, base_r), 0.5 / half_w)
    m = 8
    rows = []
    for j in range(m + 1):
        s = j / m
        c = add(base, mul(along, s))
        c = (c[0], c[1], c[2] + curl * s * s)
        w = half_w * (1.0 - 0.15 * s)
        if s > 0.7:
            w *= math.sqrt(max(1.0 - ((s - 0.7) / 0.3) ** 2, 0.0))
        th = lerp(thick0, 0.4 * thick0, s)
        if j == m:
            rows.append([o.v(c)])
            continue
        l, r = add(c, mul(across, w)), sub(c, mul(across, w))
        rows.append([o.v((l[0], l[1], l[2] + 0.5 * th)), o.v((c[0], c[1], c[2] + 0.5 * th + 0.0008)),
                     o.v((r[0], r[1], r[2] + 0.5 * th)),
                     o.v((r[0], r[1], r[2] - 0.5 * th)), o.v((l[0], l[1], l[2] - 0.5 * th))])
    for j in range(m):
        s0, s1 = j / m, (j + 1) / m
        a, b = rows[j], rows[j + 1]
        tip_row = len(b) == 1
        # top: left-centre and centre-right strips; bottom; and the two edges
        for (ka, kb, ta, tb, region, out) in ((0, 1, 0.0, 0.5, region_top, (0, 0, 1)), (1, 2, 0.5, 1.0, region_top, (0, 0, 1)),
                                               (3, 4, 1.0, 0.0, region_under, (0, 0, -1))):
            if tip_row:
                o.face([a[ka], a[kb], b[0]], [uv(region, s0, ta), uv(region, s0, tb), uv(region, s1, 0.5)], out)
            else:
                o.face([a[ka], a[kb], b[kb], b[ka]], [uv(region, s0, ta), uv(region, s0, tb), uv(region, s1, tb), uv(region, s1, ta)], out)
        for (ka, kb, out) in ((0, 4, across), (2, 3, mul(across, -1))):
            if tip_row:
                o.face([a[ka], a[kb], b[0]], [uv(region_top, s0, 0.5)] * 3, out)
            else:
                o.face([a[ka], a[kb], b[kb], b[ka]], [uv(region_top, s0, 0.5)] * 4, out)
    # the base, tucked inside the wingtip
    o.face(rows[0], [uv(region_top, 0.0, 0.5)] * 5, mul(along, -1))


def build_wing(side):
    o = Obj("WingLeft" if side > 0 else "WingRight")
    zero = lambda y: 0.0
    one = lambda y: 1.0
    # The fixed wing: from the leading edge back to the hinge line, root to tip
    wing_shell(o, side, WING_YS, zero, hinge_f, 10, ("root", "tip"))
    # ... and behind the hinge line, inboard and outboard of the elevon
    inner = [y for y in WING_YS if y <= ELEVON_Y[0]]
    outer = [y for y in WING_YS if y >= ELEVON_Y[1]]
    wing_shell(o, side, inner, hinge_f, one, 4, ("root", "tip"))
    wing_shell(o, side, outer, hinge_f, one, 4, ("root", "tip"))
    # The five primaries fanning out from the tip, curling up at their ends
    le, te = le_x(Y_TIP), te_x(Y_TIP)
    for i, (tx, ty) in enumerate(FINGER_TIPS):
        f0, f1 = (i + 0.02) / 5.0, (i + 0.98) / 5.0
        bl = (lerp(le, te, f0), side * (Y_TIP - 0.02), 0.0)
        br = (lerp(le, te, f1), side * (Y_TIP - 0.02), 0.0)
        if side < 0:
            bl, br = br, bl
        feather(o, bl, br, (tx, side * ty, 0.004), "primary_top", "primary_under", 0.014 + 0.004 * (i % 2), 0.0035)
    return o


def build_elevon(side):
    o = Obj("ElevonLeft" if side > 0 else "ElevonRight")
    ys = [y for y in WING_YS if ELEVON_Y[0] <= y <= ELEVON_Y[1]]
    wing_shell(o, side, ys, hinge_f, lambda y: 1.0, 4, ("root", "tip"))
    return o


# ----------------------------------------------------------------------------------------------------------------------
# Body: a smooth loft from the beak to the tail, elliptical sections (x, half-width, half-height, centre z)
# ----------------------------------------------------------------------------------------------------------------------
X_BEAK, X_TAIL = 0.345, -0.185
BODY = [
    (X_BEAK, 0.0, 0.0, -0.004),
    (0.335, 0.004, 0.004, -0.003), (0.32, 0.008, 0.009, -0.001), (0.305, 0.012, 0.014, 0.001), (0.29, 0.017, 0.020, 0.004),
    (0.275, 0.025, 0.028, 0.007), (0.258, 0.031, 0.034, 0.009), (0.24, 0.032, 0.035, 0.008), (0.222, 0.029, 0.032, 0.005),
    (0.20, 0.027, 0.030, 0.002), (0.175, 0.033, 0.036, 0.0), (0.14, 0.044, 0.045, -0.001), (0.10, 0.053, 0.052, -0.002),
    (0.05, 0.059, 0.056, -0.003), (0.0, 0.060, 0.055, -0.004), (-0.05, 0.055, 0.049, -0.004), (-0.10, 0.043, 0.039, -0.003),
    (-0.14, 0.028, 0.026, -0.002), (-0.165, 0.016, 0.015, -0.002), (-0.18, 0.007, 0.007, -0.002), (X_TAIL, 0.0, 0.0, -0.002)]
BODY_SEG = 18


def body_s(x):
    return (X_BEAK - x) / (X_BEAK - X_TAIL)


def build_body():
    o = Obj("Body", 60.0)
    rings = []
    for x, ry, rz, z0 in BODY:
        if ry == 0.0:
            rings.append([(o.v((x, 0.0, z0)), None)] * BODY_SEG)
            continue
        ring = []
        for k in range(BODY_SEG):
            phi = 2.0 * math.pi * k / BODY_SEG          # 0 = over the back, pi = under the belly
            ring.append((o.v((x, ry * math.sin(phi), z0 + rz * math.cos(phi))), phi))
        rings.append(ring)

    def t_of(phi):
        return ((phi + math.pi) % (2.0 * math.pi)) / (2.0 * math.pi)    # 0/1 under the belly, 0.5 over the back

    for i in range(len(BODY) - 1):
        xa, xb = BODY[i][0], BODY[i + 1][0]
        ca = (xa, 0.0, BODY[i][3])
        cb = (xb, 0.0, BODY[i + 1][3])
        for k in range(BODY_SEG):
            k2 = (k + 1) % BODY_SEG
            phis = [2.0 * math.pi * k / BODY_SEG, 2.0 * math.pi * (k + 1) / BODY_SEG]
            ts = [t_of(p) for p in phis]
            if ts[1] < ts[0]:
                ts[1] += 1.0                                  # across the seam under the belly
            mid_phi = 0.5 * (phis[0] + phis[1])
            out = (0.0, math.sin(mid_phi), math.cos(mid_phi))
            a, b = rings[i][k][0], rings[i][k2][0]
            c, d = rings[i + 1][k2][0], rings[i + 1][k][0]
            ua, ub = body_s(xa), body_s(xb)
            if a == b:          # the beak tip
                o.face([a, c, d], [uv("body", ua, 0.5 * (ts[0] + ts[1])), uv("body", ub, ts[1]), uv("body", ub, ts[0])], out)
            elif c == d:        # the tail end
                o.face([a, b, c], [uv("body", ua, ts[0]), uv("body", ua, ts[1]), uv("body", ub, 0.5 * (ts[0] + ts[1]))], out)
            else:
                o.face([a, b, c, d], [uv("body", ua, ts[0]), uv("body", ua, ts[1]), uv("body", ub, ts[1]), uv("body", ub, ts[0])], out)
    return o


TAIL_ROOT_X = -0.14
TAIL_HALF = [(-0.14, 0.03), (-0.22, 0.058), (-0.30, 0.086), (-0.37, 0.110), (-0.41, 0.121), (-0.44, 0.116),
             (-0.462, 0.088), (-0.474, 0.048), (-0.478, 0.0)]


def build_tail(o):
    """The rounded tail: a thin closed fan, a little under the wing's plane, tapering in thickness towards its end"""
    outline = TAIL_HALF + [(x, -y) for x, y in reversed(TAIL_HALF[:-1])]
    length_x = TAIL_ROOT_X - TAIL_HALF[-1][0]

    def zt(x, y):
        s = (TAIL_ROOT_X - x) / length_x
        return -0.002 + 0.002 * (1.0 - s) - 0.002 * (abs(y) / 0.12) ** 2

    def thick(x):
        return lerp(0.007, 0.003, (TAIL_ROOT_X - x) / length_x)

    def tuv(region, x, y):
        return uv(region, (TAIL_ROOT_X - x) / length_x, 0.5 - y / 0.26)

    centre = (-0.33, 0.0)
    ct = o.v((centre[0], centre[1], zt(*centre)))
    cb = o.v((centre[0], centre[1], zt(*centre) - thick(centre[0])))
    tops = [o.v((x, y, zt(x, y))) for x, y in outline]
    bots = [o.v((x, y, zt(x, y) - thick(x))) for x, y in outline]
    n = len(outline)
    for k in range(n):
        k2 = (k + 1) % n
        (xa, ya), (xb, yb) = outline[k], outline[k2]
        o.face([ct, tops[k], tops[k2]], [tuv("tail_top", *centre), tuv("tail_top", xa, ya), tuv("tail_top", xb, yb)], (0, 0, 1))
        o.face([cb, bots[k], bots[k2]], [tuv("tail_under", *centre), tuv("tail_under", xa, ya), tuv("tail_under", xb, yb)], (0, 0, -1))
        out = (0.5 * (xa + xb) - centre[0], 0.5 * (ya + yb), 0.0)
        o.face([tops[k], tops[k2], bots[k2], bots[k]], [tuv("tail_top", xa, ya)] * 4, out)


def build_propeller():
    """The pusher propeller just behind the wing: a small hub and two twisted blades, in the plane x = PROP_X"""
    o = Obj("Propeller", 50.0)
    x0 = -0.125
    pitch = 0.11
    for sgn in (1.0, -1.0):
        rows = []
        rs = [0.008, 0.025, 0.045, 0.065, 0.085]
        for r in rs:
            chord = lerp(0.018, 0.011, (r - rs[0]) / (rs[-1] - rs[0]))
            beta = math.atan2(pitch, 2.0 * math.pi * r)          # blade angle: steeper near the hub
            th = 0.0018
            # blade along +/-Y; its chord in the X-Z plane, turned by beta from the disc's plane
            ca, sa = math.cos(beta), math.sin(beta)
            pts = []
            for (u, w) in ((-0.5 * chord, 0.5 * th), (0.5 * chord, 0.5 * th), (0.5 * chord, -0.5 * th), (-0.5 * chord, -0.5 * th)):
                # u along the chord (in the disc plane, i.e. along Z when untwisted), w through the blade (along X)
                z = u * ca - w * sa
                xx = x0 + u * sa + w * ca
                pts.append(o.v((xx, sgn * r, z)))
            rows.append(pts)
        for j in range(len(rows) - 1):
            a, b = rows[j], rows[j + 1]
            for k in range(4):
                k2 = (k + 1) % 4
                ctr = mul(add(o.verts[a[k]], o.verts[a[k2]]), 0.5)
                out = sub(ctr, (o.verts[a[0]][0] * 0.5 + o.verts[a[2]][0] * 0.5, sgn * rs[j], 0.0))
                out = (out[0], 0.0, out[2])
                o.face([a[k], a[k2], b[k2], b[k]], [uv("prop", 0.5, 0.5)] * 4, out)
        o.face(rows[-1], [uv("prop", 0.5, 0.5)] * 4, (0, sgn, 0))
    # hub
    seg = 10
    ring_f, ring_b = [], []
    for k in range(seg):
        a = 2.0 * math.pi * k / seg
        ring_f.append(o.v((x0 + 0.012, 0.009 * math.sin(a), 0.009 * math.cos(a))))
        ring_b.append(o.v((x0 - 0.012, 0.007 * math.sin(a), 0.007 * math.cos(a))))
    for k in range(seg):
        k2 = (k + 1) % seg
        a = 2.0 * math.pi * (k + 0.5) / seg
        o.face([ring_f[k], ring_f[k2], ring_b[k2], ring_b[k]], [uv("prop", 0.5, 0.5)] * 4, (0, math.sin(a), math.cos(a)))
    o.face(ring_b, [uv("prop", 0.5, 0.5)] * seg, (-1, 0, 0))
    o.face(ring_f, [uv("prop", 0.5, 0.5)] * seg, (1, 0, 0))
    return o


def build_model():
    body = build_body()
    build_tail(body)
    return [body, build_wing(1.0), build_wing(-1.0), build_elevon(1.0), build_elevon(-1.0), build_propeller()]


# ======================================================================================================================
# Texture: painted at twice the size and scaled down, so every edge is smooth. Kept low in contrast within each
# region - the detail is there close up, but nothing fine and bright to shimmer from a distance.
# ======================================================================================================================
SS = 2
BLACK = (20, 20, 25)
EDGE_DARK = (9, 9, 12)
SHEEN = (44, 47, 60)
# The underside: the light greys it was first painted in, scaled down to a mid grey (see under())
UNDER_SCALE = 0.6


def under(c):
    return tuple(int(round(v * UNDER_SCALE)) for v in c)


PALE = under((234, 236, 240))
PALE_EDGE = under((206, 209, 215))
PALE_LIGHT = under((248, 248, 250))


def jitter(c, rnd, amount):
    d = rnd.randint(-amount, amount)
    return tuple(min(max(v + d, 0), 255) for v in c)


class Painter:
    """Paints one region at a time on a canvas of its own (begin ... end), so nothing drawn over its edges can spill
    into the next region of the atlas"""
    def __init__(self):
        self.atlas = Image.new("RGB", (ATLAS * SS, ATLAS * SS), (90, 92, 98))
        self.region = None

    def begin(self, region, colour):
        x0, y0, x1, y1 = REGIONS[region]
        self.region = region
        self.origin = (x0 * SS, y0 * SS)
        self.img = Image.new("RGB", ((x1 - x0) * SS, (y1 - y0) * SS), colour)
        self.draw = ImageDraw.Draw(self.img)

    def end(self):
        self.atlas.paste(self.img, self.origin)
        self.region = None

    def box(self, region):
        assert region == self.region
        return 0, 0, self.img.size[0], self.img.size[1]


def feather_poly(p, base, tip, half_w, round_frac=0.35, n=10):
    """An elongated feather from base to tip (pixel points), straight sides and a rounded tip"""
    bx, by = base
    tx, ty = tip
    dx, dy = tx - bx, ty - by
    ln = math.hypot(dx, dy)
    ux, uy = dx / ln, dy / ln
    nx, ny = -uy, ux
    r = min(half_w, ln * round_frac)
    cx, cy = tx - ux * r, ty - uy * r
    pts = [(bx + nx * half_w * 0.8, by + ny * half_w * 0.8), (cx + nx * half_w, cy + ny * half_w)]
    for k in range(1, n):
        a = math.pi * k / n
        ca, sa = math.cos(a), math.sin(a)
        pts.append((cx + (nx * ca + ux * sa) * half_w, cy + (ny * ca + uy * sa) * half_w))
    pts += [(cx - nx * half_w, cy - ny * half_w), (bx - nx * half_w * 0.8, by - ny * half_w * 0.8)]
    return pts


def paint_flight_feathers(P, region, rnd, fill, edge, shaft, t_start, count, slant_tip):
    """The secondaries and primaries along the trailing part of the wing: long feathers lying chordwise, leaning
    out towards the tip the further out they are"""
    x0, y0, x1, y1 = P.box(region)
    w, h = x1 - x0, y1 - y0
    fw = w / count
    for i in range(count, -1, -1):        # outer ones first, so each lies over the next one out
        s = (i + 0.5) / count
        lean = slant_tip * s ** 2
        base = (x0 + s * w - lean * 0.2 * h, y0 + t_start * h)
        tip = (x0 + s * w + lean * h * 0.6, y1 + 0.02 * h)
        poly = feather_poly(P, base, tip, fw * 0.62)
        P.draw.polygon(poly, fill=jitter(fill, rnd, 4), outline=edge)
        P.draw.line([base, ((base[0] + tip[0]) / 2, (base[1] + tip[1]) / 2)], fill=shaft, width=SS)


def paint_scallops(P, region, rnd, fill, edge, t0, t1, size, s0=0.0, s1=1.0, highlight=None):
    """Rows of small overlapping rounded feathers (coverts), each row half over the one behind it, drawn from the
    back forwards so the front rows lie on top"""
    x0, y0, x1, y1 = P.box(region)
    w, h = x1 - x0, y1 - y0
    sz = size * SS
    rows = int((t1 - t0) * h / (sz * 0.55)) + 1
    for r in range(rows, -1, -1):
        ty = y0 + t0 * h + r * sz * 0.55
        off = (r % 2) * 0.5 * sz
        x = x0 + s0 * w - sz + off
        while x < x0 + s1 * w + sz:
            c = jitter(fill, rnd, 3)
            P.draw.ellipse([x, ty - sz * 0.35, x + sz, ty + sz * 0.6], fill=c, outline=edge)
            if highlight:
                P.draw.arc([x + sz * 0.1, ty - sz * 0.25, x + sz * 0.9, ty + sz * 0.55], 25, 155, fill=highlight, width=SS)
            x += sz * 0.92


def paint_texture(path):
    rnd = random.Random(7)
    P = Painter()

    # --- Upper wing: flight feathers behind, greater coverts over their bases, lesser coverts along the front
    P.begin("wing_top", BLACK)
    paint_flight_feathers(P, "wing_top", rnd, (25, 25, 31), EDGE_DARK, (50, 52, 62), 0.40, 16, 0.5)
    paint_scallops(P, "wing_top", rnd, (23, 23, 29), EDGE_DARK, 0.30, 0.46, 30, highlight=SHEEN)
    paint_scallops(P, "wing_top", rnd, (21, 21, 26), EDGE_DARK, 0.02, 0.30, 16, highlight=(34, 36, 46))
    # a soft blue-purple sheen along the coverts, as on a crow's back
    x0, y0, x1, y1 = P.box("wing_top")
    sheen = Image.new("L", (x1 - x0, y1 - y0), 0)
    ImageDraw.Draw(sheen).ellipse([-(x1 - x0) * 0.2, -(y1 - y0) * 0.3, (x1 - x0) * 0.9, (y1 - y0) * 0.55], fill=60)
    sheen = sheen.filter(ImageFilter.GaussianBlur(60 * SS))
    P.img.paste(Image.new("RGB", sheen.size, (60, 66, 96)), (x0, y0), sheen)
    P.end()

    # --- Under wing: grey, the flight feathers a little greyer than the coverts
    P.begin("wing_under", PALE)
    paint_flight_feathers(P, "wing_under", rnd, under((222, 225, 231)), PALE_EDGE, PALE_LIGHT, 0.42, 16, 0.5)
    paint_scallops(P, "wing_under", rnd, under((236, 238, 242)), PALE_EDGE, 0.30, 0.47, 30)
    paint_scallops(P, "wing_under", rnd, under((238, 240, 243)), under((214, 217, 222)), 0.02, 0.30, 16)
    P.end()

    # --- Body: black over the back and the whole head, grey under the belly; the beak and eyes
    P.begin("body", PALE)
    x0, y0, x1, y1 = P.box("body")
    w, h = x1 - x0, y1 - y0
    s_head = body_s(0.205)
    s_beak = body_s(0.29)
    # grey belly feathers
    paint_scallops(P, "body", rnd, under((236, 238, 242)), under((212, 215, 221)), 0.0, 1.0, 14, s0=s_head)
    # the black upperparts: a band over the back down each flank to a ragged, feathery edge (wandering at random,
    # separately on each side), full height over the head
    mask = Image.new("L", (w, h), 0)
    md = ImageDraw.Draw(mask)
    edges = [0.24, 0.24]
    for i in range(0, w, 2 * SS):
        s = i / w
        for e in range(2):
            edges[e] = min(max(edges[e] + rnd.uniform(-0.012, 0.012), 0.21), 0.27)
        if s < s_head + 0.03:
            lo, hi = 0.0, 1.0
        else:
            lo, hi = 0.5 - edges[0], 0.5 + edges[1]
        md.rectangle([i, lo * h, i + 2 * SS, hi * h], fill=255)
    mask = mask.filter(ImageFilter.GaussianBlur(2.5 * SS))
    black = Painter()
    black.begin("body", BLACK)
    paint_scallops(black, "body", rnd, (22, 22, 27), EDGE_DARK, 0.0, 1.0, 12, highlight=(36, 38, 50))
    P.img.paste(black.img, (x0, y0), mask)
    # the beak: dark slate, lighter along the ridge, the gape along each side
    bx1 = x0 + s_beak * w
    P.draw.rectangle([x0, y0, bx1, y1], fill=(46, 46, 52))
    for k in range(int(h)):
        t = k / h
        ridge = math.exp(-((t - 0.5) / 0.12) ** 2)
        c = tuple(int(46 + 30 * ridge) for _ in range(3))
        P.draw.line([(x0, y0 + k), (bx1, y0 + k)], fill=(c[0], c[1], c[2] + 4))
    for tg in (0.25, 0.75):
        P.draw.line([(x0, y0 + tg * h), (bx1 + 4 * SS, y0 + tg * h)], fill=(18, 18, 20), width=2 * SS)
    # bristles over the base of the beak
    for k in range(60):
        t = 0.5 + rnd.uniform(-0.2, 0.2)
        xs = bx1 + rnd.uniform(-2, 6) * SS
        P.draw.line([(xs, y0 + t * h), (xs - rnd.uniform(5, 10) * SS, y0 + (t + rnd.uniform(-0.02, 0.02)) * h)],
                    fill=(28, 28, 33), width=SS)
    # the eyes, one each side of the head
    s_eye = body_s(0.262)
    for t_eye in (0.5 - 0.205, 0.5 + 0.205):
        ex, ey = x0 + s_eye * w, y0 + t_eye * h
        rx, ry = 5.5 * SS, 6.5 * SS
        P.draw.ellipse([ex - rx - SS, ey - ry - SS, ex + rx + SS, ey + ry + SS], fill=(52, 54, 60))
        P.draw.ellipse([ex - rx, ey - ry, ex + rx, ey + ry], fill=(46, 30, 20))
        P.draw.ellipse([ex - rx * 0.55, ey - ry * 0.55, ex + rx * 0.55, ey + ry * 0.55], fill=(6, 6, 8))
        P.draw.ellipse([ex - rx * 0.1 + 1.5 * SS, ey - ry * 0.55, ex + rx * 0.35 + 1.5 * SS, ey - ry * 0.1], fill=(225, 228, 235))
    P.end()

    # --- Tail: a fan of long feathers spreading from the root
    for region, base_c, fill, edge, shaft in (("tail_top", BLACK, (24, 24, 30), EDGE_DARK, (48, 50, 60)),
                                              ("tail_under", PALE, under((226, 229, 234)), PALE_EDGE, PALE_LIGHT)):
        P.begin(region, base_c)
        x0, y0, x1, y1 = P.box(region)
        w, h = x1 - x0, y1 - y0
        n = 12
        order = sorted(range(n), key=lambda i: -abs(i - (n - 1) / 2))   # outer ones first: the middle pair on top
        for i in order:
            a = (i - (n - 1) / 2) / ((n - 1) / 2)          # -1 .. 1 across
            base = (x0 + 0.02 * w, y0 + (0.5 + 0.08 * a) * h)
            tip = (x0 + (1.02 - 0.12 * a * a) * w, y0 + (0.5 + 0.47 * a) * h)
            poly = feather_poly(P, base, tip, h * 0.07)
            P.draw.polygon(poly, fill=jitter(fill, rnd, 4), outline=edge)
            P.draw.line([base, ((base[0] * 0.3 + tip[0] * 0.7), (base[1] * 0.3 + tip[1] * 0.7))], fill=shaft, width=SS)
        P.end()

    # --- Primary feathers: the shaft along the middle, the vane edged darker
    for region, fill, edge, shaft in (("primary_top", (24, 24, 30), EDGE_DARK, (54, 56, 66)),
                                      ("primary_under", under((196, 199, 206)), under((166, 169, 177)), under((236, 237, 240)))):
        P.begin(region, fill)
        x0, y0, x1, y1 = P.box(region)
        P.draw.rectangle([x0, y0, x1, y0 + 4 * SS], fill=edge)
        P.draw.rectangle([x0, y1 - 4 * SS, x1, y1], fill=edge)
        for k in range(0, x1 - x0, 7 * SS):    # faint barbs, slanting out from the shaft
            xx = x0 + k
            P.draw.line([(xx, (y0 + y1) / 2), (xx + 10 * SS, y0 + 4 * SS)], fill=jitter(fill, rnd, 5), width=SS)
            P.draw.line([(xx, (y0 + y1) / 2), (xx + 10 * SS, y1 - 4 * SS)], fill=jitter(fill, rnd, 5), width=SS)
        P.draw.line([(x0, (y0 + y1) / 2), (x1, (y0 + y1) / 2)], fill=shaft, width=2 * SS)
        P.end()

    P.begin("prop", (38, 38, 42))
    P.end()

    img = P.atlas.resize((ATLAS, ATLAS), Image.LANCZOS)
    img.save(path, optimize=True)
    print("wrote", path)


def set_cull_back_faces(xml_path):
    with open(xml_path, encoding="utf8") as f:
        xml = f.read()
    xml = re.sub(r'(model3DS="SystemData/Aeroplanes/RocrowCrow/Crow\.ac"\s+modelScale="[^"]*"\s+)cullBackFace="[^"]*"',
                 r'\1cullBackFace="true"', xml)
    with open(xml_path, "w", encoding="utf8", newline="\n") as f:
        f.write(xml)
    print("updated", xml_path)


if __name__ == "__main__":
    write_ac(build_model(), os.path.join(OUT_DIR, "Crow.ac"))
    paint_texture(os.path.join(OUT_DIR, TEXTURE))
    set_cull_back_faces(os.path.join(OUT_DIR, "Aeroplane.xml"))
