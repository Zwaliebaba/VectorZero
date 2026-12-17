# Vector:Zero System Map redesign

**Proposed.** Reusable Codex implementation prompt. This document does not change the approved design or the work plan.

## Run later

Open the VectorZero repository in Codex. For the closest visual match, attach the original System Map screenshot and the proposed redesign showing **Survey Marrow** at the top of Operations. The written brief below also works without the images.

Choose **GPT-6.3 Astra with High reasoning** if available. Use Extra High for the rendering plan and HLSL work. **GPT-6.2 Sol with Extra High reasoning** is the fallback. These are preferences, not requirements.

Send this instruction in a new session.

> Read Design/SystemMapRedesignPrompt.md and execute the implementation prompt through the final report. Use the attached images if present. Start by capturing the current System Map.

## Implementation prompt

Act as a game art director, UI designer and senior C++23 / Direct3D 12 engineer. Implement the System Map redesign in the existing Vector:Zero game. Work in small, verifiable stages. The goal is a polished, playable orbital navigation screen where the player can find home, understand the local system and identify the next decision at a glance.

### Establish the baseline

1. Read [AGENTS.md](../AGENTS.md), [the design guide](README.md), [the System Map rules](Game/System-Map.md), [the UI design system](UIDesignSystem.md) and the relevant [engineering decisions](ADR/). Inspect the current implementation before choosing changes. Follow the repository's rules for branches, design decisions and ADRs. If a proposal conflicts with an approved rule, isolate the decision for the owner and continue independent work.
2. Trace the map, shared header, Operations panel and planet rendering. Start with `GameApp/SystemView.cpp`, `GameApp/ChamberlainRail.cpp`, `NeuronClient/Shader/PlanetPS.hlsl` and `NeuronClient/Shader/BackdropPS.hlsl`. Check where shared changes could affect the Outpost.
3. Build through `VectorZero.slnx`. Launch the x64 game and capture a reproducible view of Hollin, Cradle and Veil with Operations open. Record the viewport, display scaling, camera pose and game state. Also capture a wider view and a tablet-size layout. Keep the same conditions for comparisons.
4. Compare the baseline with the supplied redesign. If no redesign is attached, use the visual brief below. The historical [desktop](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/D200/3-hollin-group-desktop.png) and [phone](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/D200/4-hollin-group-phone.png) mockups show earlier approved compositions. Keep the live simulation authoritative for positions, distances, lighting, resource counts, orders and deadlines.

### Visual brief

Use the visual language of a precision orbital chart. Give the planets natural texture and depth. Keep the interface quiet and easy to scan. In a wide landscape view, aim for a slim header, roughly three quarters of the width for the map and one quarter for Operations. Adapt to the available space and physical touch targets. Preserve the existing continuous camera, orbital geometry and body scaling.

Use the shared theme tokens. Aim for midnight navy surfaces, ivory primary text, muted blue-grey secondary text, restrained champagne gold accents, cyan ownership cues and muted red threats. Pair colour with an icon, label or shape. Avoid decorative grids, heavy borders and widespread glow.

### Implement in six stages

1. **Planet rendering.** Make Hollin the visual anchor. Break up its smooth stripes with cream, ochre and taupe cloud belts, fine turbulent edges and a copper storm on the visible day side where orientation permits. Refine the transition into shadow and the thin, sunlit atmospheric rim. Give Cradle fine fractures in pale ice and Veil a rusty, cratered surface. Keep textures anchored to each body as the camera turns. Scale detail with projected size and check shader cost.
2. **Space and light.** Add depth with faint, irregular teal and violet dust against near-black space. Vary star brightness and retain quiet areas for labels. Keep stars stable during motion. Preserve Valen's directional light, edge cue and the visibility of faint orbital lines.
3. **Navigation.** Give Cradle a small home glyph and a cyan broken ring visually distinct from selection. Use fine orbital arcs, short leaders and clear names above quieter distance and light-time readings. Keep off-screen directions to Marrow and Tessaly Reach legible and selectable. Group zoom, Recenter and Legend controls where permitted. Keep the scale readable. Exercise pan, tilt, turn, zoom, selection and the Outpost transition.
4. **Header and typography.** Refine the Vector:Zero mark, active tab, resource meters, day and time. Align numeric columns, units and rates. Give the system name, group name and body labels distinct sizes and weights. Use consistent line icons and preserve keyboard hints, focus indicators, contrast and touch areas. Check both screens that share the header.
5. **Operations.** Give urgent alerts first priority. In the calm example, feature one suggested action titled “Survey Marrow” with flight duration, arrival time and “Review flight”. Route it through the existing survey hint and ship destination flow. Reviewing must never dispatch a ship. Show open offers with benefits, costs and expiry, followed by active work and a quieter activity log. Preserve access to details and all existing actions. Test empty, busy, urgent and long-text states. Show a recommendation only when the game supplies one.
6. **Motion and polish.** Refine existing camera transitions, label fades and interaction feedback. Keep motion subtle and respect existing motion settings. Check for shimmer, abrupt transitions, overlapping labels and input lag. Preserve the player's camera pose and the distinction between home, selection and hover.

### Verify after every stage

Build and launch the actual Direct3D 12 application. Capture the same scenes, compare them side by side with the baseline and target, identify the largest visible mismatch, correct it and capture again. Check readability and interaction as well as appearance. Keep captures outside the source tree unless the repository calls for recorded evidence.

Use [ScreenPreview](../Tools/ScreenPreview/README.md) and `Tools/ScreenPreview/MapMetrics.py` for repeatable layout and map checks where supported. Identify previews separately from GPU captures. If hardware or tools are unavailable, run the remaining checks and state exactly which comparisons are pending.

- Preserve gameplay, simulation, timing, input bindings and accessibility. Never bake the reference image into the game or hard-code the example state.
- Keep the existing MSBuild, Direct3D 12 and shader compilation paths. Follow the dependency and content rules. Avoid unrelated refactoring.
- Add or update focused regression tests. Run the required repository checks and test suites. Build Debug for x64 and ARM64 through the solution. Verify touch and performance on native ARM64 hardware before claiming device support.
- Compare frame times under matching conditions where measurable. Report the device, configuration, resolution and measurements. Do not infer ARM64 performance from x64.

### Final report

Provide before-and-after captures, the changes by stage, the checks and platforms actually run, any remaining visual differences, and any decisions still needed from the owner. Distinguish built, launched, visually inspected and device-tested results.
