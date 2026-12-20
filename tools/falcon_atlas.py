"""
Layout of the falcon's texture atlas, data/SystemData/Aeroplanes/Falcon/Falcon-Feathers.png (2048x1024), shared by
generate_falcon_texture_image.py (which paints it) and generate_falcon_model.py (which maps Falcon.ac onto it).

The top half holds the individual feather sprites, with transparent backgrounds (the model shader's alpha cutout
cuts them out). The bottom half holds the opaque plumage panels. Keeping the two apart, with an opaque filler band
in between, stops the mipmaps from blending transparency into the edges of the opaque panels.
"""

ATLAS_W, ATLAS_H = 2048, 1024

# name: (x0, y0, x1, y1) in image pixels, origin at the top left
REGIONS = {
    # Feather sprites: the quill (base) at the left (s = 0), the tip at the right (s = 1), the shaft along the middle
    "primary_upper":   (0, 0, 1024, 128),
    "primary_under":   (0, 128, 1024, 256),
    "secondary_upper": (1024, 0, 1536, 128),
    "secondary_under": (1024, 128, 1536, 256),
    "tail_upper":      (1536, 0, 2048, 128),
    "tail_under":      (1536, 128, 2048, 256),
    # Opaque plumage panels
    "back":            (0, 512, 512, 768),     # upperparts, seen from above: s = front to back, t = right to left
    "wing_upper":      (512, 512, 1024, 768),  # upper wing coverts: s = root to tip, t = leading to trailing edge
    "wing_under":      (1024, 512, 1536, 768), # under wing coverts: as wing_upper
    "breast":          (1536, 512, 2048, 768), # underparts, seen from below: s = front to back, t = right to left
    "head":            (0, 768, 512, 1024),    # head, seen from the side: s = front to back, t = top to bottom
    "yellow":          (512, 768, 768, 1024),  # cere, eye-ring, legs and toes
    "beak":            (768, 768, 1024, 1024), # s = base to tip
    "eye":             (1024, 768, 1280, 1024),
    "talon":           (1280, 768, 1536, 1024),
}

FEATHER_REGIONS = [name for name in REGIONS if name.split("_")[0] in ("primary", "secondary", "tail")]

# How far opaque panel lookups are kept in from the panel's edges, so mipmapping never blends in the next panel
PANEL_INSET = 0.02


def uv(region, s, t):
    """Maps (s, t), each 0..1 across the region from its left/top edge, to AC3D texture coordinates. PicaSim flips V
    when it loads a model (see RenderModel), so AC3D's v runs up from the bottom of the image."""
    x0, y0, x1, y1 = REGIONS[region]
    if region not in FEATHER_REGIONS:
        s = min(max(s, PANEL_INSET), 1.0 - PANEL_INSET)
        t = min(max(t, PANEL_INSET), 1.0 - PANEL_INSET)
    x = x0 + s * (x1 - x0)
    y = y0 + t * (y1 - y0)
    return x / ATLAS_W, 1.0 - y / ATLAS_H
