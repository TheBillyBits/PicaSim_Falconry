#!/usr/bin/env python3
"""Generates the two dolls ("munecos") of the FalconryRC intro (run from the repository root):

  Cetrero - a falconer: wide-brimmed felt hat, leather waistcoat over a linen shirt, breeches and tall boots, a hawking
            bag on the right hip and a lure hanging from the belt, a short beard. His left arm wears a long falconry
            glove and holds the fist forward, with a hollow along the top of it for the falcon's talons.
  Piloto  - an RC pilot: baseball cap, T-shirt, jeans and trainers, holding a transmitter (sticks, antenna, neck
            strap) in the left hand and raising the right hand overhead to hold up the aeroplane.

Low-poly, in the style of the rest of the game, but smooth: the body, limbs and head are lofted through several
cross-sections (the waist, chest and shoulders, calves, knees and thighs) with shared vertices, so PicaSim smooths the
shading across them (within the crease angle), and they are textured from an atlas painted by
generate_munecos_texture.py (layout in munecos_atlas.py) - woven, knitted and felted cloth, leather, metal, and a
painted face (eyes, brows, lips, hairline, the falconer's beard) mapped onto the head by longitude and latitude.

Each doll is written as data/SystemData/Objects/Munecos/<Name>.ac plus <Name>.xml describing its moving parts and
named points for the game (see source/PicaSim/Muneco.h). The parts hang from one another, each on its own hinge:
the upper body ("Tronco") turns at the waist about the vertical, carrying the head ("Cabeza", turning on the neck)
and the arms; the arm swings at the shoulder ("Brazo..."), the forearm bends at the elbow ("Antebrazo...") and the
pilot's hand at the wrist ("ManoDer"). The falconer tosses the falcon off his left fist (point "Puno" on top of it,
on "AntebrazoIzq"); the pilot throws the aeroplane from his right palm (point "Mano", on "ManoDer").

Built in the doll's frame - metres, X forward, Y left, Z up, origin on the ground between the feet - and converted to
AC3D axes on output, like the FalconryRC aeroplanes. Run generate_munecos_texture.py too, for the atlases.
"""
import math
import os

from munecos_atlas import TILE_METRES, uv, uv_metres

OUT_DIR = os.path.join("data", "SystemData", "Objects", "Munecos")

SHOULDER_Z = 1.40
SHOULDER_Y = 0.195   # the shoulder joint; the deltoid over it reaches out to about 0.24 (see torso)

LIMB_SEG = 16     # around an arm or leg
BODY_SEG = 28     # around the body, head and hat


# ======================================================================================================================
# Vector helpers
# ======================================================================================================================
def add(a, b):
    return (a[0] + b[0], a[1] + b[1], a[2] + b[2])


def sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def mul(a, s):
    return (a[0] * s, a[1] * s, a[2] * s)


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def length(a):
    return math.sqrt(a[0] ** 2 + a[1] ** 2 + a[2] ** 2)


def norm(a):
    return mul(a, 1.0 / length(a))


def lerp(a, b, t):
    return a + (b - a) * t


def lerp3(a, b, t):
    return (lerp(a[0], b[0], t), lerp(a[1], b[1], t), lerp(a[2], b[2], t))


def mirror(p):
    return (p[0], -p[1], p[2])


def ac(p):
    return (-p[1], p[2], -p[0])


# ======================================================================================================================
# Meshes: one per AC3D object. Vertices are shared between the faces of a smooth surface, and each face reference
# carries its own texture coordinate, so a vertex can sit on a texture seam.
# ======================================================================================================================
class Mesh:
    def __init__(self, name):
        self.name = name
        self.verts = []
        self.faces = []   # ([vertex indices], [(u, v)])

    def vert(self, p):
        self.verts.append(p)
        return len(self.verts) - 1

    def face(self, idx, uvs):
        self.faces.append((list(idx), list(uvs)))


class Doll:
    """Builds a doll's meshes, textured from its atlas (see munecos_atlas.py)"""
    def __init__(self, name):
        self.name = name
        self.meshes = []
        self.mesh = None

    def obj(self, name):
        self.mesh = Mesh(name)
        self.meshes.append(self.mesh)

    def uv_m(self, mat, s, t):
        return uv_metres(self.name, mat, s, t)

    def uv(self, mat, s, t):
        return uv(self.name, mat, s, t)

    def write(self):
        out = ["AC3Db",
               'MATERIAL "doll" rgb 1 1 1  amb 0.3 0.3 0.3  emis 0 0 0  spec 0.08 0.08 0.08  shi 16  trans 0',
               "OBJECT world", "kids %d" % len(self.meshes)]
        for m in self.meshes:
            out += ["OBJECT poly", 'name "%s"' % m.name, "crease 50.000000", 'texture "%s.png"' % self.name,
                    "texrep 1 1", "numvert %d" % len(m.verts)]
            out += ["%.6f %.6f %.6f" % ac(v) for v in m.verts]
            out.append("numsurf %d" % len(m.faces))
            for idx, uvs in m.faces:
                out += ["SURF 0x30", "mat 0", "refs %d" % len(idx)]
                out += ["%d %.6f %.6f" % (i, u, v) for i, (u, v) in zip(idx, uvs)]
            out.append("kids 0")
        path = os.path.join(OUT_DIR, self.name + ".ac")
        with open(path, "w", newline="\n") as f:
            f.write("\n".join(out) + "\n")
        print("wrote", path, {m.name: (len(m.verts), len(m.faces)) for m in self.meshes},
              "triangles: %d" % sum(len(idx) - 2 for m in self.meshes for idx, _ in m.faces))


# ======================================================================================================================
# Shapes. Every face is wound counter-clockwise seen from outside, so its normal points outwards.
# ======================================================================================================================
def frame(axis):
    """Two unit vectors e1, e2 across axis, with e1 x e2 along axis. A vertical axis gets e1 = X (forward) and
    e2 = Y (left), so an elliptical section's radii are its depth and width."""
    a = norm(axis)
    if abs(a[2]) > 0.99:
        e1 = (1.0, 0.0, 0.0)
        e2 = norm(cross(a, e1))
        return cross(e2, a), e2
    e1 = norm(cross((0.0, 0.0, 1.0), a))
    return e1, cross(a, e1)


def loft(d, p0, p1, stations, mat, seg=LIMB_SEG, cap0=True, cap1=True, arc=None):
    """A smooth tube from p0 to p1 through cross-sections: stations are (fraction along, radius along e1, radius along
    e2), in order - optionally followed by an offset of the section's centre along e1 (and e2), to shape it (a calf
    bulging out at the back, a chest forward of the spine). Shared vertices round and along it, so it is shaded smoothly. A closed tube's seam is at the back
    (angle 180 from e1, the front on a vertical tube), where it is least seen; arc = (start, end) in degrees from e1
    keeps only that part of the way round (open, so no caps), e.g. a waistcoat open at the front. Textured with the
    material laid round it (across) and along it (down), at its real size, scaled down if it would overflow the tile."""
    m = d.mesh
    e1, e2 = frame(sub(p1, p0))
    a0, a1 = (180.0, 540.0) if arc is None else arc
    closed = arc is None
    n = seg
    cols = n if closed else n + 1
    def centre(st):
        c = lerp3(p0, p1, st[0])
        if len(st) > 3:
            c = add(c, mul(e1, st[3]))
        if len(st) > 4:
            c = add(c, mul(e2, st[4]))
        return c

    rings = []
    for st in stations:
        f, r1, r2 = st[:3]
        c = centre(st)
        ring = []
        for k in range(cols):
            t = math.radians(a0 + (a1 - a0) * k / n)
            ring.append(m.vert(add(c, add(mul(e1, r1 * math.cos(t)), mul(e2, r2 * math.sin(t))))))
        rings.append(ring)

    # Texture: the arc length round the widest section, the length along the axis
    def ring_pos(j, k):
        return m.verts[rings[j][k % cols]]
    around = max(sum(length(sub(ring_pos(j, k + 1), ring_pos(j, k))) for k in range(n)) for j in range(len(rings)))
    along_len = length(sub(p1, p0))
    scale = min(1.0, TILE_METRES / max(around, along_len, 1e-6))

    for j in range(len(rings) - 1):
        t0 = stations[j][0] * along_len * scale
        t1 = stations[j + 1][0] * along_len * scale
        for k in range(n):
            k2 = (k + 1) % cols if closed else k + 1
            s0 = around * k / n * scale
            s1 = around * (k + 1) / n * scale
            m.face([rings[j][k], rings[j][k2], rings[j + 1][k2], rings[j + 1][k]],
                   [d.uv_m(mat, s0, t0), d.uv_m(mat, s1, t0), d.uv_m(mat, s1, t1), d.uv_m(mat, s0, t1)])

    if closed:
        # Flat end caps, with their own vertices so the edge stays sharp
        for j, cap, sign in ((0, cap0, -1.0), (len(rings) - 1, cap1, 1.0)):
            if not cap:
                continue
            f, r1, r2 = stations[j][:3]
            c = centre(stations[j])
            centre_idx = m.vert(c)
            rim = []
            for k in range(n):
                t = math.radians(a0 + (a1 - a0) * k / n)
                rim.append((m.vert(add(c, add(mul(e1, r1 * math.cos(t)), mul(e2, r2 * math.sin(t))))),
                            r1 * math.cos(t), r2 * math.sin(t)))
            cuv = d.uv_m(mat, max(r1, r2), max(r1, r2))
            for k in range(n):
                a, b = rim[k], rim[(k + 1) % n]
                ua = d.uv_m(mat, max(r1, r2) + a[1], max(r1, r2) + a[2])
                ub = d.uv_m(mat, max(r1, r2) + b[1], max(r1, r2) + b[2])
                if sign > 0:
                    m.face([centre_idx, a[0], b[0]], [cuv, ua, ub])
                else:
                    m.face([centre_idx, b[0], a[0]], [cuv, ub, ua])


def cylinder(d, p0, p1, r0, r1, mat, seg=LIMB_SEG, caps=True, arc=None):
    r0 = r0 if isinstance(r0, tuple) else (r0, r0)
    r1 = r1 if isinstance(r1, tuple) else (r1, r1)
    loft(d, p0, p1, [(0.0, r0[0], r0[1]), (1.0, r1[0], r1[1])], mat, seg, caps, caps, arc)


def ellipsoid(d, c, r, mat, seg=12, rings=6, lat_min=-90.0, lat_max=90.0, face_map=False, shape=None, lon=None):
    """An ellipsoid with radii r = (x, y, z), optionally only the band between two latitudes (degrees). Shared vertices
    (one at each pole), so it is shaded smoothly; the seam is at the back. face_map maps it onto the face tile by
    longitude and latitude (see munecos_atlas.py), otherwise the material is laid over it at its real size.
    shape(lat, lon) can scale its radii (x, y, z) point by point - e.g. a head narrowing to the jaw - and lon =
    (start, end) in degrees (0 forward, 90 to the left) keeps only that part of the way round, open (e.g. the hair
    round the back of a head)."""
    m = d.mesh

    def pt(lat, lo_deg):
        la, lo = math.radians(lat), math.radians(lo_deg)
        sx, sy, sz = shape(lat, ((lo_deg + 180.0) % 360.0) - 180.0) if shape else (1.0, 1.0, 1.0)
        return (c[0] + r[0] * sx * math.cos(la) * math.cos(lo), c[1] + r[1] * sy * math.cos(la) * math.sin(lo),
                c[2] + r[2] * sz * math.sin(la))

    closed = lon is None
    lon0, lon1 = (180.0, 540.0) if closed else lon
    cols = seg if closed else seg + 1
    lats = [lat_min + (lat_max - lat_min) * i / rings for i in range(rings + 1)]
    grid = []
    for lat in lats:
        if abs(abs(lat) - 90.0) < 1e-6:
            grid.append([m.vert(pt(lat, 0.0))] * cols)
        else:
            grid.append([m.vert(pt(lat, lon0 + (lon1 - lon0) * k / seg)) for k in range(cols)])

    around = 2.0 * math.pi * max(r[0], r[1]) * (lon1 - lon0) / 360.0
    over = math.pi * r[2] * (lat_max - lat_min) / 180.0
    scale = min(1.0, TILE_METRES / max(around, over))

    def tex(i, k):
        if face_map:
            return d.uv("face", k / seg, (90.0 - lats[i]) / 180.0)
        return d.uv_m(mat, around * k / seg * scale, over * (lat_max - lats[i]) / (lat_max - lat_min) * scale)

    for i in range(rings):
        for k in range(seg):
            k2 = (k + 1) % cols
            a, b, cc, dd = grid[i][k], grid[i][k2], grid[i + 1][k2], grid[i + 1][k]
            uvs = [tex(i, k), tex(i, k + 1), tex(i + 1, k + 1), tex(i + 1, k)]
            if a == b:      # the south pole
                m.face([a, cc, dd], [uvs[0], uvs[2], uvs[3]])
            elif cc == dd:  # the north pole
                m.face([a, b, cc], [uvs[0], uvs[1], uvs[2]])
            else:
                m.face([a, b, cc, dd], uvs)


def quad(d, c, u, v, mat):
    """A rectangle centred on c with half-extent vectors u and v - its normal is u x v - textured at its real size"""
    m = d.mesh
    idx = [m.vert(sub(sub(c, u), v)), m.vert(sub(add(c, u), v)), m.vert(add(add(c, u), v)), m.vert(add(sub(c, u), v))]
    w, h = 2.0 * length(u), 2.0 * length(v)
    m.face(idx, [d.uv_m(mat, 0, h), d.uv_m(mat, w, h), d.uv_m(mat, w, 0), d.uv_m(mat, 0, 0)])


def box(d, c, h, mat):
    """An axis-aligned box centred on c with half-extents h, with sharp edges"""
    X, Y, Z = (h[0], 0, 0), (0, h[1], 0), (0, 0, h[2])
    quad(d, add(c, X), Y, Z, mat)
    quad(d, sub(c, X), Z, Y, mat)
    quad(d, add(c, Y), Z, X, mat)
    quad(d, sub(c, Y), X, Z, mat)
    quad(d, add(c, Z), X, Y, mat)
    quad(d, sub(c, Z), Y, X, mat)


def flat(d, pts, mat):
    """A flat polygon (e.g. a feather), textured at its real size"""
    m = d.mesh
    o = pts[0]
    ex = norm(sub(pts[1], o))
    n = norm(cross(sub(pts[1], o), sub(pts[2], o)))
    ey = cross(n, ex)
    rel = [(sum(sub(p, o)[i] * ex[i] for i in range(3)), sum(sub(p, o)[i] * ey[i] for i in range(3))) for p in pts]
    s0, t0 = min(r[0] for r in rel), min(r[1] for r in rel)
    m.face([m.vert(p) for p in pts], [d.uv_m(mat, r[0] - s0, r[1] - t0) for r in rel])


def limb(d, p0, p1, r0, r1, mat, seg=LIMB_SEG):
    """A rounded limb segment: a tapered tube with a ball at each end, so joints don't show gaps"""
    cylinder(d, p0, p1, r0, r1, mat, seg, caps=False)
    ellipsoid(d, p0, (r0, r0, r0), mat, seg=seg, rings=6)
    ellipsoid(d, p1, (r1, r1, r1), mat, seg=seg, rings=6)


# ======================================================================================================================
# The parts both dolls share
# ======================================================================================================================
def smooth(t):
    t = max(0.0, min(1.0, t))
    return t * t * (3.0 - 2.0 * t)


def shoes(d, mat, sole_mat=None):
    """Rounded shoes: the top half of an elongated ellipsoid, toe forward, on a sole"""
    for side in (1, -1):
        y = 0.10 * side
        ellipsoid(d, (0.045, y, 0.022), (0.135, 0.056, 0.075), mat, seg=16, rings=6, lat_min=0.0, lat_max=90.0)
        cylinder(d, (0.045, y, 0.0), (0.045, y, 0.022), (0.137, 0.058), (0.137, 0.058), sole_mat or mat, seg=16)


# The legs' cross-sections from the ankle (or the hem) to the hip: (fraction up, radius front-back, radius across,
# offset forward) - the calf bulging out at the back, the knee forward, the thigh filling out to the hip
JEANS_STATIONS = [(0.00, 0.064, 0.060, 0.012), (0.07, 0.060, 0.056, 0.006), (0.22, 0.062, 0.058, -0.008),
                  (0.40, 0.059, 0.056, -0.002), (0.48, 0.061, 0.058, 0.004), (0.62, 0.069, 0.065, 0.004),
                  (0.82, 0.082, 0.077, 0.000), (1.00, 0.090, 0.085, -0.004)]
BREECHES_STATIONS = [(0.00, 0.048, 0.046, 0.000), (0.25, 0.055, 0.051, -0.012), (0.45, 0.057, 0.054, -0.004),
                     (0.52, 0.062, 0.058, 0.004), (0.65, 0.070, 0.066, 0.004), (0.85, 0.080, 0.076, 0.000),
                     (1.00, 0.088, 0.084, -0.004)]


def legs(d, trousers, stations, bottom, boots=None, boot_top=None):
    """Legs shaped through the ankle, calf, knee and thigh, and the hips; boots, if any, with a heel and a turned-down
    top"""
    for side in (1, -1):
        y = 0.10 * side
        loft(d, (0.0, y, bottom), (0.0, y, 0.92), stations, trousers, seg=LIMB_SEG, cap0=True, cap1=False)
        if boots:
            loft(d, (0.0, y, 0.04), (0.0, y, boot_top),
                 [(0.0, 0.060, 0.057, 0.002), (0.30, 0.066, 0.060, -0.008), (0.62, 0.071, 0.065, -0.010),
                  (1.0, 0.073, 0.068, -0.004)], boots, seg=LIMB_SEG)
            # the top turned down over itself
            loft(d, (0.0, y, boot_top - 0.055), (0.0, y, boot_top + 0.004),
                 [(0.0, 0.080, 0.075, -0.004), (1.0, 0.081, 0.076, -0.004)], boots, seg=LIMB_SEG, cap0=False,
                 cap1=False)
            box(d, (-0.055, y, 0.016), (0.03, 0.034, 0.016), "strap")
    loft(d, (0.0, 0.0, 0.83), (0.0, 0.0, 0.97), [(0.0, 0.112, 0.180), (0.5, 0.118, 0.186), (1.0, 0.116, 0.184)],
         trousers, seg=BODY_SEG)


# The upper body from the hips to the base of the neck: (fraction up, radius front-back, radius across, offset
# forward) - in at the waist, out over the ribs and the chest (a little forward of the spine), widest across the
# shoulders, and then the shoulders sloping in to the neck
TORSO_Z0, TORSO_Z1 = 0.92, 1.50
TORSO_STATIONS = [(0.00, 0.112, 0.176, 0.000), (0.16, 0.106, 0.164, 0.002), (0.40, 0.116, 0.176, 0.006),
                  (0.60, 0.126, 0.190, 0.010), (0.78, 0.122, 0.203, 0.006), (0.88, 0.106, 0.190, 0.000),
                  (0.95, 0.082, 0.150, -0.004), (1.00, 0.058, 0.070, -0.004)]


def torso(d, shirt):
    """The upper body (see TORSO_STATIONS). Over each shoulder joint a deltoid - a little taller than it is wide, and
    only just proud of the body - rounds the shoulder off into the arm, rather than a ball sticking out beyond it."""
    loft(d, (0.0, 0.0, TORSO_Z0), (0.0, 0.0, TORSO_Z1), TORSO_STATIONS, shirt, seg=BODY_SEG)
    for side in (1, -1):
        ellipsoid(d, (0.0, (SHOULDER_Y - 0.002) * side, SHOULDER_Z + 0.008), (0.052, 0.048, 0.060), shirt,
                  seg=LIMB_SEG, rings=8)


def neck(d):
    """The neck, on the upper body (the head turns on top of it), leaning forward a little"""
    loft(d, (0.0, 0.0, 1.43), (0.0, 0.0, 1.57), [(0.0, 0.056, 0.060, -0.004), (0.5, 0.047, 0.050, 0.004),
                                                  (1.0, 0.045, 0.048, 0.010)], "skin", seg=LIMB_SEG, cap0=False,
         cap1=False)


HEAD_CENTRE = (0.01, 0.0, 1.635)
HEAD_RADII = (0.10, 0.085, 0.115)


def head_shape(lat, lon):
    """How the head differs from an ellipsoid (scales of its radii x, y, z at a latitude and longitude, in degrees):
    narrowing to the jaw and the chin below the cheekbones, the chin a little forward, the face flatter than the
    back of the skull, which is fuller, and the temples drawn in"""
    front = max(0.0, math.cos(math.radians(lon))) ** 2
    back = max(0.0, -math.cos(math.radians(lon))) ** 2
    sx = sy = sz = 1.0
    jaw = smooth((-12.0 - lat) / 55.0)
    sy *= 1.0 - 0.26 * jaw
    sx *= 1.0 + 0.05 * jaw * front - 0.10 * jaw * back
    if -40.0 < lat < 55.0:
        sx *= 1.0 - 0.045 * front * math.sin(math.radians((lat + 40.0) / 95.0 * 180.0))
    sx *= 1.0 + 0.06 * back * smooth((lat + 15.0) / 40.0)
    if lat > 5.0:
        sy *= 1.0 - 0.04 * smooth((lat - 5.0) / 30.0) * 4.0 * front * (1.0 - front)
    return sx, sy, sz


def head(d, ear_mat="skin"):
    """The head (see head_shape) with the face painted on it (see munecos_atlas.py), a modelled nose and ears"""
    ellipsoid(d, HEAD_CENTRE, HEAD_RADII, "face", seg=BODY_SEG, rings=16, face_map=True, shape=head_shape)
    # The nose: the bridge between the eyes, down and out to the tip, with the wings either side of it
    loft(d, (0.098, 0.0, 1.652), (0.114, 0.0, 1.612), [(0.0, 0.005, 0.006), (0.55, 0.007, 0.008),
                                                        (1.0, 0.009, 0.011)], "skin", seg=10, cap0=False)
    ellipsoid(d, (0.112, 0.0, 1.609), (0.010, 0.011, 0.009), "skin", seg=10, rings=6)
    for side in (1, -1):
        ellipsoid(d, (0.105, 0.011 * side, 1.606), (0.008, 0.006, 0.007), "skin", seg=8, rings=5)
    # The ears: flat, standing out a little from the side of the head, their tops level with the brows
    for side in (1, -1):
        ellipsoid(d, (-0.004, 0.087 * side, 1.632), (0.021, 0.008, 0.032), ear_mat, seg=10, rings=6)


def hair(d, lat_min, lat_max, lon, grow=0.007, mat="hair", fade=(12.0, 0.0, 25.0)):
    """Hair over part of the head (lon as for ellipsoid), standing off it by grow - thinning down to nothing over the
    last few degrees towards its edges (fade = degrees at the bottom, top and sides), so it merges into the head there
    rather than ending in a step"""
    def shape(lat, lo):
        sx, sy, sz = head_shape(lat, lo)
        t = 1.0
        if fade[0] > 0.0:
            t *= smooth((lat - lat_min) / fade[0])
        if fade[1] > 0.0:
            t *= smooth((lat_max - lat) / fade[1])
        if fade[2] > 0.0:
            # how far round from either side edge (longitudes go from lon[0] up to lon[1])
            rel = (lo - lon[0]) % 360.0
            span = (lon[1] - lon[0]) % 360.0 or 360.0
            t *= smooth(min(rel, span - rel) / fade[2])
        g = 1.0 + 0.002 + grow * t / min(HEAD_RADII)
        return sx * g, sy * g, sz * g
    ellipsoid(d, HEAD_CENTRE, HEAD_RADII, mat, seg=BODY_SEG, rings=10, lat_min=lat_min, lat_max=lat_max, shape=shape,
              lon=lon)


def upper_arm(d, s, e, mat):
    """Shoulder to elbow: the biceps rounding out, tapering to the elbow"""
    loft(d, s, e, [(0.0, 0.047, 0.047), (0.30, 0.047, 0.044), (0.65, 0.042, 0.040), (1.0, 0.037, 0.036)], mat,
         cap0=False, cap1=False)
    ellipsoid(d, s, (0.046, 0.046, 0.046), mat, seg=LIMB_SEG, rings=6)
    ellipsoid(d, e, (0.037, 0.037, 0.037), mat, seg=LIMB_SEG, rings=6)


def forearm(d, e, w, mat):
    """Elbow to wrist: full below the elbow, flattening to the wrist"""
    loft(d, e, w, [(0.0, 0.037, 0.036), (0.20, 0.040, 0.037), (0.75, 0.031, 0.026), (1.0, 0.026, 0.021)], mat,
         cap0=False, cap1=False)
    ellipsoid(d, e, (0.037, 0.037, 0.037), mat, seg=LIMB_SEG, rings=6)
    ellipsoid(d, w, (0.025, 0.025, 0.025), mat, seg=LIMB_SEG, rings=6)


def sleeve(d, s, end, mat, r=0.058, band=None):
    """A short, loose sleeve round the top of the arm, open at the end - finished with a band of band material, if
    given"""
    a = norm(sub(end, s))
    loft(d, sub(s, mul(a, 0.02)), end, [(0.0, r + 0.002, r + 0.002), (0.6, r, r - 0.001), (1.0, r - 0.002, r - 0.004)],
         mat, cap0=False, cap1=False)
    if band:
        loft(d, sub(end, mul(a, 0.022)), add(end, mul(a, 0.001)), [(0.0, r - 0.0005, r - 0.0025),
                                                                   (1.0, r - 0.0005, r - 0.0025)],
             band, cap0=False, cap1=False)


def orthonormal(v, against):
    """v made perpendicular to against (a unit vector), and unit"""
    return norm(sub(v, mul(against, sum(v[i] * against[i] for i in range(3)))))


def hand(d, wrist, fingers_dir, width_dir, palm_dir, thumb_sign, curl, mat="skin"):
    """A hand: a palm from the wrist, four fingers in two bones each and a thumb. fingers_dir is the way the fingers
    point, width_dir across the knuckles, palm_dir the way the palm faces (the fingers curl towards it, by curl degrees
    at the tips); the thumb is on the thumb_sign side of width_dir, curling across the palm."""
    f = norm(fingers_dir)
    w = orthonormal(width_dir, f)
    p = orthonormal(palm_dir, f)
    palm_len = 0.085
    # The palm, wider at the knuckles than at the wrist and thin - laid out across width_dir whichever way the loft's
    # own frame (see frame) happens to lie
    e1, e2 = frame(f)
    across_e1 = abs(sum(e1[i] * w[i] for i in range(3))) > abs(sum(e2[i] * w[i] for i in range(3)))

    def section(fr, width, thick):
        return (fr, width, thick) if across_e1 else (fr, thick, width)
    loft(d, add(wrist, mul(f, 0.004)), add(wrist, mul(f, palm_len)),
         [section(0.0, 0.026, 0.016), section(0.45, 0.040, 0.017), section(1.0, 0.043, 0.014)], mat, seg=12)
    knuckles = add(wrist, mul(f, palm_len - 0.006))

    def bend(angle):
        a = math.radians(angle)
        return norm(add(mul(f, math.cos(a)), mul(p, math.sin(a))))

    for k, (offset, scale) in enumerate(((0.027, 0.92), (0.009, 1.0), (-0.009, 0.95), (-0.027, 0.76))):
        base = add(knuckles, mul(w, offset * thumb_sign))
        mid = add(base, mul(bend(curl * 0.35), 0.042 * scale))
        tip = add(mid, mul(bend(curl), 0.036 * scale))
        limb(d, base, mid, 0.0095, 0.0085, mat, seg=8)
        limb(d, mid, tip, 0.0085, 0.0072, mat, seg=8)
    # The thumb, from the base of the palm, out to the side and forward, curling across the palm
    tbase = add(add(add(wrist, mul(f, 0.024)), mul(w, 0.024 * thumb_sign)), mul(p, 0.006))
    tdir1 = norm(add(add(mul(f, 0.55), mul(w, 0.62 * thumb_sign)), mul(p, 0.35)))
    tmid = add(tbase, mul(tdir1, 0.036))
    tdir2 = norm(add(add(mul(f, 0.75), mul(w, 0.25 * thumb_sign)), mul(p, 0.35 + curl / 180.0)))
    limb(d, tbase, tmid, 0.0115, 0.0100, mat, seg=8)
    limb(d, tmid, add(tmid, mul(tdir2, 0.029)), 0.0100, 0.0082, mat, seg=8)


def hanging_arm(d, side, upper_mat, lower_mat, skin, cuff_mat=None):
    """An arm hanging relaxed at the doll's side (side = +1 left, -1 right), the hand open by the thigh; with cuff_mat,
    the sleeve is rolled up to just below the elbow"""
    s = (0.0, SHOULDER_Y * side, SHOULDER_Z)
    e = (0.01, 0.24 * side, 1.13)
    w = (0.04, 0.25 * side, 0.89)
    upper_arm(d, s, e, upper_mat)
    forearm(d, e, w, lower_mat)
    if cuff_mat:
        a = norm(sub(w, e))
        loft(d, sub(e, mul(a, 0.03)), add(e, mul(a, 0.035)), [(0.0, 0.048, 0.047), (0.5, 0.051, 0.050),
                                                               (1.0, 0.046, 0.044)], cuff_mat, cap0=False, cap1=False)
    # palm towards the thigh, fingers down and a little forward, the thumb at the front
    hand(d, w, (0.12, 0.0, -1.0), (1.0, 0.0, 0.0), (0.0, -side, 0.0), 1, 35.0, skin)


def chest_point(stations, z0, z1, y, z, clear):
    """A point on the front of a lofted body (see TORSO_STATIONS) at height z and across y, clear of it by clear"""
    f = (z - z0) / (z1 - z0)
    for (fa, ra, wa, oa), (fb, rb, wb, ob) in zip(stations, stations[1:]):
        if fa <= f <= fb:
            t = (f - fa) / (fb - fa)
            r, w, o = lerp(ra, rb, t), lerp(wa, wb, t), lerp(oa, ob, t)
            break
    else:
        r, w, o = stations[-1][1], stations[-1][2], stations[-1][3]
    x = r * math.sqrt(max(0.0, 1.0 - (y / w) ** 2)) + o
    return (x + clear, y, z)


# The hinges every doll has: the upper body turns at the waist, and the head on the neck, about the vertical (a
# positive angle turns them to the doll's left)
WAIST_HINGE = ((0.0, 0.0, 0.90), (0.0, 0.0, 1.90))
NECK_HINGE = ((0.0, 0.0, 1.50), (0.0, 0.0, 1.80))


def across(p):
    """A hinge across the body through p, pointing to the doll's right (-Y), as for the shoulders: a positive angle
    swings what hangs from it backwards, a negative one forwards"""
    return ((p[0], p[1] + 0.10, p[2]), (p[0], p[1] - 0.10, p[2]))


def write_description(name, parts, points):
    """parts: (name, parent or None, (hingePoint1, hingePoint2)), parents before their children"""
    lines = ['<?xml version="1.0" ?>',
             '<!-- Written by tools/generate_munecos.py - see source/PicaSim/Muneco.h. Metres, X forward, Y left, Z up, '
             'origin on the ground between the feet. -->',
             '<Muneco model="SystemData/Objects/Munecos/%s.ac">' % name]
    for part, parent, (hinge1, hinge2) in parts:
        lines.append('  <Part name="%s"%s hingePoint1X="%g" hingePoint1Y="%g" hingePoint1Z="%g" '
                     'hingePoint2X="%g" hingePoint2Y="%g" hingePoint2Z="%g" />'
                     % ((part, ' parent="%s"' % parent if parent else "") + hinge1 + hinge2))
    for point_name, point_part, p in points:
        lines.append('  <Point name="%s" part="%s" x="%g" y="%g" z="%g" />' % ((point_name, point_part) + p))
    lines.append('</Muneco>')
    path = os.path.join(OUT_DIR, name + ".xml")
    with open(path, "w", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print("wrote", path)


# ======================================================================================================================
# The falconer
# ======================================================================================================================
FIST = (0.35, SHOULDER_Y + 0.03, 1.19)            # centre of the gloved fist, held forward at chest height
PERCH = (FIST[0], FIST[1], FIST[2] + 0.05)        # where the falcon's talons grip: in the hollow on top of the fist
CETRERO_ELBOW = (0.03, SHOULDER_Y + 0.03, 1.13)

# The leather waistcoat over the shirt, as TORSO_STATIONS: about 1cm clear of the shirt all round (so they never
# flicker through each other even seen from far off), and drawn in over the top of the shoulders - the shirt's
# shoulders show through its armholes - rather than standing up square
WAISTCOAT_Z0, WAISTCOAT_Z1 = 0.95, 1.44
WAISTCOAT_STATIONS = [(0.0, 0.134, 0.196, 0.000), (0.28, 0.126, 0.186, 0.004), (0.55, 0.139, 0.203, 0.008),
                      (0.80, 0.137, 0.218, 0.006), (0.92, 0.130, 0.212, 0.002), (1.0, 0.118, 0.192, 0.000)]


def cetrero():
    d = Doll("Cetrero")

    d.obj("Cuerpo")
    shoes(d, "boots")
    legs(d, "breeches", BREECHES_STATIONS, 0.06, boots="boots", boot_top=0.44)
    # Belt and buckle
    cylinder(d, (0.0, 0.0, 0.90), (0.0, 0.0, 0.955), (0.129, 0.195), (0.130, 0.196), "strap", seg=BODY_SEG, caps=False)
    box(d, (0.131, 0.0, 0.928), (0.008, 0.03, 0.022), "buckle")
    # Hawking bag on the right hip, with its flap
    box(d, (0.03, -0.235, 0.84), (0.085, 0.04, 0.10), "bag")
    box(d, (0.03, -0.278, 0.895), (0.087, 0.005, 0.05), "strap")
    # Lure (feathered pad on a cord) hanging from the left of the belt
    cylinder(d, (0.06, 0.19, 0.92), (0.07, 0.235, 0.68), 0.006, 0.006, "cord", seg=6)
    box(d, (0.07, 0.24, 0.64), (0.045, 0.012, 0.04), "strap")
    for side in (1, -1):
        flat(d, [(0.07, 0.252, 0.66), (0.07 + 0.09 * side, 0.256, 0.62), (0.07 + 0.05 * side, 0.256, 0.60),
                 (0.07, 0.252, 0.62)], "feathers")

    d.obj("Tronco")
    torso(d, "shirt")
    neck(d)
    # The shirt's collar, standing up round the neck
    loft(d, (0.0, 0.0, 1.462), (0.0, 0.0, 1.515), [(0.0, 0.074, 0.084, -0.004), (1.0, 0.064, 0.070, 0.002)], "shirt",
         seg=BODY_SEG, cap0=False, cap1=False)
    loft(d, (0.0, 0.0, WAISTCOAT_Z0), (0.0, 0.0, WAISTCOAT_Z1), WAISTCOAT_STATIONS, "waistcoat", seg=BODY_SEG,
         arc=(24.0, 336.0))
    # The bag's strap, across the chest from the left shoulder down to the right hip, lying on the waistcoat
    strap = []
    for k in range(9):
        t = k / 8.0
        y, z = lerp(0.150, -0.175, t), lerp(1.425, 0.965, t)
        strap.append(chest_point(WAISTCOAT_STATIONS, WAISTCOAT_Z0, WAISTCOAT_Z1, y, z, 0.010))
    for a, b in zip(strap, strap[1:]):
        limb(d, a, b, 0.013, 0.013, "strap", seg=8)
    hanging_arm(d, -1, "shirt", "skin", "skin", cuff_mat="shirt")

    d.obj("Cabeza")
    head(d)
    hair(d, -15.0, 40.0, (100.0, 260.0))
    # A short beard round the jaw and chin, below the mouth (the moustache is painted on)
    hair(d, -86.0, -28.0, (-95.0, 95.0), grow=0.008, fade=(0.0, 14.0, 20.0))
    # Wide-brimmed felt hat: a brim curling up a little at the edge, a pinched crown and a leather band
    loft(d, (0.0, 0.0, 1.713), (0.0, 0.0, 1.725), [(0.0, 0.175, 0.170), (1.0, 0.175, 0.170)], "hat", seg=28)
    loft(d, (0.0, 0.0, 1.722), (0.0, 0.0, 1.83),
         [(0.0, 0.106, 0.096), (0.55, 0.103, 0.093), (0.85, 0.096, 0.086), (1.0, 0.082, 0.072)], "hat", seg=BODY_SEG)
    cylinder(d, (0.0, 0.0, 1.725), (0.0, 0.0, 1.752), (0.108, 0.098), (0.106, 0.096), "strap", seg=BODY_SEG, caps=False)

    # The left arm: upper arm down, gloved forearm reaching forward, fist up with a hollow along the top
    d.obj("BrazoIzq")
    s = (0.0, SHOULDER_Y, SHOULDER_Z)
    upper_arm(d, s, CETRERO_ELBOW, "shirt")
    d.obj("AntebrazoIzq")
    wrist = (FIST[0] - 0.06, FIST[1], FIST[2] - 0.005)
    # The glove: a long gauntlet over the forearm, flaring to a wide cuff
    loft(d, (0.07, FIST[1], 1.136), wrist, [(0.0, 0.068, 0.068), (0.35, 0.058, 0.058), (1.0, 0.049, 0.049)], "glove",
         seg=LIMB_SEG)
    forearm(d, CETRERO_ELBOW, wrist, "glove")
    ellipsoid(d, FIST, (0.058, 0.050, 0.046), "glove", seg=LIMB_SEG, rings=8)
    # Two ridges along the top of the fist (the knuckles and the thumb) leave the hollow where the talons grip
    for side in (1, -1):
        ellipsoid(d, (FIST[0], FIST[1] + 0.034 * side, FIST[2] + 0.044), (0.052, 0.014, 0.011), "glove", seg=10,
                  rings=6)
    d.write()

    # The arm swings at the shoulder (a positive angle lifts the forearm, which reaches forward), and the forearm bends
    # at the elbow (a positive angle lifts the fist)
    write_description("Cetrero",
                      [("Tronco", None, WAIST_HINGE), ("Cabeza", "Tronco", NECK_HINGE),
                       ("BrazoIzq", "Tronco", across((0.0, SHOULDER_Y, SHOULDER_Z))),
                       ("AntebrazoIzq", "BrazoIzq", across(CETRERO_ELBOW))],
                      [("Puno", "AntebrazoIzq", PERCH)])


# ======================================================================================================================
# The RC pilot
# ======================================================================================================================
PILOTO_ELBOW = (0.03, -SHOULDER_Y - 0.02, 1.72)
PILOTO_WRIST = (0.06, -SHOULDER_Y - 0.02, 1.99)
PALM = (0.105, -SHOULDER_Y - 0.02, 2.068)         # top of the raised right palm, where the aeroplane's belly rests


def piloto():
    d = Doll("Piloto")

    d.obj("Cuerpo")
    shoes(d, "trainers", "soles")
    # Jeans, the hems falling over the trainers
    legs(d, "jeans", JEANS_STATIONS, 0.035)

    d.obj("Cabeza")
    head(d)
    hair(d, -18.0, 35.0, (95.0, 265.0))
    # Baseball cap: the crown, a curved peak forward and the button on top
    ellipsoid(d, (0.0, 0.0, 1.69), (0.106, 0.096, 0.072), "cap", seg=BODY_SEG, rings=6, lat_min=0.0, lat_max=90.0)
    ellipsoid(d, (0.098, 0.0, 1.696), (0.082, 0.084, 0.008), "cap", seg=BODY_SEG, rings=4, lon=(-90.0, 90.0))
    ellipsoid(d, (0.0, 0.0, 1.762), (0.012, 0.012, 0.007), "cap", seg=10, rings=4)

    d.obj("Tronco")
    torso(d, "tshirt")
    neck(d)
    # The T-shirt's ribbed neckband, and its hem hanging loose over the top of the jeans, finished with a band
    loft(d, (0.0, 0.0, 1.478), (0.0, 0.0, 1.502), [(0.0, 0.070, 0.080, -0.004), (1.0, 0.066, 0.073, -0.002)],
         "tshirt_rib", seg=BODY_SEG, cap0=False, cap1=False)
    loft(d, (0.0, 0.0, 0.875), (0.0, 0.0, 0.985), [(0.0, 0.130, 0.198, 0.002), (1.0, 0.123, 0.190, 0.002)], "tshirt",
         seg=BODY_SEG, cap0=False, cap1=False)
    loft(d, (0.0, 0.0, 0.874), (0.0, 0.0, 0.898), [(0.0, 0.1315, 0.1995, 0.002), (1.0, 0.1305, 0.1985, 0.002)],
         "tshirt_rib", seg=BODY_SEG, cap0=False, cap1=False)
    # Left arm bent, the hand round the end of the transmitter, the thumb on its stick
    s = (0.0, SHOULDER_Y, SHOULDER_Z)
    elbow = (0.03, SHOULDER_Y + 0.02, 1.14)
    wrist = (0.262, 0.142, 1.112)
    sleeve(d, s, lerp3(s, elbow, 0.45), "tshirt", band="tshirt_rib")
    upper_arm(d, s, elbow, "skin")
    forearm(d, elbow, wrist, "skin")
    hand(d, wrist, (1.0, -0.12, 0.0), (0.0, 0.0, 1.0), (0.0, -1.0, 0.0), 1, 55.0)
    # The transmitter: a box with two gimbal sticks and an antenna, hanging on a neck strap
    tx = (0.33, 0.02, 1.13)
    box(d, tx, (0.055, 0.105, 0.045), "radio")
    for side in (1, -1):
        base = (tx[0] + 0.005, tx[1] + 0.052 * side, tx[2] + 0.045)
        cylinder(d, base, (base[0], base[1], base[2] + 0.006), 0.024, 0.022, "metal", seg=12)
        cylinder(d, base, (base[0] + 0.005, base[1], base[2] + 0.075), 0.005, 0.005, "metal", seg=8)
        ellipsoid(d, (base[0] + 0.005, base[1], base[2] + 0.08), (0.011, 0.011, 0.011), "radio", seg=8, rings=4)
    cylinder(d, (tx[0] - 0.04, tx[1] + 0.09, tx[2] + 0.04), (tx[0] - 0.07, tx[1] + 0.10, tx[2] + 0.25), 0.007, 0.004,
             "radio", seg=8)
    cylinder(d, (tx[0] - 0.04, tx[1], tx[2] + 0.045), (0.06, 0.0, 1.46), 0.006, 0.006, "lanyard", seg=6)

    # The right arm, raised overhead, the hand bent back with the palm up to hold the aeroplane
    d.obj("BrazoDer")
    s = mirror((0.0, SHOULDER_Y, SHOULDER_Z))
    sleeve(d, s, lerp3(s, PILOTO_ELBOW, 0.42), "tshirt", band="tshirt_rib")
    upper_arm(d, s, PILOTO_ELBOW, "skin")
    d.obj("AntebrazoDer")
    forearm(d, PILOTO_ELBOW, PILOTO_WRIST, "skin")
    d.obj("ManoDer")
    heel = (PILOTO_WRIST[0] + 0.004, PILOTO_WRIST[1], PILOTO_WRIST[2] + 0.055)
    limb(d, PILOTO_WRIST, heel, 0.024, 0.022, "skin", seg=12)
    hand(d, heel, (1.0, 0.0, 0.12), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0), -1, 25.0)
    d.write()

    # The raised arm swings at the shoulder, the forearm bends at the elbow and the hand at the wrist - a positive
    # angle backwards, a negative one forwards (the throw)
    write_description("Piloto",
                      [("Tronco", None, WAIST_HINGE), ("Cabeza", "Tronco", NECK_HINGE),
                       ("BrazoDer", "Tronco", across(mirror((0.0, SHOULDER_Y, SHOULDER_Z)))),
                       ("AntebrazoDer", "BrazoDer", across(PILOTO_ELBOW)),
                       ("ManoDer", "AntebrazoDer", across(PILOTO_WRIST))],
                      [("Mano", "ManoDer", PALM)])


if __name__ == "__main__":
    os.makedirs(OUT_DIR, exist_ok=True)
    cetrero()
    piloto()
