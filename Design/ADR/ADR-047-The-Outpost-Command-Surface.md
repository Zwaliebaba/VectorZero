# ADR-047 — The Outpost command surface

Status: accepted for this implementation, 9 December 2026. Task: Outpost UI/UX and visual experience improvement.

## Context

The planet screen permanently showed a build queue and a separate Events rail. The rail repeated
construction completions, research and the nearest completion again as "Next news". Empty Ships
panels also occupied space. These presentations all read the same seat reports, but made the
planet compete with several persistent panels.

The requested direction is a command surface with a dominant world, contextual actions and one
operational overview. D5 and ADR-009 still govern knowledge; ADR-029, ADR-031 and ADR-034 still
govern construction, research and orders. This change does not revise those mechanics.

## Decision

**Keep the existing interface and renderer.** The immediate-mode `NeuronClient::Ui`, `DrawList`,
Segoe UI/DirectWrite text and embedded D3D12 shaders remain the rendering path. There is no new
framework, runtime dependency, font or asset package. Procedural facility symbols and surface
lighting use the existing drawing primitives and planet shader.

**Keep reusable visual values in the interface kit.** `Ui.h` owns `DesignTokens` and `Theme`.
The palette now distinguishes interaction (steel blue), selection/construction (amber), operational
status (muted green) and actual danger/loss (muted red). Text and shape accompany status colour.
Physical sizes still pass through `ScreenMetrics` and the minimum target/text rules of ADR-008;
resolution names in ScreenPreview do not become hardcoded application layouts.

**Derive presentation from a snapshot.** `BaseFeed` still projects the seat's `PlaceView` into a
`BaseSnapshot`. The Operations rail reads its construction, research and ship queues, together
with reported decisions, transmissions and orders. Construction has no second UI queue and no
independent countdown clock. A progress fraction is derived from the reported start/end and the
snapshot's simulation time, clamped for drawing. Waiting entries remain waiting; an extrapolated
countdown is not confirmation of completion.

`PresentStore` in `TopBar` is another pure presentation helper. It formats quantity, capacity,
signed net change per simulation day, storage utilisation and warnings from a `GoodReading`.
Available-for-orders is stock above its reported reserve, clamped to zero. A near-capacity warning
is a presentation threshold, not a new simulation event or resource rule. Personnel is optional;
its count is the commitment of built **and queued** levels against housing, not a fictitious
assignment system. Remote values retain the report's age and are never presented as live.

**Keep interaction state separate.** A selected facility, an open sheet, rail collapse/paging and
keyboard focus are client presentation state. `SiteSheet` remains the context surface for costs,
prerequisites, benefits, queue progress and supported actions. `BaseOrders` remains the only route
from the screen to command execution. A visible affordance does not pay costs, complete a job or
create a ship itself. The server still validates an order when it arrives.

**Hover is presentation input.** `InputKind::Hover` is appended to the unsaved input enum. The
Win32 pointer path emits it only for an unpressed mouse, coalesces consecutive positions inside a
message-loop batch and clears it on leave/focus loss. Touch press and cancel also clear it. `Ui`
resolves hover against the previous frame's targets, including overlay covers, independently of
keyboard focus and activation. A stationary mouse is re-evaluated when targets change; only a
changed target requests an extra settling frame. No essential action depends on hover.

**Keep spatial information honest.** Outpost site anchors are stable schematic positions, as in
ADR-030; they are not reported latitudes and longitudes. The planet does not rotate beneath those
markers. Surface pads/lights are drawn for facilities that actually stand. No connection is drawn
without a modelled relationship, and no orbital spacecraft is invented from aggregate fleet counts.
Actual reported spacecraft trajectories remain visible on the System map.

## What it forecloses

- A second source of simulation state in a widget, animation or presentation cache.
- Direct client access to `GameLogic` or a change to the save/report format to decorate a screen.
- Always-visible duplicate construction panels and repeated "next news" cards.
- Personnel assignment, efficiency percentages, damage states or ship construction outside the
  existing Shipyard mechanics.
- A preview image being evidence of native D3D12 rendering or ARM64 device performance.

## Validation and limits

See [UIImprovementReview](../UIImprovementReview.md) for the actual verification results and
remaining device checks. ScreenPreview executes the real layout/input code over a fixture or a
real hosted run, but its font measurement and software shading remain approximations. Native
Debug x64/ARM64 builds, the real application smoke test, GPU timing and physical touch/pen
validation remain the Windows/device checks specified by AGENTS.md.
