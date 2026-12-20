#!/usr/bin/env python3
"""Builds the FalconryRC panorama, SystemData/Panoramas/RocrowMeadow, from the Meadow one: the same photographic sky and
ground, but with the hills along the horizon taken out (the photo's sky carries on down to a flat horizon) and a heightmap
that is level beyond ~150 m, so nothing rises on the horizon in the 3D world either. Pillow only (no numpy).

The Meadow panorama is left as it was - other scenery uses it. Files that don't change are copied byte for byte (git stores
them once). Usage:  python tools/generate_rocrow_panorama.py   (from the repository root)
"""
import array
import math
import os
import random
import shutil
import sys

from PIL import Image, ImageChops, ImageFilter

SRC = "data/SystemData/Panoramas/Meadow"
DST = "data/SystemData/Panoramas/RocrowMeadow"

SIDES = ["front", "left", "back", "right"]
# Rows, on the 1024-pixel faces of detail 1 (detail 2 is the same picture at twice the size, in 2 x 2 tiles of 1024)
FIRST_ROW = 300          # hills are looked for from here down
NEW_HORIZON = 488        # where the sky now meets the ground
GROUND_SURE = 500        # from here down the photo is ground, whatever it was above
HAZE_SKY = (188, 218, 238)   # the sky at the horizon (a pale hazy blue)
HAZE_MIX = 0.30          # how much of it the ground takes on at the horizon
JPEG_QUALITY = 92


def is_sky(p):
    r, g, b = p
    lum = 0.3 * r + 0.59 * g + 0.11 * b
    return ((b - r) >= 20 and lum >= 125) or min(r, g, b) >= 190


def smoothstep(t):
    t = max(0.0, min(1.0, t))
    return t * t * (3.0 - 2.0 * t)


def lerp3(a, b, t):
    return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t)


def load_face(detail, side):
    """The whole face as one image, whether it is one picture or 2 x 2 tiles"""
    folder = "%s/%d" % (SRC, detail)
    if detail == 1:
        return Image.open("%s/%s1.jpg" % (folder, side)).convert("RGB")
    face = Image.new("RGB", (2048, 2048))
    for index in range(4):
        tile = Image.open("%s/%s%d.jpg" % (folder, side, index + 1)).convert("RGB")
        face.paste(tile, ((index % 2) * 1024, (index // 2) * 1024))
    return face


def flatten_horizon(face, scale, rng):
    """Takes the hills out of the face: sky down to the new horizon, then ground. The sky where the hills were is filled in
    from the sky round it, smoothly (a normalised blur of what is left, wider and wider until it reaches far enough), and
    fades into the haze at the horizon - nothing mirrored or stretched, which made columns and arrow-shaped clouds"""
    width = face.size[0]
    px = face.load()
    first = FIRST_ROW * scale
    horizon = NEW_HORIZON * scale
    sure = GROUND_SURE * scale

    # Where the hills start, column by column (the first few rows in a row that aren't sky) ...
    tops = []
    for x in range(width):
        top = horizon
        run = 0
        for y in range(first, horizon):
            if is_sky(px[x, y]):
                run = 0
            else:
                run += 1
                if run >= 2 * scale:
                    top = y - run + 1
                    break
        tops.append(top)
    # ... taken as the median of the neighbours, so that a lone grey cloud above a hill doesn't make a column of fill
    # (narrow peaks the median leaves out are caught below, with anything else dark), less a margin for the soft edge
    window = 10 * scale
    margin = 3 * scale
    outline = []
    for x in range(width):
        near = sorted(tops[max(0, x - window):x + window + 1])
        outline.append(max(first, near[len(near) // 2] - margin))

    # What to paint over: below the outline, and anything dark left in the sky band (peaks, specks), a little widened
    band_top = max(0, first - 120 * scale)
    band_h = horizon - band_top
    band = face.crop((0, band_top, width, horizon))
    bpx = band.load()
    mask = Image.new("L", (width, band_h), 0)
    mpx = mask.load()
    for x in range(width):
        for y in range(outline[x] - band_top, band_h):
            mpx[x, y] = 255
        for y in range(first - band_top, outline[x] - band_top):
            r, g, b = bpx[x, y]
            if not is_sky((r, g, b)) and 0.3 * r + 0.59 * g + 0.11 * b < 150:
                mpx[x, y] = 255
    mask = mask.filter(ImageFilter.MaxFilter(2 * scale + 1 if scale > 1 else 3))
    # widened by as much as its edge is then softened, so the soft edge never lets the hill's own outline show through
    mask = mask.filter(ImageFilter.MaxFilter(10 * scale + 1))
    soft = mask.filter(ImageFilter.GaussianBlur(4 * scale))

    # The sky's own colour row by row (where it was never covered): it pales towards the horizon, and the fill follows it
    mpx = mask.load()
    row_ref = []
    for y in range(band_h):
        sr = sg = sb = 0.0
        n = 0
        for x in range(0, width, 2):
            if mpx[x, y] == 0:
                r, g, b = bpx[x, y]
                sr += r
                sg += g
                sb += b
                n += 1
        row_ref.append((sr / n, sg / n, sb / n) if n > width // 16 else None)
    for y in range(band_h - 2, -1, -1):
        if row_ref[y] is None:
            row_ref[y] = row_ref[y + 1] if row_ref[y + 1] is not None else HAZE_SKY
    if row_ref[band_h - 1] is None:
        row_ref[band_h - 1] = HAZE_SKY
    for y in range(1, band_h):
        if row_ref[y] is None:
            row_ref[y] = row_ref[y - 1]

    # Fill it from the sky that is left: blur(sky x known) / blur(known), at the smallest radius that reaches
    known = ImageChops.invert(mask)
    premult = ImageChops.multiply(band, Image.merge("RGB", (known, known, known)))
    levels = []
    for radius in (10 * scale, 32 * scale, 90 * scale):
        levels.append((premult.filter(ImageFilter.GaussianBlur(radius)).load(),
                       known.filter(ImageFilter.GaussianBlur(radius)).load()))
    spx = soft.load()
    haze_rows = 40 * scale
    for x in range(width):
        for y in range(band_h):
            a = spx[x, y]
            if a == 0:
                continue
            fill = None
            for bp, bw in levels:
                w = bw[x, y]
                if w >= 40:
                    c = bp[x, y]
                    fill = (c[0] * 255.0 / w, c[1] * 255.0 / w, c[2] * 255.0 / w)
                    break
            if fill is None:
                fill = row_ref[y]
            # mostly the sky's colour at that height, with a little of what is round about
            fill = lerp3(fill, row_ref[y], 0.35)
            # down at the horizon, the haze
            t = smoothstep((y - (band_h - haze_rows)) / float(haze_rows))
            fill = lerp3(fill, HAZE_SKY, 0.85 * t)
            orig = bpx[x, y]
            c = lerp3(orig, fill, a / 255.0)
            d = rng.uniform(-1.2, 1.2)
            bpx[x, y] = (int(max(0, min(255, c[0] + d))), int(max(0, min(255, c[1] + d))),
                         int(max(0, min(255, c[2] + d))))
    face.paste(band, (0, band_top))

    # The ground just below, the colour to carry up to the horizon: per column, blurred along it
    raw_ground = []
    for x in range(width):
        sr = sg = sb = 0.0
        n = 0
        for y in range(sure, sure + 6 * scale):
            r, g, b = px[x, y]
            sr += r
            sg += g
            sb += b
            n += 1
        raw_ground.append((sr / n, sg / n, sb / n))
    gr = 12 * scale
    ground_cols = []
    for x in range(width):
        lo, hi = max(0, x - gr), min(width, x + gr + 1)
        n = hi - lo
        ground_cols.append((sum(c[0] for c in raw_ground[lo:hi]) / n, sum(c[1] for c in raw_ground[lo:hi]) / n,
                            sum(c[2] for c in raw_ground[lo:hi]) / n))

    # Ground: far off, so no texture - the colour of the ground just below, hazier and hazier towards the horizon
    for x in range(width):
        c0 = ground_cols[x]
        haze = lerp3(c0, HAZE_SKY, HAZE_MIX)
        for y in range(horizon, sure):
            w = smoothstep((y - horizon) / float(sure - horizon))
            c = lerp3(haze, c0, w)
            d = rng.uniform(-2.0, 2.0) * w
            px[x, y] = (int(max(0, min(255, c[0] + d))), int(max(0, min(255, c[1] + d))),
                        int(max(0, min(255, c[2] + d))))
    return face


def save_face(face, detail, side):
    folder = "%s/%d" % (DST, detail)
    if detail == 1:
        face.save("%s/%s1.jpg" % (folder, side), quality=JPEG_QUALITY, optimize=True, subsampling=0)
    else:
        # Only the top two tiles change (everything above row 1024)
        for index in (0, 1):
            tile = face.crop((index * 1024, 0, index * 1024 + 1024, 1024))
            tile.save("%s/%s%d.jpg" % (folder, side, index + 1), quality=JPEG_QUALITY, optimize=True, subsampling=0)


def flatten_heightmap():
    """Meadow.raw: nx x nx 16-bit heights over minZ..maxZ. The same within `keep` metres of the pilot (the airstrip and its
    fence were set on them), blending to level ground beyond that: there is no photo of hills any more, and the heightmap
    is what aeroplanes collide with and what hides them behind it, so a hill left in it would be an invisible one"""
    nx, dx, min_z, max_z = 513, 5.0, 0.0, 100.0
    cam_x, cam_y = 1144.07, 993.478        # the pilot's place in the heightmap (Panorama.xml cameraPos)
    keep, flat = 60.0, 150.0
    data = array.array("H")
    with open(SRC + "/Meadow.raw", "rb") as f:
        data.frombytes(f.read())
    if sys.byteorder != "little":
        data.byteswap()
    assert len(data) == nx * nx
    half = 0.5 * (nx - 1) * dx
    # The height the ground is flattened to: the average within 50 m of the pilot
    total, count = 0.0, 0
    for j in range(nx):
        for i in range(nx):
            if math.hypot(i * dx - cam_x, j * dx - cam_y) < 50.0:
                total += data[j * nx + i]
                count += 1
    base = total / count
    out = array.array("H", data)
    for j in range(nx):
        for i in range(nx):
            r = math.hypot(i * dx - cam_x, j * dx - cam_y)
            w = smoothstep((r - keep) / (flat - keep))
            out[j * nx + i] = int(round(data[j * nx + i] * (1.0 - w) + base * w))
    if sys.byteorder != "little":
        out.byteswap()
    with open(DST + "/RocrowMeadow.raw", "wb") as f:
        f.write(out.tobytes())
    print("heightmap: base %.2f m, hills kept within %.0f m of the pilot, flat beyond %.0f m" % (
        min_z + base / 65535.0 * (max_z - min_z), keep, flat))


def main():
    rng = random.Random(7)
    if os.path.isdir(DST):
        shutil.rmtree(DST)
    shutil.copytree(SRC, DST)
    os.remove(DST + "/Meadow.raw")
    for detail in (1, 2):
        for side in SIDES:
            face = load_face(detail, side)
            flatten_horizon(face, 1 if detail == 1 else 2, rng)
            save_face(face, detail, side)
            print("detail %d %s done" % (detail, side))
    flatten_heightmap()
    xml_path = DST + "/Panorama.xml"
    with open(xml_path, "r", encoding="utf-8") as f:
        xml = f.read()
    xml = xml.replace("Panoramas/Meadow/Meadow.raw", "Panoramas/RocrowMeadow/RocrowMeadow.raw")
    with open(xml_path, "w", encoding="utf-8", newline="") as f:
        f.write(xml)


if __name__ == "__main__":
    main()
