# ADR-089 — The arriving ship's materials

Status: **draft for device review.** Implemented on 21 December 2026 for the introduction material pass (D360, D402, ADR-073).

## Context

In the view astern at 74 seconds, a rectangular plate seam ran across each round tank end. Pipework, paint and the lip of the engine returned the same diffuse light. The owner asked for more distinct finishes and black heat wear around the engine, with the Space Shuttle as a visual reference.

## Decision

Keep the shared palette and the existing light sources. Give solid mesh instances an optional highlight flag in the high half of the light count word. ArrivalScreen sets it on the seat's ship, including after contact. StationInstances also sets it on the assembled station. The wreck, luminous face and plume do not receive it. No new draw or shadow pass is needed.

MeshPS uses the camera position already in the scene and reflects the view about the mapped normal. The paint has a low broad highlight, the dark lining a softer return, and metal and glass a narrower one. The light's contribution is weighted by its existing incidence, visibility and falloff. The planet has a soft limb. The dark metal's peak falls with its base colour. The preview uses the same response, including local reflections when lamp shadows are enabled. The illuminated cells and their heating and cooling times remain the glow pass's.

The wear is permanent. SeatShipMaterials.py in Tools/StationModels/Edits records the edit from the fitted D402 ship. Its two 1024-square images are embedded in SeatShip.glb. The upper rows retain the hull markings, with the collar in a spare tile. The lower half holds the domes and nozzle. The dome uses a mirrored local axis on the opposite side to keep heat staining inboard. The bell carries a periodic pattern round the circumference and a separate strip across the lip. Its ribs and hoops share the wear. Only the hull reads the extra normal map. The truss reads the same colour sheet and samples white away from the bell. The lettering tool recognises this layout by the image name.

## Cost and verification

The edit compares the position and normal of every indexed corner on the two changed primitives. The model checker reports 95,836 vertices and 108,936 triangles across all 28 parts, with no dropped faces. MakeExhaust.py --check reproduces the existing exhaust and plume. The number of distinct embedded images rose from three to five. The two additional RGBA8 mip chains take about 10.7 MiB of texel data together before device alignment, calculated by summing all levels from 1024 through 1. Frame time and total GPU allocation remain unmeasured.

Compare hardware frames at 20, 66, 74, 97, 110 and 118 seconds. Look for the collar edge and pale tank ends, lettering, the ribs behind the orange reflection and a dark lining after cooldown. The initial check used an Adreno X1-85 at 2878 by 1918 and repeated the 74 and 110 second views at 780 by 1688. MeshParityTests also compares a lit surface with and without highlights, moves the eye and removes the light. ArrivalTests checks which instances receive the flag.

## What this forecloses

This pass leaves global exposure, the station palette and the imported glTF roughness and metal factors alone. The highlights are art-directed per material. There is no simulation of damage or deposits accumulating during the burn. The revised ship asset also appears when docked in normal play, where the extra reflections were off until D455.

## Extension to the station, 21 December 2026

The station uses the same finish response in the arrival and in play. Its eye comes from the base camera even when no Shield is present. The preview and the light bench share the station assembly. The star and the planet can reflect while a module has no power. The glass, lamp and interior emission still obey the existing power sequence. The Shield keeps its own rendering. The ships added after assembly take the same finish since D455 (ADR-072), but for a siege's raiders.

Command's broad slopes carry replaceable plates with recessed louvres. The long faces of the keel and collars use wrapped jackets, with blue-grey bands and dark breaks between modules. The two lock sleeves have graphite contact cuffs, scuffed rails and a narrow exposed edge. This is docking wear. It adds no engine damage to the station.

StationMaterials.py in Tools/StationModels/Edits records the edit of six parts. It reuses the cladding coordinates on the Command core, decks and roof and the Dock arms. It unwraps the lock sleeves and spire sections on other tiles and verifies positions and normals in triangle order. The six parts share the same colour and relief images by content. Together these add another pair of 1024-square mip chains. The checker reports 95,842 vertices, 108,936 triangles, no dropped triangles, 77 lights and seven distinct images. The six extra vertices separate UVs at the seams.

Check Command and the docking sleeve before activation at 57 and 103 seconds, then compare the lit base at the start and a week on. At the first pass these views were rendered on the Adreno X1-85 at 2878 by 1918. The dark windows should stay dark until activation. Verify the power climb, labels and the air lock markings on the normal camera as well as at close range.
