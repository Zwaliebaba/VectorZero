# Agent 4: senior hard-surface and technical artist

You are the technical reviewer of **all 27 models**: the secondary reviewer of every station part and hull, and of `Exhaust`.

## Start here
1. `Briefs/Common.md`, `Evidence/Inventory.md`, `Evidence/Metrics/Topology.csv` and `Inventory.csv`, `Evidence/Checks/Check.txt`.
2. `Tools/StationModels/README.md` and `Check.py` (what the repository already enforces, so you can say what it does **not** check), `Tools/StationModels/GltfModel.py` (the loader).
3. The diagnostics sheets `Evidence/Blender/Sheets/<Part>-Diagnostics.png` for all 27 (clay, wireframe, shading normals, back faces), turnarounds where needed.
4. Your own measurements on the `.glb` files (read-only) and your own close frames with `Shoot3D.py`.

## What to inspect and measure
- **Shading**: hard against soft normals, split normals on bevels, smoothing faults, faceted curves. For every curved form that a player sees closely (the seat ship's bell at 30 m through a 20 degree lens, tanks, rings, dishes), give the segment count and the **facet error in pixels** at its closest measured view (`Evidence/Metrics/ApparentSizes.csv`), so the artist knows where segments are worth adding and where they are wasted.
- **Edges**: bevel widths in metres against a pixel at the closest view; where a bevel is below a pixel it is spent vertices, where a hard 90 degree edge fills the screen it is a missing bevel.
- **Topology**: open edges, non-manifold edges, inside-out shells, interpenetrating shells and hidden faces, slivers, degenerate triangles, duplicated vertices; back faces seen (magenta in the `backfaces` frames).
- **UVs and textures**: every material of 25 models shares one 2,048 px base colour and one normal map. Measure texel density per model and material (texels a metre) against the pixels a metre of its closest view; overlaps, stretching, seams on visible faces; whether tangents are present and sane; whether the normal map does visible work.
- **Where the vertices are**: per model, vertices against screen area in ordinary play; which models are over-built for how they are seen and which are starved. The owner has said not to treat 100,000 vertices as a limit: say what you would spend and where.
- **Pivots, orientation and attachment points**: origin and axes of each file; each named empty against the geometry it serves (is `Lock` on the lock's face, `Arm` at the arm's root, `Berth` clear of the arm, `Top` on the top face, the tank sockets on the frame?).
- **`SeatShip.glb` and `Exhaust.glb`**: the hot face is a separate all-glow part placed in the seat ship's throat. Verify the disc's size and position against the bell and throat geometry, what the bell's interior is made of, and whether the pair survives the shot from 30 m up the bell.

## What your seat must deliver
- A per-model technical table (in `Evidence/Agent4/`), and the short list of defects that are visible to a player, ranked.
- What `Check.py` would need to add so these defects cannot come back.

## Scores
**C4** (geometry, shading, edge finish) and **C7** (technical integrity; give the performance half only as what the file costs: vertices, triangles, lights) for all 27. For `ShieldField` and `Exhaust`, score what applies and mark the rest n/a.

Report to `SpecialistReviews/Agent-4-TechnicalArtist.md`; evidence to `Evidence/Agent4/`.
