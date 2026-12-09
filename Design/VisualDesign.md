# Vector:Zero — Visual design

The universe is the primary interaction surface. Screens should read as restrained military command tools: the map or planetary body establishes place, compact overlays expose decisions, and a selection reveals detail. This extends the existing Segoe UI typography, Vector:Zero mark and procedural graphics. Terra Invicta, Homeworld 2 and NEBULOUS: Fleet Command inform hierarchy and spatial awareness; no external interface or asset is copied.

## Semantic colour and hierarchy

Use the shared palette and properties in [UIDesignSystem.md](UIDesignSystem.md). Space is deep blue-black, surfaces slate, primary information off-white and interaction steel blue. Amber marks pending construction, attention and selected outlines. Muted green marks positive production and live local knowledge; red is reserved for an actual threat, loss or depletion. State also needs a word, silhouette, outline or icon. A blue marker alone cannot prove a facility is working.

Keep backgrounds local to readable content. Operations cards float over space without a full-height backing. Contextual sheets may be opaque enough to read. Prefer one-pixel rules, short headings, normal body text and a measured weight hierarchy. Avoid decorative HUD brackets, oversized controls, bright edge glows, gradients and persistent empty panels.

## Bodies and infrastructure

The native `PlanetPS.hlsl` material shader remains seeded procedural geometry with the existing body basis and star-facing light. The improvement adds restrained tangent relief, diffuse falloff and a clearer terminator. The software renderer mirrors those changes, but is an approximation of the native pipeline.

Cradle is an airless ice shell with reddish lineae and chaos terrain. It has no blue atmospheric shell, clouds or open ocean. Other bodies retain their established material families. The System map and Outpost use the same star direction. Body positions, flights, orbital paths and their timing remain the simulation's.

Facility placement is a stable schematic layout, not latitude and longitude supplied by the world model. A built facility receives small procedural pads at the same anchor as its tactical icon. These pads and steady lights indicate a reported built structure; they do not prove current production, connectivity or electricity supply. Free sites and unfinished facilities receive no fictional buildings. No roads or resource networks are drawn because no such relationships exist in the model.

A free-spinning globe would break this schematic relationship. Planet spin is therefore not introduced. Known spacecraft continue to move on actual trajectories in the System map; the Outpost does not manufacture an orbital fleet to suggest activity.

## Facility symbols and overlays

`BaseArt::DrawFacilityMarker` combines a type silhouette and its existing internal sign:

| Type | Silhouette / sign |
|---|---|
| Command | Hexagon and command core |
| Mine, Ice works, Shipyard | Industrial diamond with the distinct existing type sign |
| Depot | Storage box |
| Habitat | Habitation dome |
| Lab, Array, Dock | Distinct existing type sign within the functional marker family |
| Shield | Shield silhouette retaining the energy-dome sign |
| Free site | Low contrast dashed ring and plus |

Selection adds an amber outer outline. Active construction adds an amber progress track and a gently breathing head. A waiting job shows its queue position, without active progress. The type sign survives all of these states. An unbuilt Shield stays muted and occupies no build site. Damage, inactive-output and critical-facility markers remain unsupported until reports contain those states.

## Motion and cost

Motion must explain a source: countdowns and progress follow reported simulation times; map ships follow known trajectories; the live-source dot and construction head are presentation pulses. Atmospheric pulses never imply extra production or a new operation. The existing wake/idle policy stops continuous redraw after inactivity. There is no flashing or full-screen motion.

The improvement adds no textures, meshes, art dependency, pipeline or render-target format. Infrastructure uses a small bounded number of existing line/rectangle primitives per built facility. Material relief adds two noise samples per shaded pixel. Native GPU time and Windows ARM64 performance must be measured before calling the visual pass performance-accepted.

See [UIImprovementReview.md](UIImprovementReview.md) for validation evidence and remaining work.
