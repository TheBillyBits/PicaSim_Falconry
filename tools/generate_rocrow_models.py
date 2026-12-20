#!/usr/bin/env python3
"""Generates the FalconryRC aeroplanes (run from the repository root):

  RocrowCrow     - a tailless, elevon-controlled flying wing shaped like a crow: black on top, pale grey underneath
                   so the pilot can tell which way up it is. Physics from the Electric Kato. Only its Aeroplane.xml
                   and settings are written here: its model and texture come from generate_rocrow_crow.py.
  RocrowCessna   - a Cessna-style high-wing trainer with tricycle undercarriage. Physics from the Jackdaw.
  RocrowLure     - a small bird-winged lure, towed behind the Cessna on a rope. Physics from the (unpowered) Kato.

Writes the .ac models and the Aeroplane.xml physics under data/SystemData/Aeroplanes, and the aeroplane settings under
data/SystemSettings. Models are built in the physics frame (X forward, Y left, Z up) and converted to AC3D axes
(x, y = up, z = back) on output.
"""
import math
import os
import re

DATA = os.path.join("data")
AEROPLANES = os.path.join(DATA, "SystemData", "Aeroplanes")
SETTINGS = os.path.join(DATA, "SystemSettings", "Aeroplane")
HIDDEN = os.path.join(DATA, "SystemSettings", "Hidden")


def ac(p):
    return (-p[1], p[2], -p[0])


class Model:
    def __init__(self, mats):
        self.mats = mats          # name -> rgb
        self.index = {n: i for i, n in enumerate(mats)}
        self.objs = {}
        self.cur = None

    def obj(self, name):
        self.cur = name
        self.objs.setdefault(name, ([], []))

    def poly(self, pts, mat, two_sided=True):
        verts, surfs = self.objs[self.cur]
        base = len(verts)
        verts.extend(ac(p) for p in pts)
        surfs.append((0x30 if two_sided else 0x10, self.index[mat], list(range(base, base + len(pts)))))

    def star(self, pts, mat):
        """Fills a star-shaped polygon (planform outlines) with a fan around its centroid"""
        cx = sum(p[0] for p in pts) / len(pts)
        cy = sum(p[1] for p in pts) / len(pts)
        cz = sum(p[2] for p in pts) / len(pts)
        c = (cx, cy, cz)
        for i in range(len(pts)):
            self.poly([c, pts[i], pts[(i + 1) % len(pts)]], mat)

    def panel(self, outline_xy, zt, zb, mat_top, mat_bot):
        """A thin two-sided panel: black top and pale bottom, heights from functions of (x, y)"""
        self.star([(x, y, zt(x, y)) for x, y in outline_xy], mat_top)
        self.star([(x, y, zb(x, y)) for x, y in outline_xy], mat_bot)

    def loft(self, stations, mat_top, mat_bot, zc=0.0, seg=12, power=1.0, mat_fn=None):
        """Rings along X. stations are (x, half_width, half_height[, centre_z]); power < 1 squares the section"""
        rings = []
        for st in stations:
            x, ry, rz = st[0], st[1], st[2]
            z0 = st[3] if len(st) > 3 else zc
            ring = []
            for k in range(seg):
                a = 2 * math.pi * k / seg
                s, c = math.sin(a), math.cos(a)
                ring.append((x, ry * math.copysign(abs(s) ** power, s), z0 + rz * math.copysign(abs(c) ** power, c)))
            rings.append(ring)
        for i in range(len(rings) - 1):
            for k in range(seg):
                k2 = (k + 1) % seg
                a, b, c, d = rings[i][k], rings[i][k2], rings[i + 1][k2], rings[i + 1][k]
                zmid = 0.25 * (a[2] + b[2] + c[2] + d[2])
                zref = 0.5 * (stations[i][3] if len(stations[i]) > 3 else zc) + 0.5 * (stations[i + 1][3] if len(stations[i + 1]) > 3 else zc)
                mat = mat_fn(0.5 * (a[0] + c[0]), zmid - zref) if mat_fn else (mat_top if zmid >= zref else mat_bot)
                if stations[i][1] == 0.0 and stations[i][2] == 0.0:
                    self.poly([a, c, d], mat)
                else:
                    self.poly([a, b, c, d], mat)

    def write(self, path):
        out = ["AC3Db"]
        for n, c in self.mats.items():
            out.append('MATERIAL "%s" rgb %g %g %g  amb 0.3 0.3 0.3  emis 0 0 0  spec 0.1 0.1 0.1  shi 32  trans 0' % ((n,) + tuple(c)))
        out += ["OBJECT world", "kids %d" % len(self.objs)]
        for name, (verts, surfs) in self.objs.items():
            out += ["OBJECT poly", 'name "%s"' % name, "crease 45.000000", "numvert %d" % len(verts)]
            out += ["%.6f %.6f %.6f" % v for v in verts]
            out.append("numsurf %d" % len(surfs))
            for flags, mat, idx in surfs:
                out += ["SURF 0x%02x" % flags, "mat %d" % mat, "refs %d" % len(idx)]
                out += ["%d 0 0" % i for i in idx]
            out.append("kids 0")
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", newline="\n") as f:
            f.write("\n".join(out) + "\n")
        print("wrote", path, {k: (len(v[0]), len(v[1])) for k, v in self.objs.items()})


def lerp(a, b, t):
    return a + (b - a) * t


# ======================================================================================================================
# The bird: used for the crow (with elevons and a propeller) and, in other colours, for the lure
# ======================================================================================================================
TE_PTS = [(-0.22, 0.03), (-0.24, 0.25), (-0.235, 0.40), (-0.20, 0.53)]      # trailing edge (x, y)
LE_PTS = [(0.10, 0.03), (0.075, 0.20), (0.01, 0.40), (-0.05, 0.55)]         # leading edge
ELEVON_HINGE = ((-0.15, 0.10), (-0.13, 0.52))                                # root, tip (x, y)
FINGER_TIPS = [(-0.02, 0.63), (-0.09, 0.645), (-0.16, 0.64), (-0.23, 0.62), (-0.29, 0.585)]


def te_x(y):
    for (x0, y0), (x1, y1) in zip(TE_PTS, TE_PTS[1:]):
        if y0 <= y <= y1:
            return lerp(x0, x1, (y - y0) / (y1 - y0))
    return TE_PTS[-1][0] if y > TE_PTS[-1][1] else TE_PTS[0][0]


def build_bird(m, top, bot, beak, with_elevons, with_prop):
    """top/bot: material names for the upper and lower surfaces"""
    def wz_top(x, y):
        return 0.004 + 0.006 * (1.0 - min(abs(y) / 0.7, 1.0))

    def wz_bot(x, y):
        return -0.004 - 0.003 * (1.0 - min(abs(y) / 0.7, 1.0))

    # Body: black on top, pale underneath. Beak and head are on the same rule so the pilot can read the attitude.
    m.obj("Body")
    stations = [
        (0.345, 0.0, 0.0), (0.30, 0.012, 0.016), (0.27, 0.030, 0.034), (0.22, 0.036, 0.040), (0.14, 0.032, 0.036),
        (0.06, 0.055, 0.058), (-0.03, 0.060, 0.058), (-0.10, 0.040, 0.040), (-0.16, 0.014, 0.014)]
    m.loft(stations, top, bot, seg=10,
           mat_fn=lambda x, dz: (beak if x > 0.29 else top) if dz >= 0 else (beak if x > 0.30 else bot))

    # Tail fan behind the (pusher) propeller
    tail = [(-0.15, 0.03), (-0.30, 0.09), (-0.44, 0.13), (-0.47, 0.08), (-0.47, -0.08), (-0.44, -0.13), (-0.30, -0.09),
            (-0.15, -0.03)]
    m.panel(tail, lambda x, y: -0.002, lambda x, y: -0.008, top, bot)

    # Wings, one object per side so they can be told apart; the elevons are separate objects so they can move
    for name, s in (("WingLeft", 1.0), ("WingRight", -1.0)):
        m.obj(name)
        outline = [(x, s * y) for x, y in LE_PTS] + [(x, s * y) for x, y in reversed(TE_PTS)]
        # the tip edge sits between the last leading- and trailing-edge points
        if s < 0:
            outline.reverse()
        m.panel(outline, wz_top, wz_bot, top, bot)
        # Primary feathers: five fingers fanning out from the tip edge
        (ex0, ey0), (ex1, ey1) = LE_PTS[-1], TE_PTS[-1]
        for i, tip in enumerate(FINGER_TIPS):
            b1 = (lerp(ex0, ex1, (i + 0.1) / 5), lerp(ey0, ey1, (i + 0.1) / 5))
            b2 = (lerp(ex0, ex1, (i + 0.9) / 5), lerp(ey0, ey1, (i + 0.9) / 5))
            finger = [(b1[0], s * b1[1]), (tip[0], s * tip[1]), (b2[0], s * b2[1])]
            m.panel(finger, lambda x, y: 0.003, lambda x, y: -0.004, top, bot)

    if with_elevons:
        (hx0, hy0), (hx1, hy1) = ELEVON_HINGE
        strip = [(hx0, hy0), (hx1, hy1), TE_PTS[3], TE_PTS[2], TE_PTS[1], (te_x(hy0), hy0)]
        for name, s in (("ElevonLeft", 1.0), ("ElevonRight", -1.0)):
            m.obj(name)
            outline = [(x, s * y) for x, y in strip]
            if s < 0:
                outline.reverse()
            m.panel(outline, lambda x, y: wz_top(x, y) + 0.002, lambda x, y: wz_bot(x, y) - 0.002, top, bot)

    if with_prop:
        m.obj("Propeller")
        for sgn in (1.0, -1.0):   # two blades along +/-Y
            m.poly([(-0.125, sgn * 0.010, -0.007), (-0.125, sgn * 0.085, -0.005), (-0.125, sgn * 0.085, 0.005),
                    (-0.125, sgn * 0.010, 0.007)], "prop")


def lure():
    mats = {"top": (0.42, 0.22, 0.10), "bottom": (0.95, 0.90, 0.78), "beak": (0.85, 0.15, 0.10), "prop": (0, 0, 0)}
    m = Model(mats)
    build_bird(m, "top", "bottom", "beak", False, False)
    m.write(os.path.join(AEROPLANES, "RocrowLure", "Lure.ac"))


# ======================================================================================================================
# Cessna-style trainer, in the Jackdaw's frame
# ======================================================================================================================
def wing_chord(y):
    return 0.27 - 0.06 * min(abs(y), 0.79) / 0.79


def wing_te(y):
    return 0.005 - wing_chord(y)


def wing_hinge_x(y):
    return 0.005 - 0.73 * wing_chord(y)


def wing_zc(y):
    return 0.0057 + 0.0556 * max(abs(y) - 0.085, 0.0)


def cessna():
    mats = {"white": (0.93, 0.93, 0.95), "red": (0.75, 0.10, 0.10), "blue": (0.10, 0.20, 0.55), "glass": (0.12, 0.16, 0.25),
            "grey": (0.45, 0.47, 0.50), "black": (0.06, 0.06, 0.07), "prop": (0.10, 0.10, 0.12)}
    m = Model(mats)

    # --- Fuselage: rounded-box section, deeper through the cabin, centre line rising to meet the tail
    m.obj("Body")
    stations = [
        (0.245, 0.040, 0.048, -0.075), (0.20, 0.052, 0.058, -0.075), (0.12, 0.060, 0.070, -0.074), (0.03, 0.064, 0.086, -0.072),
        (-0.10, 0.064, 0.090, -0.070), (-0.25, 0.052, 0.076, -0.066), (-0.45, 0.036, 0.055, -0.056),
        (-0.65, 0.022, 0.036, -0.048), (-0.84, 0.012, 0.022, -0.042)]

    def fuselage_mat(x, dz):
        if x > 0.13:
            return "red"                       # engine cowling
        if -0.21 < x < 0.06 and dz > 0.01:
            return "glass"                     # cabin windows
        if dz < -0.04:
            return "blue"                      # belly stripe
        return "white"

    m.loft(stations, "white", "blue", seg=14, power=0.6, mat_fn=fuselage_mat)

    # Wing struts and undercarriage
    for s in (1.0, -1.0):
        m.poly([(-0.085, s * 0.07, -0.115), (-0.115, s * 0.07, -0.115), (-0.115, s * 0.42, wing_zc(0.42) - 0.003),
                (-0.085, s * 0.42, wing_zc(0.42) - 0.003)], "grey")
        # main gear leg and wheel
        m.poly([(-0.145, s * 0.06, -0.12), (-0.175, s * 0.06, -0.12), (-0.175, s * 0.30, -0.34), (-0.145, s * 0.30, -0.34)], "grey")
        wheel = [(-0.16 + 0.05 * math.cos(2 * math.pi * k / 12), s * 0.31, -0.365 + 0.05 * math.sin(2 * math.pi * k / 12)) for k in range(12)]
        m.star(wheel, "black")
    m.poly([(0.19, 0.0, -0.11), (0.21, 0.0, -0.11), (0.21, 0.0, -0.23), (0.19, 0.0, -0.23)], "grey")
    m.star([(0.20 + 0.04 * math.cos(2 * math.pi * k / 12), 0.0, -0.245 + 0.04 * math.sin(2 * math.pi * k / 12)) for k in range(12)], "black")

    # --- Wing (front 73% of the chord) and ailerons (the rest), with the Jackdaw's 3 degrees of dihedral
    def wing_outline(front):
        ys = [0.0, 0.2, 0.4, 0.6, 0.79]
        if front:
            pts = [(0.005, y) for y in ys] + [(wing_hinge_x(y), y) for y in reversed(ys)]
        else:
            pts = [(wing_hinge_x(y), y) for y in ys] + [(wing_te(y), y) for y in reversed(ys)]
        return pts

    for name, front, s in (("Wing", True, 1.0), ("AileronLeft", False, 1.0), ("AileronRight", False, -1.0)):
        m.obj(name)
        sides = (1.0, -1.0) if name == "Wing" else (s,)
        for side in sides:
            outline = [(x, side * y) for x, y in wing_outline(front)]
            if side < 0:
                outline.reverse()
            zt = (lambda x, y: wing_zc(y) + 0.010) if front else (lambda x, y: wing_zc(y) + 0.006)
            zb = (lambda x, y: wing_zc(y) - 0.004)
            m.panel(outline, zt, zb, "white", "white")
            if front:
                # red wing tips
                tip = [(0.005, side * 0.72), (0.005, side * 0.79), (wing_hinge_x(0.79), side * 0.79), (wing_hinge_x(0.72), side * 0.72)]
                if side < 0:
                    tip.reverse()
                m.panel(tip, lambda x, y: wing_zc(y) + 0.011, lambda x, y: wing_zc(y) - 0.005, "red", "red")

    # --- Tailplane and elevator, fin and rudder
    m.obj("Tail")
    stab = [(-0.74, -0.30), (-0.74, 0.30), (-0.845, 0.30), (-0.845, -0.30)]
    m.panel(stab, lambda x, y: -0.024, lambda x, y: -0.034, "white", "white")
    m.obj("Elevator")
    elev = [(-0.845, -0.30), (-0.845, 0.30), (-0.88, 0.30), (-0.88, -0.30)]
    m.panel(elev, lambda x, y: -0.024, lambda x, y: -0.034, "white", "white")
    m.obj("Fin")
    m.poly([(-0.75, 0.0, -0.05), (-0.80, 0.0, 0.20), (-0.885, 0.0, 0.20), (-0.88, 0.0, -0.05)], "white")
    m.poly([(-0.80, 0.0, 0.20), (-0.885, 0.0, 0.20), (-0.89, 0.0, 0.17), (-0.795, 0.0, 0.17)], "blue")
    m.obj("Rudder")
    m.poly([(-0.88, 0.0, -0.05), (-0.885, 0.0, 0.20), (-0.945, 0.0, 0.20), (-0.93, 0.0, -0.05)], "white")
    m.poly([(-0.885, 0.0, 0.20), (-0.945, 0.0, 0.20), (-0.94, 0.0, 0.17), (-0.884, 0.0, 0.17)], "blue")

    # --- Propeller and spinner
    m.obj("Propeller")
    for sgn in (1.0, -1.0):
        m.poly([(0.2526, -0.012, -0.0761 + sgn * 0.020), (0.2526, 0.012, -0.0761 + sgn * 0.020),
                (0.2526, 0.008, -0.0761 + sgn * 0.114), (0.2526, -0.008, -0.0761 + sgn * 0.114)], "prop")
    spinner = [(0.2526, 0.022 * math.sin(2 * math.pi * k / 8), -0.0761 + 0.022 * math.cos(2 * math.pi * k / 8)) for k in range(8)]
    tipp = (0.29, 0.0, -0.0761)
    for k in range(8):
        m.poly([tipp, spinner[k], spinner[(k + 1) % 8]], "red")
    m.write(os.path.join(AEROPLANES, "RocrowCessna", "Cessna.ac"))


# ======================================================================================================================
# XML: physics copied from an existing aeroplane, with the graphics section rewritten
# ======================================================================================================================
def read(path):
    with open(path, encoding="utf8") as f:
        return f.read()


def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf8", newline="\n") as f:
        f.write(text)
    print("wrote", path)


def surface(name, source, mult, p1, p2, extra=""):
    return ('  <ControlSurface\n    name="%s"\n    source="%s"\n    angleMultiplier="%s"\n%s'
            '    hingePoint1X="%.5f"\n    hingePoint1Y="%.5f"\n    hingePoint1Z="%.5f"\n'
            '    hingePoint2X="%.5f"\n    hingePoint2Y="%.5f"\n    hingePoint2Z="%.5f"\n  />\n') % ((name, source, mult, extra) + tuple(p1) + tuple(p2))


def rewrite_graphics(xml, model_path, surfaces, comment, cull_back_faces=False):
    xml = re.sub(r"<ControlSurface.*?/>\s*", "", xml, flags=re.S)
    xml = re.sub(r'model3DS="[^"]*"', 'model3DS="%s"' % model_path, xml)
    xml = re.sub(r'cullBackFace="[^"]*"', 'cullBackFace="%s"' % ("true" if cull_back_faces else "false"), xml)
    xml = xml.replace("</Graphics>", "  <!-- %s -->\n%s</Graphics>" % (comment, "".join(surfaces)))
    return xml


def crow_xml():
    xml = read(os.path.join(AEROPLANES, "ElectricKato", "Aeroplane.xml"))
    xml = xml.replace("Electric Kato", "Rocrow Crow: a crow-shaped electric flying wing (Electric Kato physics)")
    (hx0, hy0), (hx1, hy1) = ELEVON_HINGE
    left = surface("ElevonLeft", "Left1", -1, ac((hx0, hy0, 0.0)), ac((hx1, hy1, 0.0)))
    right = surface("ElevonRight", "Right1", 1, ac((hx0, -hy0, 0.0)), ac((hx1, -hy1, 0.0)))
    prop = surface("Propeller", "Engine", 1, (0, 0, 0), (0, 0, 1))
    # its model is a closed shell, faces pointing outwards (see generate_rocrow_crow.py)
    xml = rewrite_graphics(xml, "SystemData/Aeroplanes/RocrowCrow/Crow.ac", [left, right, prop], "Elevons and the pusher propeller",
                           cull_back_faces=True)
    write(os.path.join(AEROPLANES, "RocrowCrow", "Aeroplane.xml"), xml)


def cessna_xml():
    xml = read(os.path.join(AEROPLANES, "Jackdaw", "Aeroplane.xml"))
    xml = xml.replace("Jackdaw - 4 channel powered plane", "Rocrow Cessna: a Cessna-style trainer (Jackdaw physics)")
    xml = xml.replace('render="true"\n      collide="false"', 'render="false"\n      collide="false"')   # hidden ballast

    # The Jackdaw's wheelRadius (1cm) is much smaller than the wheels actually drawn on the Cessna model
    # below (main wheels radius 0.05, nose wheel radius 0.04 - see the "wheel" star() calls in cessna()),
    # which left the drawn wheels sunk visibly below the ground. Match the physics radius to the model.
    xml = xml.replace('suspensionRestLength = "0.38"\n      wheelRadius = "0.01"', 'suspensionRestLength = "0.38"\n      wheelRadius = "0.05"')
    xml = xml.replace('suspensionRestLength = "0.27"\n      wheelRadius = "0.01"', 'suspensionRestLength = "0.27"\n      wheelRadius = "0.04"')

    # In FalconryRC's lure plane mode this Cessna also tows the lure on a rope from the moment it starts rolling (see
    # Aeroplane::LaunchAsTowedLure/AttachToTug), which the Jackdaw's engine was never tuned for. Give it
    # the same 30% power boost the AI tug convention uses elsewhere (mTugEngineScale in RocrowLure.xml).
    xml = xml.replace('maxTorque = "4.0"', 'maxTorque = "5.2"')
    y0, y1 = 0.085, 0.788
    zc0, zc1 = wing_zc(y0), wing_zc(y1)
    surfaces = [
        surface("AileronLeft", "Left2", -1, ac((wing_hinge_x(y0), y0, zc0)), ac((wing_hinge_x(y1), y1, zc1))),
        surface("AileronRight", "Right2", 1, ac((wing_hinge_x(y0), -y0, zc0)), ac((wing_hinge_x(y1), -y1, zc1))),
        surface("Elevator", "Tail", 1, ac((-0.845, 0.30, -0.029)), ac((-0.845, -0.30, -0.029))),
        surface("Rudder", "Fin", -1, ac((-0.88, 0.0, -0.05)), ac((-0.885, 0.0, 0.20))),
        surface("Propeller", "Engine", 1, (0, -0.0761, 1), (0, -0.0761, 0)),
    ]
    xml = rewrite_graphics(xml, "SystemData/Aeroplanes/RocrowCessna/Cessna.ac", surfaces, "Control surfaces and propeller")
    write(os.path.join(AEROPLANES, "RocrowCessna", "Aeroplane.xml"), xml)


def lure_xml():
    xml = read(os.path.join(AEROPLANES, "Kato", "Aeroplane.xml"))
    xml = xml.replace("Kato", "Rocrow Lure: a bird-winged lure towed on a rope (Kato physics)", 1)
    xml = rewrite_graphics(xml, "SystemData/Aeroplanes/RocrowLure/Lure.ac", [], "Static bird wings")
    write(os.path.join(AEROPLANES, "RocrowLure", "Aeroplane.xml"), xml)


def set_attr(xml, name, value):
    pat = r'(\b%s=")[^"]*(")' % re.escape(name)
    if re.search(pat, xml):
        return re.sub(pat, lambda mo: mo.group(1) + value + mo.group(2), xml, count=1)
    return xml.replace("<AeroplaneSettings", '<AeroplaneSettings\n %s="%s"' % (name, value), 1)


def settings_xml():
    # Crow
    xml = read(os.path.join(SETTINGS, "ElectricKato.xml"))
    for k, v in (("mName", "SystemData/Aeroplanes/RocrowCrow"), ("mThumbnail", "SystemSettings/Thumbnails/RocrowCrow.jpg"),
                 ("mTitle", "FalconryRC Crow"),
                 ("mInfo", "Tailless flying wing shaped like a crow: black on top, mid grey underneath."),
                 # launched in the air, high enough to have room to fly
                 ("mLaunchSpeed", "12"), ("mLaunchAngleUp", "0"), ("mLaunchUp", "15")):
        xml = set_attr(xml, k, v)
    write(os.path.join(SETTINGS, "RocrowCrow.xml"), xml)

    # Cessna: it tows the lure, which the falcon hunts
    xml = read(os.path.join(SETTINGS, "Jackdaw.xml"))
    for k, v in (("mName", "SystemData/Aeroplanes/RocrowCessna"), ("mThumbnail", "SystemSettings/Thumbnails/RocrowCessna.jpg"),
                 ("mTitle", "Lure Plane"),
                 ("mInfo", "Cessna trainer towing a bird-winged lure. The falcon goes for the lure."),
                 ("mLureName", "SystemSettings/Hidden/RocrowLure.xml"),
                 ("mPreferredController", "SystemSettings/Controller/TwoSticksWithThrottle.xml"),
                 # The Jackdaw's mLaunchOffsetUp (-0.24) was tuned for its 1cm wheelRadius; the Cessna's
                 # wheels are physically bigger (see cessna_xml()'s wheelRadius patch), so it rests ~4cm
                 # higher on its suspension. Raise the launch spawn height to match, or it spawns with its
                 # wheels clipped into the ground.
                 ("mLaunchOffsetUp", "-0.28"),
                 ):
        xml = set_attr(xml, k, v)
    write(os.path.join(SETTINGS, "RocrowCessna.xml"), xml)

    # Lure: not selectable (Hidden). Very strong rope so it never releases, and half-size.
    xml = read(os.path.join(SETTINGS, "Kato.xml"))
    for k, v in (("mName", "SystemData/Aeroplanes/RocrowLure"), ("mTitle", "FalconryRC Lure"),
                 ("mInfo", "Bird-winged lure towed by the Cessna."), ("mSizeScale", "0.5"),
                 ("mAeroTowRopeLength", "20.0"), ("mAeroTowRopeStrength", "1000"), ("mAeroTowRopeMassScale", "0.2")):
        xml = set_attr(xml, k, v)
    write(os.path.join(HIDDEN, "RocrowLure.xml"), xml)


if __name__ == "__main__":
    lure()
    cessna()
    crow_xml()
    cessna_xml()
    lure_xml()
    settings_xml()
