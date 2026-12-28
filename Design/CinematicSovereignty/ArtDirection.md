# Art direction — Cinematic Industrial Realism

**Proposed.** The visual references establish a target mood, not a literal set of controls.

## The identity

Austere, physically plausible, human-built industry at immense scale. Cold ice and void, metallic grey pressure vessels, dark trusses, sparse steel-blue markings and warm amber-lit interiors. A familiar project-specific silhouette with a reason for every module. Avoid saturated neon, oversized holographic frames, glossy toy surfaces, repeated texture noise, or decorative tactical widgets.

Keep the existing theme semantic roles in [UIDesignSystem.md](../UIDesignSystem.md): deep background #0C141E, panel #182938, text #DCE5ED, steel #8EB4CC, attention #D5B273, warning #DB7272, all clear #79B5A0, home #79D6E4. Champagne is decorative only. Use existing theme values rather than creating duplicate literals. In-world orange lamps are light, not an alert. Color never stands alone. Main headings may have more tracking; Segoe UI remains unless an owner-approved type change meets licensing, atlas, and legibility requirements. Use measured physical text size, not pixels from concept art.

## Composition, scale, light

- Design around the silhouette at gameplay distance, then mid-scale forms, then small details. A clean silhouette and contact shadows beat more greebles.
- Default station camera: elevated oblique three-quarter, enough breathing room around all built modules and space for the actual Operations rail/selected sheet. Keep the body recognizable beneath; don't hide its limb behind the station. Cradle is an airless, icy shell; avoid aerated blue atmosphere, terrestrial snow clouds, or unexplained exhaust.
- Keep far/night side readable without making it daylight. Sun direction from Valen, cold bounce from ice, window lamps measured in the existing light model. Controlled highlight shoulder; no giant glow halos washing out labels. Do not treat image saturation as a lighting mandate.
- Use scale cues from actual pressure hulls, berths, railings, ribs, insulation seams, antennas and engine bells. No animated crew, cranes, freight or independent craft unless an actual game state supports them; static details can be visual architecture only.
- Compose a calm screen differently from a selected module or an incident. The station is not a permanent advertising screenshot: normal navigation must fit the whole playable base.

## Concept 1 — Cradle orbital station

![Cradle orbital station](Concepts/CradleOrbitalStation.png)

**Transfer:** world-first composition; strongly differentiated industrial parts; asymmetric sun and lamp lighting; tight, short labels with leader lines; dark header; restrained selected callout; planned/active work visible in geometry and queue. Render actual station position/mesh rather than use the PNG as a backdrop.

**Adapt:** the concept's wide ring/gantry and ship deck are not the current D303 spire. The existing family order (keel, free collars, then Depot, Shipyard, Habitat, Dock, Command, Lab, Array) and sockets remain in the first slice. Work on one module silhouette and camera, not an entire redesign of assembly. Later compare an alternative with identical module IDs, levels, footprint semantics and berths, and ask owner before changing D303/D296. Docked ships belong to existing berths, not arbitrary landing pads; assembly has no free placement. Lab shows real research, Shipyard actual queue or parts, Array existing looks/pointing. Replace the depicted orbital refinery with Mine/Ice works on the body or a legitimate station module. Power is a cap for the ground, not a stock.

**Reject:** rendered 24.8k/7.1k/3.9k/12.6k stocks, per-hour economy, invented refinery and propulsion technology, extra global tabs and time manipulation. Timers use the game's computed dates. Steel action colors, amber attention, never amber simply because a build is progressing.

## Concept 2 — Valen system command map

![Valen system map](Concepts/ValenSystemCommandMap.png)

**Transfer:** strong foreground-to-background hierarchy, subdued orbital lines, selected body ring, dark compact tags, direct map interactions, discrete view layers. Show light-delay scale and age independently of ship time; mark the seat's location. Route rendering follows the actual flight, including turnover, and remains distinguishable from signals.

**Adapt:** the concept is a composition, not Valen's true geography. Hollin is the primary, not an asteroid; Cradle and Veil are moons, Tessaly Reach is not a gas giant merely because the image depicts one. Respect current positions, actual body size rule and continuous map. Unseen bodies/ships and counts are not revealed by art. Only use ring distances from the seat, not from the star unless explicitly labelled. Optional Causality layer: selected time interval at speed of light, explicit distance/time legend, separate observed age, no suggestion of a hard sensor range. Intelligence uses four track states (held, on rails, bounded, lost), not new probability cones.

**Reject:** arbitrary 36 min horizon, guessed counts of unknown objects, fabricated routes, paused/fast forward clock, fixed live planet views and arbitrary asteroid belts. Always distinguish received fact from inferred route.

## Concept 3 — Cradle industrial operations

![Cradle operations HUD](Concepts/CradleOperationsHud.png)

**Transfer:** visually obvious relationship between the foot, fields, installed works, richness and power; readable selected field, geological overlay; overhead-to-oblique terrain composition, lighter UI outside selected workspace.

**Adapt:** preserve the current 12-field model and field IDs, a field's reading and age, ore/ice, the Array's shared looks, and existing power cost. A stylized generated terrain is scenery, not new geology. Use existing field positions and model-space coordinates; heat tint is a field's last reading, not an interpolated current deposit map. At Array level 1 show qualitative richness; exact numbers only when reported. Later add actual works geometry using the existing module kind/site and status. Foot links express power relationship, not newly discovered transport routes.

**Reject:** nickel/iron/alloy economy, megawatts/tonnage/reserve life, arbitrary efficiency, run queue for mines, persistent extra logistics screens, survey coverage percentages, new deposits, pressure domes and moving untracked ships. Use the existing five run choices, current eligibility/refusal and authoritative cost/finish, not sliders that invent arbitrary goods.

## Stage-based visual language

| Game state | World treatment | Text |
| --- | --- | --- |
| Free site | dark collar / dashed selectable outline | Free site |
| Planned | same geometry, restrained dashed indicator | Queued |
| Building | existing frame and task progress | Ends [time] |
| Operational | normal model and prescribed lights | Module / level |
| Idle or output lost | state-driven reduced/off lighting where specified | Run ended / output lost reason |
| Far reported | existing dated fade and silhouette | As of [time], source if available |
| Not heard | outline only when the seat has that known subject | Not heard since [time] |
| Pending order | steel, separate signal marker | Sent / awaiting confirmation |
| Actual warning | warning shape and text | Existing situation wording |

Natural sky backdrop is procedural and sparse; no new background artwork in the runtime. Avoid adding continuous decorative animation that defeats redraw-on-demand. Use existing Sound design and original sound assets only; no new sound is required to prove the orbital slice.

## Art review checklist

Compare identical scene, camera subject and time at each review: starting Cradle, later Command growth, selected Lab/Shipyard, night, stale colony, narrow tablet. Is the station recognizable? Are all built modules true? Is scale credible? Does the selected control visibly attach to the intended site? Does information remain legible on white ice, dark sky and glare? Do details survive at normal distance? Does the screen look like the same game as the map and ground? Document differences against concepts rather than mechanically copying pixels. Sign off on current-build captures, not offline beauty renders alone.
