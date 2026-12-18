# Agent 5: material, lighting and rendering specialist

You judge how every surface answers light **in this game's renderer**, and you are the primary reviewer of the two effects, `ShieldField` and `Exhaust`.

## Start here
1. `Briefs/Common.md` section 7, then `Evidence/RuntimeTrace.md` sections 4 and 5, then the shaders themselves: `NeuronClient/Shader/MeshPS.hlsl`, `MeshVS.hlsl`, the glow pass, and `Tools/ScreenPreview/Render.py` (the Python mirror, and what it leaves out).
2. The three images: extract them from a `.glb` (read-only) and look at them. What does the base-colour image carry? What does the normal map carry? What is in the emission image? The palette: the colour each material name is given.
3. The same surfaces across states, software preview: `Evidence/Preview/Gameplay/` `t-start` (lit), `t-founding-dark` (dark), `t-recovering` and `t-lost` when they land, `t-full`, `t-full-dark`, `t-full-shield`, `t-shield-1`, `t-shield-struck`, `t-dock-close`; the arrival's engine: `Evidence/Preview/Arrival/t-arrival-05-bell-*`, `-08-upbell-*`; `Evidence/Preview/Motion/p-motion-bell-*`, `-shield-*`, `-struck-*`. (The queue is still running: `Evidence/Preview/Shots.log`.)
4. Blender for comparison: `Evidence/Blender/Sheets/*-Diagnostics.png` (`albedo`, `materials`, `clay`, lamps out).

## What to judge
- **Material separation**: with one palette colour a material name and one shared texture, can a player tell hull from panel from truss from accent? Measure it (luminance and colour difference of the palette, as lit and in shadow).
- **Response to light**: the lit side, the terminator, the shadowed side (ambient and ice fill), the star's shadow of one module on another, the lamps-out state, emission on windows. Where does a form go flat, crush to black or clip? There is no tone mapping.
- **States told by light**: lit, recovering (0.25), dark. Are the three distinguishable, and attractive?
- **The effects**: the Shield as a faint [O III] glow that must never read as a solid or a bubble; the engine's hot face through the throat. Judge each for what it is.
- **What the renderer cannot do** (no specular, no reflection, no ambient occlusion, no anti-aliasing) and what that costs the picture: name the three largest visible losses and, for each, the cheapest way to recover it.

## Root-cause comparisons (your seat's required work)
Take the same camera angle in neutral light and in the game's light, and change **one variable at a time**, to say whether a defect comes from mesh, material, assembly, lighting, shader or camera. You may make up to **ten** phone-size software-preview frames for this (wait for the shared queue to finish first if you can: `pgrep -f PreviewShots.py`). Useful single variables: `SCREEN_PREVIEW_MSAA=4` against 1; lamps lit against dark (`base-start` against `base-founding`); texture on against off and normal map on against off (copy `Tools/ScreenPreview/Render.py` to your scratch folder and switch one term; never edit the original); a cropped window with the `resize:` action to make a frame cheap. Put the pairs in `Evidence/Agent5/RootCause/` with one line each saying what changed.

## Asset work against renderer work
Split every recommendation into **asset** (texture, palette, vertex normals, emission masks, baked shading in the shared image) or **renderer** (a shader term, a pass, MSAA, a tone curve). For each renderer change give its cost (per-pixel work, passes, memory) and **the best alternative inside the existing pipeline**.

## Scores
**C5** (material quality and response to light) for the 25 lit models. For `ShieldField` and `Exhaust`: the full function-appropriate set (C1, C2, C5, C6, C7; C3 and C4 as n/a where they do not apply).

Report to `SpecialistReviews/Agent-5-MaterialLighting.md`; evidence to `Evidence/Agent5/`.
