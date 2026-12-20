# art/

Source and reference assets that the game does **not** load at runtime: layered originals (`.psd`, `.cdr`, `.pdn`),
high-resolution texture masters (`*2048.*`), `.tif`/`.dxf` exports, plans, reference photos and aerofoil diagrams,
plus old model variants that are no longer referenced.

The layout mirrors `data/SystemData/` (e.g. `art/Aeroplanes/MaxBee/` holds the sources for
`data/SystemData/Aeroplanes/MaxBee/`), so it is easy to find the originals for a runtime asset.

Nothing in here is installed or packaged. To use an asset in the game, export it into `data/SystemData/` and reference
it from the relevant XML or `.ac` file.

These files have the same licensing terms as the images and models under `data/` - see the licence notes in the
top-level README.
