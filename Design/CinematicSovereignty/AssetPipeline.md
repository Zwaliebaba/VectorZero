# Asset pipeline — owner editable, native and measurable

Use existing GameData/Models assets and Tools/StationModels. No purchases, third-party packages or copied assets; all additions original or owner supplied with explicit rights. Concept PNGs in Concepts are docs-only and not runtime textures, nor usable as production model geometry.

## Source and deliverable contract

| Stage | Contract |
| --- | --- |
| Brief | Part name, in-game role, silhouette at gameplay scale, socket/berth requirements, light use, material family; actual base station plan. |
| Model | Owner edits current GLB; maintain existing naming and dimensions; archive changes with diff/preview. Avoid baked visible labels. |
| Materials | Seven exact material names hull, panel, glass, lamp, truss, accent, glow. Six shared palette factors within current checker tolerance 1/1000; use approved factors. |
| Geometry | Current glTF 2 binary loader, 52-byte vertex; UV0/tangent rules as implemented; keep winding, scale, transforms, normal correctness and relevant bounds. No speculative loader/format expansions. |
| Attachment | Match Top/socket names and berths, PartNames.py / NeuronClient/StationParts.h, existing plan and real berth occupancy. Preserve local transforms. |
| Lighting | Named valid point/spot lights only; no glTF directional light; sun remains scene authority. Avoid visual light pretending a gameplay power state. |
| Validate | Run existing Tools/StationModels/Check.py and TestCheck.py using repo-documented invocation; run Render.py for preview. Compare actual station assembled in game. |
| Deliver | Native x64 and ARM64 build/preview, measured before/after GPU/CPU, asset provenance and owner review. |

Do not run Seed scripts over owner-edited assets. Check documented generator outputs only when explicitly necessary, e.g. MakeExhaust.py if owner edits engine bells. Never bulk replace GLBs. Existing D303 assembly: keel, collar, Depot, Shipyard, Habitat, Dock, Command, Lab, Array (per current rules), on-surface mine/ice and separate Shield. The concept's ring silhouette is inspiration only. First improve composition of actual parts, preserve spire and exact fit. Docked ships must occupy real berths; do not add decorative traffic. Review part silhouettes at target screenshot and tablet overview distance, close-up only when useful. Model topology decisions remain owner-owned under existing D403; no fixed triangle or vertex caps.

## Material finish ladder

1. Baseline C-73 with actual lighting/MSAA/depth and owner meshes as-is. Correct model normals, scale or visual inconsistency only after evidence and approval.
2. Tune approved existing material factors and authored geometry for restrained contrast, panel/edge readability, reflective quality and modular identity. D360 spec finish and C-68 roughness remain owner decisions; not a new PBR implementation.
3. If owner approves measured gap under D452, test one representative part with embedded PNGs through existing loader: base color/emission sRGB, normal linear, UV0, max 2048 side, supported slots; no JPEG/WebP/Draco/KTX2 etc. Check memory, draw, upload, shader cost and sample appearance before broader introduction. Avoid baking lighting; keep detail visible at intended scale. Roll back optional texture experiment if cost/gain misses target. Texture-free assets remain supported.
4. Only if proven and approved, extend the toolchain for additional material/render capabilities in dedicated ADR and patch.

No new asset compiler unless actual gap exists. Record asset file hash, source/provenance, changed sockets/materials/lights, preview scenarios, checker outputs, runtime resource statistics. Compare under same camera and light; no postprocessed screenshots presented as runtime. Assets that differ aesthetically but do not improve readability are not required. The initial package commits only original references under Design, no GameData modification.
