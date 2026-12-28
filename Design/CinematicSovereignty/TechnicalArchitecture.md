# Technical architecture

**Proposed, incremental.** Keep the existing C++23 Win32/MSBuild solution and dependency graph (ADR-001). The project uses MsQuic as approved, native x64/ARM64 and D3D12 SDK; there is no mandate to migrate networking, window system, host or engine. Follow AGENTS R9, R12, R14, R16. The owner must approve engineering decisions via ADR where appropriate.

## Layering and contracts

```text
GameLogic / host / persistence (unchanged; no renderer access)
             | existing reports/orders and seat view
GameApp: Client -> RunHost -> SeatFeed / SeatOrders
             | BaseFeed, BaseModel, KnownSystem, SeatReading
             | BaseSnapshot, GroundView, MapTransit
GameApp: SystemScreen + BaseScreen + GroundSheet
             | view intent, known states, sheets, orders
             | BaseStation PlanStation, SystemScene, MapLabels
NeuronClient: PerspectiveCamera, DrawList, Ui, Layout, TextSystem
             | mesh instances, lights, graphics and UI commands
NeuronClient: Renderer, MeshPipeline, GraphicsDevice, SwapChain
             | D3D12 command queue, fences, resources, present
```

This diagram is conceptual; the actual client dependency restriction is enforced by CheckProjectFiles.py. GameApp never includes GameLogic; renderer never knows module kinds, body IDs, player or rule names. Reuse BaseSnapshot, GroundView, SeatFeed/Orders and existing CommonLogic read types. Avoid a second parallel gameplay/view model. A display-only adapter may flatten snapshots into render instances and anchors if it is pure and demonstrates a second caller; it contains no newly calculated economy, visibility or policy.

### Data flow per frame

1. Client reads one seat feed and simulation clock through RunHost; system/colony snapshots are consistent for a frame. Do not retain borrowed pointers across a refresh.
2. Screen prepares current view from that feed: stable body/site/ship ID, known status, report time/source where supplied, eligible action/offer/refusal. Preserve unknown as unknown; don't substitute zero.
3. Compute a scene plan via existing PlanStation or system scene. Resolve named part anchors and bounds; only convert double coordinates to float after subtracting camera-relative origin. Station scale is local metres; map retains double-relative anchors.
4. Model camera and selected subject with monotonic *presentation* time only. Simulation time does not change with transition, frame rate or pause/minimize. Consume and route input once, not twice during handoff.
5. Build DrawList world passes and then UI overlays using screen metrics; collision placement/hit geometry is shared. UI action activates the existing sheet and submits via the existing callback, not a direct change to authoritative state.
6. Re-read eligibility on confirmation; create exactly one order with correct origin; display local submission, then acknowledgement as the feed permits. On failure retain current state, refusal and reasonable focus.
7. Record Renderer/MeshPipeline draw commands, present; arm next redraw only if input, relevant simulation/time change or ongoing visual transition warrants it.

## Extension seams (illustrative names, not mandatory classes)

| Concern | Existing owner | Proposed change |
| --- | --- | --- |
| Station composition | GameApp/BaseStation, BaseScreen | Small pure presentation helper for camera-safe bounds, selected anchors, view modes. Reuse existing plan and assemblies. |
| Map and navigation | GameApp/SystemScreen, SystemCamera, SystemScene, SystemZoom | Reuse existing view intent and handoff; optional shared transition math extracted only after 2 callers. |
| UI kit | NeuronClient/Ui, Layout, TextSystem, DesignTokens | Add/reuse generic callout, compact work item, status/timeline only as justified. Game wording belongs to GameApp. |
| Surface | GameApp/GroundSheet, BaseModel::GroundView | Optional texture/terrain visualization keeps existing field placements and actions. |
| Lighting | NeuronClient/MeshPipeline, MeshLights, MeshStarShadow, MeshPS | Existing path default. Optional finish/HDR experiments isolated with dev flags, feature checks and parity. |
| Asset library | ModelTable, GltfModel, GameData/Models, Tools/StationModels | Compatible owner-editable GLBs; no automatic seed overwrite; props/nodes checked. |
| Evidence | FrameStats, StartupTimeline, PixMarkers, ScreenPreview | Add captures only for new capabilities; native WARP and physical ARM64 checks are distinct. |

## Rendering sequence

Keep the drawlist and blend semantics. The station normally renders backdrop/planet via existing shaders, cached shadow maps (invalidate on actual model/light changes), optional depth prepass, lit meshes with appropriate depth, resolve when MSAA is supported, glow/labels/sheets in correct order. Inspect current sequence rather than assume a generic frame graph. If HDR experiment is authorized: allocate float scene target of compatible feature support, preserve MSAA/depth and format compatibility, resolve before appropriate glow/grade composition, tone map to SDR exactly once, composite text & UI in its established sRGB pipeline so UI white and semantic colors do not drift; validate clipping, alpha, resize/minimize, shadow reuse and fallback. HDR10 output is not required. Never couple quality option to gameplay.

Resource ownership: use existing RAII and fence discipline; target lifetime across resize; avoid allocating textures/PSOs every frame; no unbounded per-part GPU descriptors, no unapproved allocator. Use typed validated material look data; if roughness approval, update C++ loader, model table, shader constant/structured layout, Python reader/checker, preview mirror, and parity fixtures together. Keep exact default for assets without new data. No arbitrary extension, binary asset format or descriptor binding assumption.

## Security / rules preserved

CommonLogic supplies rules and formatting, GameApp reads known values. No alternate truth service even for local debug fixture code in shipping screens. A snapshot of a remote base is frozen to received state, including lights, modules and ships; it may be artistically faded per D93, never animated into a current confirmed state. Predicted own travel and signal times are explicitly estimated, derived from received plans; all hidden entities absent. Display time labels distinguish observed/reported, sent, delivered (known or expected), confirmed and next news. Use existing tracks (held/on rails/bounded/lost) and not-new-if-unknown tests. Far governors still receive policy; no site orders on governed colony. World, save, wire, clock, AI and economies unchanged, including station runs, power, parts, field drift, researching unlocked options, 24-hour floor and quiet hours.

## Migration strategy

Same executable, same existing save. Dev-only comparison path if owner approves; no duplicate game code or permanent parallel UI. Each slice compiles with same project graph, passes existing tests and leaves default game playable. If a render capability fails on tablet, fall back visually (existing MSAA fallback, simpler finish, fewer *decorative* samples only after quality ruling) without losing actual labels or state. Do not reduce reach of legitimate lamps or remove approved effects by default without owner decision. Rollback by reverting a bounded commit; any accepted preference migration is isolated from universe save. Keep current arrival film, settings and save/quit semantics.
