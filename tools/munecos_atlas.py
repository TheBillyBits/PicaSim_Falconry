"""Texture atlas layout shared by generate_munecos.py (which maps the dolls' models onto it) and
generate_munecos_texture.py (which paints it).

Each doll has its own 2048x2048 atlas, a 4x4 grid of 512-pixel tiles, one tile per material (cloth, leather, skin...)
except the face, which spans two tiles. A tile holds 1m x 1m of its material, so everything has the same texel density
(512 per metre - sharp enough for the intro's closest shots, where the dolls fill a good part of the
screen); a surface bigger than that is scaled down to fit. A small inset keeps texture filtering from bleeding
in from the neighbouring tile.

The face tile is the head's own map, by longitude and latitude: the front of the face (longitude 0) is in the middle,
the seam at the back of the head at the left and right edges, the crown at the top and the chin/neck at the bottom.
"""

ATLAS = 2048
TILE = 512
INSET = 12           # pixels kept clear round the edge of each tile
TILE_METRES = 1.0    # a tile holds this much of its material across and down

# material -> (column, row, width in tiles)
LAYOUTS = {
    "Cetrero": {
        "face": (0, 0, 2), "skin": (2, 0, 1), "hair": (3, 0, 1),
        "hat": (0, 1, 1), "shirt": (1, 1, 1), "waistcoat": (2, 1, 1), "strap": (3, 1, 1),
        "breeches": (0, 2, 1), "boots": (1, 2, 1), "glove": (2, 2, 1), "bag": (3, 2, 1),
        "buckle": (0, 3, 1), "cord": (1, 3, 1), "feathers": (2, 3, 1),
    },
    "Piloto": {
        "face": (0, 0, 2), "skin": (2, 0, 1), "hair": (3, 0, 1),
        "cap": (0, 1, 1), "tshirt": (1, 1, 1), "jeans": (2, 1, 1), "belt": (3, 1, 1),
        "trainers": (0, 2, 1), "soles": (1, 2, 1), "radio": (2, 2, 1), "metal": (3, 2, 1),
        "lanyard": (0, 3, 1), "tshirt_rib": (1, 3, 1),
    },
}


def tile_rect(doll, material):
    """The tile's pixel rectangle (x0, y0, x1, y1), y down from the top of the image"""
    col, row, width = LAYOUTS[doll][material]
    return col * TILE, row * TILE, (col + width) * TILE, (row + 1) * TILE


def uv(doll, material, s, t):
    """(s, t), each 0..1 across the tile's usable area from its left/top edge, to AC3D texture coordinates. PicaSim
    flips V when it loads a model (see RenderModel), so AC3D's v runs up from the bottom of the image."""
    x0, y0, x1, y1 = tile_rect(doll, material)
    s = min(max(s, 0.0), 1.0)
    t = min(max(t, 0.0), 1.0)
    x = x0 + INSET + s * (x1 - x0 - 2 * INSET)
    y = y0 + INSET + t * (y1 - y0 - 2 * INSET)
    return x / ATLAS, 1.0 - y / ATLAS


def uv_metres(doll, material, s, t):
    """As uv, but with s and t in metres of the material from the tile's top-left corner"""
    return uv(doll, material, s / TILE_METRES, t / TILE_METRES)
