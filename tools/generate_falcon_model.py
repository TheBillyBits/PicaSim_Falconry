#!/usr/bin/env python3
"""
Generates data/SystemData/Aeroplanes/Falcon/Falcon.ac: an adult peregrine falcon, textured from the atlas painted by
generate_falcon_texture_image.py (layout in falcon_atlas.py):
  - a smooth body and head, with a hooked beak, bulging eyes and their bare yellow eye-rings
  - each wing in three animated parts - arm, hand and primaries - with the flight feathers (12 secondaries, 10
    primaries) and the 12 tail feathers modelled as individual feathers: an upper and an under layer each, cut out by
    the texture's alpha
  - yellow legs and feet with black talons, tucked up under the body in flight

Built in the physics frame (X forward, Y left, Z up), in metres, and converted to AC3D axes (x right, y up, z back) on
output. PicaSim scales the whole model to match the size of the aeroplane it hunts, so only the proportions matter.

Objects - their names and hinges are what the ControlSurface entries in Falcon/Aeroplane.xml animate:
  Body                         - body, head, beak, eyes and tail
  Legs                         - both legs, hinged at the hips (HIP)
  WingLeftInner/WingRightInner - arm: the inner wing coverts and the secondaries, hinged at the shoulder (Y = 0)
  WingLeftOuter/WingRightOuter - hand: the outer wing coverts, hinged at the wrist (WRIST_Y)
  WingLeftTip/WingRightTip     - the primaries, hinged across their bases (PRIMARY_HINGE_Y)

With "gyrfalcon" as its argument it writes the same model as Gyrfalcon/Gyrfalcon.ac instead, textured from
Gyrfalcon-Feathers.png (see generate_falcon_texture_image.py).

Run from the repository root.
"""
import math
import os
import sys

from falcon_atlas import uv

GYRFALCON = len(sys.argv) > 1 and sys.argv[1] == "gyrfalcon"
SPECIES = "Gyrfalcon" if GYRFALCON else "Falcon"
OUT_PATH = os.path.join("data", "SystemData", "Aeroplanes", SPECIES, SPECIES + ".ac")
TEXTURE = SPECIES + "-Feathers.png"

WRIST_Y = 0.36
PRIMARY_HINGE_Y = 0.46
BODY_REAR_SCALE = 0.6                # the body behind the chest is laid out below at 1/0.6 of its final length


def rear(x):
    """Compresses x behind the chest (x < 0.03) by BODY_REAR_SCALE, giving a compact falcon body: a wingspan of
    about twice the bird's length, as in a real peregrine"""
    return x if x >= 0.03 else 0.03 + (x - 0.03) * BODY_REAR_SCALE


HIP = (rear(-0.07), 0.0, -0.100)     # the legs' hinge runs across the body (along Y) through here
FEATHER_LAYER_GAP = 0.0010           # between the upper and under layers of one feather
FEATHER_STACK_STEP = 0.0016          # between overlapping neighbouring feathers - more than the layer gap


#=======================================================================================================================
# Vector helpers (physics frame)
#=======================================================================================================================
def add(a, b): return (a[0] + b[0], a[1] + b[1], a[2] + b[2])
def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def mul(a, k): return (a[0] * k, a[1] * k, a[2] * k)
def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def length(a): return math.sqrt(dot(a, a))
def norm(a):
    l = length(a)
    return mul(a, 1.0 / l) if l > 1e-12 else (0.0, 0.0, 1.0)
def lerp(a, b, t): return a + (b - a) * t


#=======================================================================================================================
# Mesh building
#=======================================================================================================================
class Mesh:
    """One AC3D object. Vertices are shared between the faces of a smooth surface (PicaSim smooths normals across faces
    that share a vertex index, within the crease angle), and each face reference carries its own texture coordinate,
    so a vertex can sit on a seam between atlas regions."""
    def __init__(self, name):
        self.name = name
        self.verts = []
        self.faces = []   # (flags, [vertex indices], [(u, v)])

    def vert(self, p):
        self.verts.append(p)
        return len(self.verts) - 1

    def face(self, idx, uvs, outward=None, two_sided=False):
        """Adds a polygon. If outward is given, the winding is flipped if need be so the face normal points that way
        (PicaSim takes the face normal from the winding of its first three vertices)."""
        if outward is not None:
            n = newell([self.verts[i] for i in idx])
            if dot(n, outward) < 0.0:
                idx, uvs = idx[::-1], uvs[::-1]
        self.faces.append((0x30 if two_sided else 0x10, list(idx), list(uvs)))


def newell(pts):
    n = [0.0, 0.0, 0.0]
    for i in range(len(pts)):
        a, b = pts[i], pts[(i + 1) % len(pts)]
        n[0] += (a[1] - b[1]) * (a[2] + b[2])
        n[1] += (a[2] - b[2]) * (a[0] + b[0])
        n[2] += (a[0] - b[0]) * (a[1] + b[1])
    return tuple(n)


def centroid(pts):
    return mul(tuple(sum(p[i] for p in pts) for i in range(3)), 1.0 / len(pts))


meshes = {}


def mesh(name):
    if name not in meshes:
        meshes[name] = Mesh(name)
    return meshes[name]


#=======================================================================================================================
# Body and head: lofted rings along X
#=======================================================================================================================
# (x, half-width, half-height above the centre, half-height below it, height of the centre)
BODY_RINGS = [
    (0.300, 0.018, 0.020, 0.018, -0.020),
    (0.290, 0.034, 0.034, 0.030, -0.018),
    (0.270, 0.046, 0.046, 0.040, -0.016),
    (0.245, 0.053, 0.053, 0.046, -0.016),
    (0.215, 0.055, 0.054, 0.050, -0.020),   # widest part of the head
    (0.185, 0.051, 0.049, 0.056, -0.026),   # nape
    (0.155, 0.056, 0.052, 0.066, -0.034),
    (0.120, 0.066, 0.058, 0.078, -0.040),
    (0.080, 0.074, 0.062, 0.086, -0.044),
    (0.030, 0.078, 0.064, 0.088, -0.046),   # deep chest
    (-0.030, 0.077, 0.062, 0.084, -0.046),
    (-0.100, 0.072, 0.058, 0.074, -0.044),
    (-0.180, 0.064, 0.052, 0.062, -0.042),
    (-0.260, 0.055, 0.044, 0.050, -0.040),
    (-0.340, 0.045, 0.036, 0.040, -0.040),
    (-0.420, 0.036, 0.028, 0.030, -0.040),
    (-0.500, 0.028, 0.020, 0.022, -0.040),  # base of the tail
    (-0.560, 0.020, 0.012, 0.014, -0.040),
]
BODY_RINGS = [(rear(x), ry, rzt, rzb, zc) for x, ry, rzt, rzb, zc in BODY_RINGS]
BODY_BACK_X = BODY_RINGS[-1][0]
BODY_SEG = 24
HEAD_X = 0.162


def body_centre_z(x):
    for (x0, _, _, _, z0), (x1, _, _, _, z1) in zip(BODY_RINGS, BODY_RINGS[1:]):
        if x1 <= x <= x0:
            return lerp(z0, z1, (x0 - x) / (x0 - x1))
    return BODY_RINGS[-1][4] if x < BODY_RINGS[-1][0] else BODY_RINGS[0][4]


def body_uv(p, region):
    x, y, z = p
    if region == "head":
        return uv("head", (0.312 - x) / 0.152, (0.04 - z) / 0.14)
    return uv(region, (0.17 - x) / (0.17 - BODY_BACK_X), 0.5 + y / 0.17)


def body_region(c):
    """Which atlas panel a body face uses, from its centroid"""
    if c[0] > HEAD_X:
        # The head panel is a side view, so it can't tell the underside from the sides: underneath, use the pale
        # throat (the start of the breast panel) rather than smearing the moustache stripes across it
        return "breast" if c[2] < body_centre_z(c[0]) - 0.032 else "head"
    return "back" if c[2] > body_centre_z(c[0]) - 0.012 else "breast"


def build_body():
    m = mesh("Body")
    rings = []
    for x, ry, rzt, rzb, zc in BODY_RINGS:
        ring = []
        for k in range(BODY_SEG):
            a = 2.0 * math.pi * k / BODY_SEG          # 0 = top, increasing towards +Y (left)
            rz = rzt if math.cos(a) >= 0.0 else rzb
            ring.append(m.vert((x, ry * math.sin(a), zc + rz * math.cos(a))))
        rings.append(ring)

    def body_face(idx, axis_centre):
        pts = [m.verts[i] for i in idx]
        c = centroid(pts)
        region = body_region(c)
        m.face(idx, [body_uv(m.verts[i], region) for i in idx], outward=sub(c, axis_centre))

    for i in range(len(rings) - 1):
        for k in range(BODY_SEG):
            k2 = (k + 1) % BODY_SEG
            idx = [rings[i][k], rings[i][k2], rings[i + 1][k2], rings[i + 1][k]]
            c = centroid([m.verts[j] for j in idx])
            body_face(idx, (c[0], 0.0, body_centre_z(c[0])))
    # End caps
    for ring, (x, _, _, _, zc), dx in ((rings[0], BODY_RINGS[0], 0.006), (rings[-1], BODY_RINGS[-1], -0.006)):
        tip = m.vert((x + dx, 0.0, zc))
        for k in range(BODY_SEG):
            idx = [ring[k], ring[(k + 1) % BODY_SEG], tip]
            body_face(idx, (x - dx * 4.0, 0.0, zc))


#=======================================================================================================================
# Tubes: beak, legs, toes and talons
#=======================================================================================================================
def build_tube(m, centres, radii, seg, region_for, up_hint=(0.0, 0.0, 1.0), tip=None, cap_start=False):
    """A tube along a polyline of centres, with (half-width, half-height) radii per station. region_for(i) picks the
    atlas region of the faces between stations i and i+1 (s along the tube, t around it). tip closes the far end to a
    point; cap_start closes the near end flat."""
    n = len(centres)
    rings = []
    for i in range(n):
        t_dir = norm(sub(centres[min(i + 1, n - 1)], centres[max(i - 1, 0)]))
        side = cross(up_hint, t_dir)
        if length(side) < 1e-6:
            side = cross((1.0, 0.0, 0.0), t_dir)
        side = norm(side)
        up = norm(cross(t_dir, side))
        ry, rz = radii[i]
        rings.append([m.vert(add(centres[i], add(mul(side, ry * math.sin(2 * math.pi * k / seg)),
                                                 mul(up, rz * math.cos(2 * math.pi * k / seg)))))
                      for k in range(seg)])
    for i in range(n - 1):
        region = region_for(i)
        for k in range(seg):
            k2 = (k + 1) % seg
            idx = [rings[i][k], rings[i][k2], rings[i + 1][k2], rings[i + 1][k]]
            s0, s1 = i / (n - 1), (i + 1) / (n - 1)
            uvs = [uv(region, s0, k / seg), uv(region, s0, (k + 1) / seg), uv(region, s1, (k + 1) / seg),
                   uv(region, s1, k / seg)]
            c = centroid([m.verts[j] for j in idx])
            m.face(idx, uvs, outward=sub(c, mul(add(centres[i], centres[i + 1]), 0.5)))
    if tip is not None:
        ti = m.vert(tip)
        region = region_for(n - 1)
        for k in range(seg):
            idx = [rings[-1][k], rings[-1][(k + 1) % seg], ti]
            m.face(idx, [uv(region, 0.95, k / seg), uv(region, 0.95, (k + 1) / seg), uv(region, 1.0, 0.5)],
                   outward=sub(centroid([m.verts[j] for j in idx]), centres[-1]))
    if cap_start:
        ci = m.vert(centres[0])
        region = region_for(0)
        for k in range(seg):
            idx = [rings[0][k], rings[0][(k + 1) % seg], ci]
            m.face(idx, [uv(region, 0.02, 0.5)] * 3, outward=sub(centres[0], centres[1]))


def build_beak():
    """Hooked beak: the yellow cere at its base, then blue-grey horn curving down to a dark, hooked tip"""
    m = mesh("Body")
    centres = [(0.290, 0.0, -0.020), (0.304, 0.0, -0.020), (0.314, 0.0, -0.022), (0.323, 0.0, -0.026),
               (0.329, 0.0, -0.032), (0.331, 0.0, -0.039)]
    radii = [(0.016, 0.015), (0.013, 0.013), (0.011, 0.011), (0.0085, 0.009), (0.006, 0.0065), (0.0035, 0.004)]
    build_tube(m, centres, radii, 12, lambda i: "yellow" if i == 0 else "beak", tip=(0.327, 0.0, -0.046))


def build_eyes():
    """Large, slightly bulging dark eyes, each set in a raised ring of bare yellow skin"""
    m = mesh("Body")
    r = 0.011
    for side in (1.0, -1.0):
        c = (0.243, side * 0.0505, -0.006)
        n = norm((0.25, side, 0.05))
        u = norm(cross(n, (0.0, 0.0, 1.0)))
        w = cross(u, n)
        rings = []
        num_rings, seg = 5, 12
        for j in range(num_rings + 1):
            phi = (math.pi / 2) * j / num_rings          # 0 = the pole of the eye, pi/2 = its rim
            ring = []
            for k in range(seg):
                a = 2 * math.pi * k / seg
                p = add(c, add(mul(n, 0.6 * r * math.cos(phi)),
                               add(mul(u, r * math.sin(phi) * math.cos(a)), mul(w, r * math.sin(phi) * math.sin(a)))))
                ring.append((m.vert(p), 0.5 + 0.45 * math.sin(phi) * math.cos(a), 0.5 - 0.45 * math.sin(phi) * math.sin(a)))
            rings.append(ring)
        pole = m.vert(add(c, mul(n, 0.6 * r)))
        for k in range(seg):
            a, b = rings[1][k], rings[1][(k + 1) % seg]
            m.face([pole, a[0], b[0]], [uv("eye", 0.5, 0.5), uv("eye", a[1], a[2]), uv("eye", b[1], b[2])], outward=n)
        for j in range(1, num_rings):
            for k in range(seg):
                a, b = rings[j][k], rings[j][(k + 1) % seg]
                c2, d = rings[j + 1][(k + 1) % seg], rings[j + 1][k]
                m.face([a[0], b[0], c2[0], d[0]], [uv("eye", q[1], q[2]) for q in (a, b, c2, d)],
                       outward=sub(centroid([m.verts[q[0]] for q in (a, b, c2, d)]), sub(c, mul(n, r))))
        # Eye-ring: from the rim of the eye out over the surrounding head
        outer = [m.vert(add(c, add(mul(n, -0.12 * r), add(mul(u, 1.55 * r * math.cos(2 * math.pi * k / seg)),
                                                          mul(w, 1.55 * r * math.sin(2 * math.pi * k / seg))))))
                 for k in range(seg)]
        for k in range(seg):
            k2 = (k + 1) % seg
            idx = [rings[-1][k][0], rings[-1][k2][0], outer[k2], outer[k]]
            m.face(idx, [uv("yellow", 0.2 + 0.6 * q, 0.5) for q in (0, 1, 1, 0)], outward=n)


def build_legs():
    """Tucked legs: yellow scaly tarsi folded back under the belly, the feet trailing beneath with their toes down
    and back and the black talons curled in - hinged at the hips, so swinging them forward and down brings the
    toes round to the front, reaching for prey"""
    m = mesh("Legs")
    for side in (1.0, -1.0):
        hip = (HIP[0], side * 0.032, HIP[2])
        ankle = (rear(-0.185), side * 0.028, -0.124)
        build_tube(m, [hip, ankle], [(0.0085, 0.0085), (0.0075, 0.0075)], 8, lambda i: "yellow", cap_start=True)
        toes = [((-0.45, 0.0, -0.9), 0.046),                 # middle toe
                ((-0.40, side * 0.38, -0.84), 0.038),        # outer toe
                ((-0.40, -side * 0.38, -0.84), 0.036),       # inner toe
                ((0.62, 0.0, -0.52), 0.030)]                 # hind toe
        foot_centre = add(ankle, (-0.012, 0.0, -0.030))
        for direction, toe_len in toes:
            d = norm(direction)
            mid = add(ankle, mul(d, toe_len * 0.55))
            end = add(ankle, mul(d, toe_len))
            build_tube(m, [ankle, mid, end], [(0.0058, 0.0058), (0.0050, 0.0050), (0.0042, 0.0042)], 6,
                       lambda i: "yellow")
            # Talon: curved in towards the middle of the foot, as if about to close
            curl = norm(add(mul(d, 0.55), mul(norm(sub(foot_centre, end)), 0.6)))
            t_mid = add(end, mul(norm(add(d, curl)), 0.008))
            t_tip = add(t_mid, mul(curl, 0.009))
            build_tube(m, [end, t_mid], [(0.0038, 0.0038), (0.0024, 0.0024)], 6, lambda i: "talon", tip=t_tip)


#=======================================================================================================================
# Wings
#=======================================================================================================================
def wing_z(y):
    """Height of the wing's mid-surface: a little dihedral"""
    return 0.006 + 0.02 * y


def arm_planform(y):
    u = (y - 0.055) / (WRIST_Y - 0.055)
    return 0.075 - 0.03 * u, -0.115 + 0.055 * u, 0.024 - 0.012 * u   # leading edge x, trailing edge x, thickness


def hand_planform(y):
    u = (y - WRIST_Y) / (0.585 - WRIST_Y)
    return 0.045 - 0.085 * u ** 1.3, -0.060 - 0.010 * u, 0.012 - 0.008 * u


def build_wing_slab(m, side, y0, y1, nspan, planform, s0, s1):
    """The covert-covered part of the wing: a thin, cambered aerofoil-section slab from y0 to y1, its upper surface
    mapped to wing_upper and the lower to wing_under (s from s0 to s1 along the span, t from the leading edge back)"""
    nchord = 7
    chord_c = [0.5 * (1.0 - math.cos(math.pi * j / (nchord - 1))) for j in range(nchord)]
    top, bot = [], []
    for i in range(nspan + 1):
        y = lerp(y0, y1, i / nspan)
        xl, xt, thick = planform(y)
        trow, brow = [], []
        for j, c in enumerate(chord_c):
            x = lerp(xl, xt, c)
            f = math.sqrt(c) * (1.0 - c) / 0.385
            zc = wing_z(y) + 0.25 * thick * math.sin(math.pi * c)
            ztop = zc + 0.5 * thick * f
            zbot = zc - 0.35 * thick * f
            vt = m.vert((x, side * y, ztop))
            # The leading and trailing edges are shared, so the smoothing rounds them off
            vb = vt if j in (0, nchord - 1) else m.vert((x, side * y, zbot))
            trow.append(vt)
            brow.append(vb)
        top.append(trow)
        bot.append(brow)
    for i in range(nspan):
        sa, sb = lerp(s0, s1, i / nspan), lerp(s0, s1, (i + 1) / nspan)
        for j in range(nchord - 1):
            ta, tb = chord_c[j], chord_c[j + 1]
            m.face([top[i][j], top[i + 1][j], top[i + 1][j + 1], top[i][j + 1]],
                   [uv("wing_upper", sa, ta), uv("wing_upper", sb, ta), uv("wing_upper", sb, tb),
                    uv("wing_upper", sa, tb)], outward=(0.0, 0.0, 1.0))
            m.face([bot[i][j], bot[i + 1][j], bot[i + 1][j + 1], bot[i][j + 1]],
                   [uv("wing_under", sa, ta), uv("wing_under", sb, ta), uv("wing_under", sb, tb),
                    uv("wing_under", sa, tb)], outward=(0.0, 0.0, -1.0))
    # Close off both ends
    for i, out in ((0, -side), (nspan, side)):
        ring = top[i] + bot[i][-2:0:-1]
        m.face(ring, [uv("wing_under", 0.5, 0.5)] * len(ring), outward=(0.0, out, 0.0))


def build_feather(m, root, direction, up, feather_length, width, droop, region, stack_offset):
    """One flight feather: a gently curved strip carrying the feather sprite, as an upper layer (mapped to the
    region's upper sprite, facing up) over an under layer (its under sprite, facing down). The falcon is drawn with
    back faces culled (see its Aeroplane.xml), so each layer is seen only from its own side - the alpha-cut outline
    shows from either side, and the two layers never fight over the same pixels"""
    d = norm(direction)
    side = norm(cross(up, d))
    sections = 4
    for layer, layer_region, offset in ((0, region + "_upper", 0.0), (1, region + "_under", -FEATHER_LAYER_GAP)):
        left, right = [], []
        for i in range(sections + 1):
            s = i / sections
            p = add(add(root, mul(d, feather_length * s)), mul(up, stack_offset + offset + droop * s * s))
            left.append(m.vert(add(p, mul(side, width * 0.5))))
            right.append(m.vert(add(p, mul(side, -width * 0.5))))
        normal = up if layer == 0 else mul(up, -1.0)
        for i in range(sections):
            sa, sb = i / sections, (i + 1) / sections
            m.face([left[i], left[i + 1], right[i + 1], right[i]],
                   [uv(layer_region, sa, 0.0), uv(layer_region, sb, 0.0), uv(layer_region, sb, 1.0),
                    uv(layer_region, sa, 1.0)], outward=normal, two_sided=True)


def build_wing(side):
    """side = +1 for the left wing (+Y), -1 for the right"""
    names = ("WingLeft" if side > 0 else "WingRight")
    inner, outer, tip = mesh(names + "Inner"), mesh(names + "Outer"), mesh(names + "Tip")
    up = (0.0, 0.0, 1.0)

    build_wing_slab(inner, side, 0.055, WRIST_Y, 7, arm_planform, 0.0, 0.55)
    build_wing_slab(outer, side, WRIST_Y, 0.585, 5, hand_planform, 0.55, 1.0)

    # Secondaries, along the trailing edge of the arm: the innermost (tertials) a little longer, on top of the stack
    n = 12
    for i in range(n):
        f = i / (n - 1)
        y = lerp(0.07, WRIST_Y - 0.015, f)
        _, xt, _ = arm_planform(y)
        a = math.radians(lerp(3.0, 15.0, f))
        root = (xt + 0.03, side * y, wing_z(y) - 0.002)
        build_feather(inner, root, (-math.cos(a), side * math.sin(a), 0.0), up, lerp(0.17, 0.14, f), 0.060,
                      -0.010, "secondary", -FEATHER_STACK_STEP * i)

    # Primaries, swept back from the hand and lying close together to make the long, pointed, closed falcon wingtip
    # (the ninth the longest)
    n = 10
    for i in range(n):
        f = i / (n - 1)
        y = lerp(0.375, 0.565, f)
        _, xt, _ = hand_planform(y)
        # Back from straight out along the span: the inner ones swept well back to fill in behind the wrist
        a = math.radians(22.0 + 48.0 * (1.0 - f) ** 2)
        feather_length = 0.315 if i == n - 1 else 0.17 + 0.17 * (i / (n - 2)) ** 1.3
        root = (xt + 0.035, side * y, wing_z(y) - 0.002)
        build_feather(tip, root, (-math.sin(a), side * math.cos(a), 0.0), up, feather_length, lerp(0.050, 0.040, f),
                      0.006, "primary", FEATHER_STACK_STEP * (i - (n - 1)))


def build_tail():
    """Twelve tail feathers in a slightly spread fan, the middle pair on top"""
    m = mesh("Body")
    n = 12
    for i in range(n):
        phi = math.radians(lerp(-15.0, 15.0, i / (n - 1)))
        rank = abs(i - (n - 1) / 2.0)
        root = (rear(-0.47), 0.03 * math.sin(phi) / math.sin(math.radians(15.0)), -0.034)
        build_feather(m, root, (-math.cos(phi), math.sin(phi), 0.0), (0.0, 0.0, 1.0),
                      0.30 - 0.022 * (rank / 5.5) ** 2, 0.056, 0.0, "tail", -FEATHER_STACK_STEP * rank)


#=======================================================================================================================
build_body()
build_beak()
build_eyes()
build_tail()
build_legs()
build_wing(1.0)
build_wing(-1.0)


def ac(p):
    return (-p[1], p[2], -p[0])


out = ["AC3Db",
       'MATERIAL "plumage" rgb 1 1 1  amb 0.3 0.3 0.3  emis 0 0 0  spec 0.1 0.1 0.1  shi 32  trans 0',
       "OBJECT world", "kids %d" % len(meshes)]
for m in meshes.values():
    out += ["OBJECT poly", 'name "%s"' % m.name, "crease 50.000000", 'texture "%s"' % TEXTURE, "texrep 1 1",
            "numvert %d" % len(m.verts)]
    out += ["%.6f %.6f %.6f" % ac(v) for v in m.verts]
    out.append("numsurf %d" % len(m.faces))
    for flags, idx, uvs in m.faces:
        out += ["SURF 0x%02x" % flags, "mat 0", "refs %d" % len(idx)]
        out += ["%d %.6f %.6f" % (i, u, v) for i, (u, v) in zip(idx, uvs)]
    out.append("kids 0")

with open(OUT_PATH, "w", newline="\n") as f:
    f.write("\n".join(out) + "\n")
print("wrote", OUT_PATH, {m.name: (len(m.verts), len(m.faces)) for m in meshes.values()},
      "triangles: %d" % sum(len(idx) - 2 for m in meshes.values() for _, idx, _ in m.faces))
