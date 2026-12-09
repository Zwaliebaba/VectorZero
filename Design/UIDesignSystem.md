# UI design system

Implemented Outpost foundation, 9 December 2026. Engineering rationale:
[ADR-047](ADR/ADR-047-The-Outpost-Command-Surface.md). Wider visual rules:
[VisualDesign](VisualDesign.md). This document specifies presentation; gameplay remains
[GameDesign](GameDesign.md) and its accepted decisions.

## Shared tokens

`NeuronClient/Ui.h` owns `DesignTokens` and the semantic `Theme` consumed by screens. Prefer
`ui.Colors()` when drawing so a screen does not invent a local palette. Adopt shared properties
when changing a component; do not restyle unrelated components simply to use every token.

| Role | Token / Theme field | Value | Meaning |
|---|---|---|---|
| Canvas | `DEEP_SPACE` / `background` | `#0C141E` | Space and the quiet page ground |
| Surface | `SLATE_BLUE` / `panel` | `#182938` | Contextual surfaces |
| Primary text | `OFF_WHITE` / `text` | `#DCE5ED` | Names, stock and decisions |
| Supporting text | `mutedText` | `#ACBCCB` | Secondary labels; retained for legibility |
| Interaction | `STEEL_BLUE` / `accent` | `#8EB4CC` | Interactive elements and links |
| Pending / selection | `AMBER` / `needs` | `#D5B273` | Construction, attention and selected outlines |
| Operational | `MUTED_GREEN` / `operational` | `#79B5A0` | Positive net production and confirmed positive status |
| Danger | `MUTED_RED` / `warning` | `#D36767` | Threat, depleted stock, failure and actual loss |
| Standing orders | `standing` | neutral steel | Existing policy, distinct from an urgent decision |
| Communication | `motion` | steel blue | Orders and activity under way |
| Focus | `focus` | pale blue-white | Keyboard focus; distinct from selection |

Raised `#243B50` and pressed surfaces retain the existing contrast steps. These are interaction
states, not gradients. Dark `accentText` is used on filled steel-blue buttons. Selection also has
an outline, a warning has words or a triangle, and operational status is labelled; colour is never
the only indication of state.

Shared properties include panel padding (2.5 mm), compact gaps (1.5 mm), normal and selected
border widths (1 and 2 pixels), panel alpha (0.88), supporting/label/value type scale factors,
activity period and feedback duration. These presentation constants do not change simulation
rates, timings, deadlines or resource thresholds. Components may use content-specific dimensions
where a generic token would obscure their layout.

## Typography and physical scale

The game keeps Segoe UI through DirectWrite; the logo keeps the existing Vector:Zero wordmark.
Use `Ui::Body`, `Ui::Heading` and the established weight hierarchy. Body copy starts at a 3.5 mm
em. Short labels and metadata may use the explicit supporting scale, while actionable explanations
use readable body copy. Do not shrink all text to force a desktop panel onto a smaller display.

All physical spacing uses `Ui::Pixels` and `ScreenMetrics`. Touch targets remain at least 9 mm
through the kit even when the visible icon is smaller. EDID-derived density, bounded and never
below the Windows scale, is unchanged (ADR-008). The existing width-based size classes remain;
orientation and content determine whether a component is a column, strip or overlay.

## Resource indicators

`GameApp::TopBar` is shared by Outpost and System map. It receives a `PoolReading` and optional
`TopBarPersonnel`, never authoritative server state. `PresentStore(GoodReading)` returns the
presentation used by each resource:

- Stock and capacity from the report's integer tenths, without rounding away a fractional unit.
- Signed **net change per simulation day**, matching the existing rules, rather than an invented
  hourly production figure.
- A clamped utilisation fraction used only for the storage track.
- Available stock above the protected reserve, and an explicit full/near-limit/reserve/consumption
  status. Full means positive production is overflowing a capped store. Near-limit is a 90%
  presentation cue and does not schedule an event or change storage rules.

The three visual rows are label, stock/capacity and net change, with a thin utilisation track.
Where space is constrained, detail yields before stock and net rate. Fit text within each resource
block; full values and names remain available by activating it. Large numbers must not spill into
a neighbouring resource. Materials, propellant and optional personnel retain a consistent order.

Activate an indicator by touch, click or keyboard to open its explanation. Resource details state
stock, capacity, available-for-orders, protected reserve, net rate and condition. Local values say
"Live local stores". Remote values state their report time and age and explicitly say they are not
live. Do not extrapolate a remote report to imply present truth.

Personnel shows commitments against housing and how many remain available. Commitments include
queued levels (`BaseSnapshot::staffNeeded`, D98). The explanation names that fact and directs the
player to the existing Habitat mechanic. There is no manual assignment action or efficiency meter.

## Components and states

Unpressed mouse hover has its own restrained steel outline. `Ui::Hovered()` exposes the previous
frame's hit target for optional summaries; it does not select, activate or take keyboard focus.
Touch/press, pointer leave and cancel clear hover, and overlay covers block it. A selected entity
and keyboard focus retain their stronger, separate states. Essential information remains reachable
by selection or focus, with no hover-only actions.

Reuse `Ui::Area` for custom visual targets: it supplies pressed/focus outlines and activation.
Reuse `Ui::Popover` for details: it provides overlay hit blocking, outside-tap/Escape dismissal
and keyboard access. Contextual sheets use the existing command and refusal models; a disabled
action needs its concrete prerequisite or resource reason in readable text.

The facility type symbol survives construction, selection and other supported states. Dashed
free-site outlines, amber progress, selection outlines and queue position are separate layers.
Built facility footprints are schematic; they do not prove current operation or output. Markers do not invent inactive, damaged or critical states absent from the model.

The Operations rail is the overview of activity and the queues; the contextual sheet is where an
individual operation can be inspected or cancelled. This is a functional distinction, not a second
permanent copy of the queue. Collapse, page and selection state belong to the presentation.

## Animation and responsive rules

Resource values, countdowns and progress follow simulation snapshots. Ambient LIVE/activity
pulses use the existing wall-clock presentation seam and must not imply a new event or output
quantity. Avoid flashing, decorative motion or a constantly spinning world with fixed markers.

Keep the world dominant. Use compact status, content-bounded transparent operational surfaces,
collapsible panels and contextual overlays. Preserve the Outpost/System map navigation and per-view
context. On a smaller touch layout, stack navigation and resource rows, collapse routine information
and keep the main action accessible. Verify layouts using real renderer output where possible;
ScreenPreview results must retain their software-preview qualification.
