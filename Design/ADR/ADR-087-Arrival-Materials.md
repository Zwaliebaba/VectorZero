# ADR-087 — The arriving ship's materials

Status: **draft for device review.** Implemented on 21 December 2026 for the introduction material pass (D360, D402, ADR-073).

## Context

In the view astern at 74 seconds, a rectangular plate seam ran across each round tank end. Pipework, paint and the lip of the engine returned the same diffuse light. The owner asked for more distinct finishes and black heat wear around the engine, with the Space Shuttle as a visual reference.

## Decision

Keep the shared palette and the existing light sources. Give solid mesh instances an optional highlight flag in the high half of the light count word. ArrivalScreen sets it only on the seat's ship, including after contact. The wreck, station, luminous face and plume do not receive it. No new draw or shadow pass is needed.

MeshPS uses the camera position already in the scene and reflects the view about the mapped normal. The paint has a low broad highlight, the dark lining a softer return, and metal and glass a narrower one. The light's contribution is weighted by its existing incidence, visibility and falloff. The planet has a soft limb. The dark metal's peak falls with its base colour. The preview uses the same response, including local reflections when lamp shadows are enabled. The illuminated cells and their heating and cooling times remain the glow pass's.

The wear is permanent. SeatShipMaterials.py in Tools/StationModels/Edits records the edit from the fitted D402 ship. Its two 1024-square images are embedded in SeatShip.glb. The upper rows retain the hull markings, with the collar in a spare tile. The lower half holds the domes and nozzle. The dome uses a mirrored local axis on the opposite side to keep heat staining inboard. The bell carries a periodic pattern round the circumference and a separate strip across the lip. Its ribs and hoops share the wear. Only the hull reads the extra normal map. The truss reads the same colour sheet and samples white away from the bell. The lettering tool recognises this layout by the image name.

## Cost and verification

The edit compares the position and normal of every indexed corner on the two changed primitives. The model checker reports 95,836 vertices and 108,936 triangles across all 28 parts, with no dropped faces. MakeExhaust.py --check reproduces the existing exhaust and plume. The number of distinct embedded images rose from three to five. The two additional RGBA8 mip chains take about 10.7 MiB of texel data together before device alignment, calculated by summing all levels from 1024 through 1. Frame time and total GPU allocation remain unmeasured.

Compare hardware frames at 20, 66, 74, 97, 110 and 118 seconds. Look for the collar edge and pale tank ends, lettering, the ribs behind the orange reflection and a dark lining after cooldown. The initial check used an Adreno X1-85 at 2878 by 1918 and repeated the 74 and 110 second views at 780 by 1688. MeshParityTests also compares a lit surface with and without highlights, moves the eye and removes the light. ArrivalTests checks which instance receives the flag.

## What this forecloses

This pass leaves global exposure, the station palette and the imported glTF roughness and metal factors alone. The highlights are art-directed per material. There is no simulation of damage or deposits accumulating during the burn. The revised ship asset also appears when docked in normal play, where the extra reflections are off.
