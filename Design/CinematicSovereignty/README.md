# Cinematic Sovereignty — proposal

**Status: Proposed, 28 December 2026.** This package is a visual and interaction transformation proposal for Vector:Zero, not a new game design, an accepted ADR, or a second live plan. Source baseline: [main at 5f55f5a](https://github.com/Zwaliebaba/VectorZero/commit/5f55f5a047db3937e0be254bb778757405370890), after PR #354 (C-73). The current plans and decisions remain authoritative. No runtime code, assets used by the game, save schema, wire protocol, or existing design decisions are changed by this proposal.

## Goal

Make the player feel like the ruler of a real, persistent industrial space civilization. The world is the interface: a world-first station, an astronomical command map, a spatial industry workspace, and exceptionally clear time and knowledge semantics. AAA means coherent art direction, composition, tactile and accessible interaction, believable materials, continuity of perspective and measured performance, not a larger game or an engine migration.

The opening milestone is a **playable orbital station vertical slice on Cradle**, using existing game commands and owner's actual GLB modules. No mock buttons, fake counters or replacement simulation. First measure the just-merged rendering improvements, then decide what truly needs changing.

## The approved visual references for review

These are the three original generated concept images liked by the owner; they are not screenshots of the build, engineering specifications, or approval of all depicted features. The design documents explain what to preserve and what to omit.

| Reference | Intent |
| --- | --- |
| [Cradle Orbital Station](Concepts/CradleOrbitalStation.png) | Dramatic oblique station architecture over ice, restrained callouts, warm light and clear navigation |
| [Valen System Command Map](Concepts/ValenSystemCommandMap.png) | Deep-space composition, hierarchy, routes and selectable causal/intelligence layers |
| [Cradle Operations HUD](Concepts/CradleOperationsHud.png) | Geological fields and industrial equipment connected to an action workspace |

![Orbital station concept](Concepts/CradleOrbitalStation.png)

## Read in this order

1. [Art direction](ArtDirection.md) — visual grammar and concept-to-game translation.
2. [Source audit and renderer gaps](RendererGapAnalysis.md) — evidence from the current revision, ranked by benefit and risk.
3. [Technical architecture](TechnicalArchitecture.md) — existing seams and incremental extensions.
4. [UI framework](UIFramework.md) — responsive information architecture, screen specifications and command safety.
5. [Camera and interaction](CameraAndInteraction.md) — handoffs, picking, animation, motion access and time.
6. [Asset pipeline](AssetPipeline.md) — owner-editable GLB pipeline and reproducibility.
7. [Implementation roadmap](ImplementationRoadmap.md) — ordered, reversible slices and decision gates.
8. [Acceptance criteria](AcceptanceCriteria.md) — evidence, test matrix and provisional quantitative targets.
9. [Codex agent instructions](AgentInstructions.md) — implementation workflow, work packets, stop conditions.

## Authority and decisions

Read [AGENTS.md](../../AGENTS.md), [Design/README.md](../README.md), [GameDesign.md](../GameDesign.md), [UIDesignSystem.md](../UIDesignSystem.md), [Plan.md](../Plan.md), and relevant topic pages and ADRs first. D269/D270/D273 govern status and recording. Existing R14 (no third-party runtime dependencies), native ARM64 and x64, C++23, Windows SDK/D3D12, 9 mm touch targets, reliable seat-only knowledge, original content, and the one live plan all stand. The owner chooses any departure from an existing rule. Update its owning topic and plan, ADR with implementation, and decision log according to the existing process; do not silently give this package authority.

D403 removed geometry caps; do not reinstate one by stealth. The parts have carried textures since C-31 and D457 sets their budget. D453/D454 just enabled MSAA, lit rooms, depth-first and up to 64 lamps in reach. No assumption that these are missing. C-12 physical hardware checks and C-13 are still owed; prioritize the baseline and ask whether this transformation is before or after G0. Do not start a redesign that invalidates a live playtest or change its criteria.

## Non-goals

No faster-than-light effects presented as fact; no time controls; no tactical combat, inventory redesign, resource/production chains, station free layout, or extra gameplay. Do not move mines and ice works into orbit. No new framework, generic engine, or engine port. No third-party game content, copied UI, procedural filler structures that imply nonexistent assets, or obligatory films during repeat visits. Do not replace the game with a static image.

## Owner decisions requested before implementation

| Ref | Question | Recommendation |
| --- | --- | --- |
| CS-Q1 | When relative to C-12/C-13/G0? | Measure C-73 first; branch the slice; preserve gate unless owner decides otherwise. |
| CS-Q2 | Is the concept's broad horizontal silhouette a replacement for D303's spine? | Keep existing assembly in slice 1; approve an alternate art-only silhouette study separately. |
| CS-Q3 | May real textures and/or authored roughness be introduced? | Start without, measure visual benefit; approve measured texture/finish ADR only if worthwhile. |
| CS-Q4 | Should station overview hide more of the Operations rail and labels? | Keep access and current auto-open; approve focus mode experiments after usability tests. |
| CS-Q5 | Should map causal layers and ground terrain extend existing views? | Approve after station slice; preserve topology, no guessed data. |
| CS-Q6 | What are actual reference devices and quality goals? | Owner names Snapdragon X tablet and x64 desktop, default resolutions/power modes; use acceptance targets as proposals. |

**Answered by the owner on 28 December 2026:** CS-Q1, the first phase starts now, before the tablet's test (D455); CS-Q2, the station stays upright and the camera tilts (D455); CS-Q3, textures come in the first phase (D457). On 29 December 2026 they had every phase go in before the build cut, and answered CS-Q5 for the system map: its new look, with one causal layer, light travel time, behind a button that is off at first (D460, D461); and for the ground, which takes the slant of the concept with a side panel (D462). CS-Q4 and CS-Q6 are open. On 30 December 2026 the owner paused new visual work until the device runs and the first week have been read; of phase 5 only the performance measurements go on (D468; [Plan.md](../Plan.md), section 1).

**Review condition:** record explicit rulings on these questions in the appropriate live documents, not by treating this PR as acceptance of all proposed choices.
