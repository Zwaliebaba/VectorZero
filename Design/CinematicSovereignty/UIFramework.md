# UI framework — world-first operations

Status: proposed; existing UIDesignSystem.md remains normative. The priority is to use the native UI/DrawList, DirectWrite, screen metrics, hit regions and existing interaction state. This is not a request for a web overlay, ImGui, a new UI package, or an alternate command bus.

## Composition

At wide sizes, use a compact location/knowledge strip at top, a world viewport as the dominant surface, the existing Operations rail to the right, and selection-dependent actions near the lower safe edge. Use whitespace and a restrained grade, not decorative chrome. The world should remain independently legible with the UI hidden in a developer capture. Do not remove essential commands. Rail width and state follow D440: if the remaining world is under 120 mm use a sheet; fold state persists. Attention can open the rail as now; normal offers are not urgent. Use the existing screen size classes (under 180 mm one pane, up to 290 mm two, wider three; desktop pointer >250 mm). Measure physical mm at actual DPI; not fixed 1920x1080 pixels. Keep 9 mm usable targets including spacing, 3.5 mm body text, existing documented exceptions for map marks; no hover required.

| Layer | Content/behaviour |
| --- | --- |
| World | Actual rendered objects, depth and lighting; no fake counters; every selectable part has its existing stable ID. |
| Annotation | Sparse anchors for selected or important objects; thin leader lines terminate at visible geometry; collision solve in stable order; occlusion and stacking rules. |
| Context | Name, location, local/remote knowledge, age, status; distinction between current estimate, last report and unknown. |
| Action | Available actions based on existing callbacks/model; tap reveals available actions; preview/submit through SeatOrders; validation, pending and outcome states separate. |
| Attention | Current alerts, orders and events, grouped with existing semantics; only existing attention policy can auto-open. |
| Navigation | Existing screen destinations and back path, keyboard/pointer and touch-equivalent; no navigation to invented game features. |

Use theme roles: background #0C141E, panel #182938, accent #8EB4CC, warning #DB7272, need #D5B273, positive #79B5A0, home #79D6E4, text #DCE5ED. Proposed surface treatment: subdued opacity and subtle top highlight, test contrast over light planet and darkness; use solid scrims if necessary. Segoe UI/DirectWrite; regular numbers tabular where supported, condensed caps only for short titles. Indicators combine text, shape and color. Symbols are original and geometrically consistent. No repeated generic status labels, fictitious telemetry, or tiny ornamental glyphs.

## Station slice screen contract

Station at center-left where rail is open; selected part is visibly illuminated or bracketed (not through walls indiscriminately). Header uses real location and orbital context, not fabricated station mass, temperature or crew. Overview anchors only for meaningful actual parts; selected part has highest priority. Show existing site/part status, queue, staff and power in context. Docked ships shown through existing ShowDockedShips and actual berths/model. Distinguish built, queued, unavailable and selected. Use existing build, repair, upgrade, power or station actions only where actually exposed; unavailable reason is the real existing reason. In station overview there is no need to show all 9 columns of data simultaneously. Compact summary expands into rail details; no fake commodity additions from mockups.

Selection contract: tap visible part or equivalent row -> existing selection key -> show context -> available action -> existing preview or immediate command according to current semantics -> explicit submit where required -> pending indication only until authoritative response -> result/error. Never change which actions require confirmation or infer success from animation. Tap blank space follows existing clear behaviour. Re-open uses valid selection or safe fallback; if part removed, clear safely. Stable touch targets while interaction is active; stale projections cannot invoke wrong IDs.

## Map and ground follow-on

Map: real SystemScene and double camera; settle labels without drifting from their body, use existing MapLabels/Marks collision rules. Preserve actual orbit geometry and scale semantics at every zoom; no decorative routes, planet substitutions or misleading circle sizes. Causal layer is a proposed optional readability view over seat-known positions and existing estimates, not an intelligence oracle. Label held/on rails/bounded/lost with age and uncertainty; no precise last-known line for a lost target if model does not provide it. Preserve map transit, journey and transmission semantics, existing navigation. Concept time controls and horizon are not features.

Ground: use existing BaseScreen::ShowGround, GroundView's twelve fields, actual mine/ice works and power links. Make selected field visually connected to the operation rail; distinguish unknown readings, age and availability. No new Iron/Nickel/alloy counts, MW values, survey percentages or field shuffling from concept. Level 1 qualitative and Level 2 numeric remain distinct; render only seat data. Depict links as power distribution where appropriate, not implied physical logistics. Existing runs, costs and queue unchanged. Translate concept to authentic ice/mineral surface without terrestrial sky assumptions.

## Native implementation direction

Inventory existing UI helpers, DrawList commands, Ui tests and theme tokens before adding any. Prefer common style helpers and layout rules in NeuronClient if truly reused; keep BaseScreen-specific content in BaseScreen. Add capture scenarios with UI states and a fake/fixture *seat feed* only in tests/preview harness. No simulation object reach-ins, no scripting of game actions for screenshots outside test harness. Retain hit-testing order; for projected picks, convert screen coordinates through current viewport, camera and renderer convention, resolve to stable existing ID, prioritise active UI, then world, then background. Provide list alternative. Never make an animation delay a user's next valid action. Focus, modal/back, Escape and touch controls agree; no hover-reveal-only commands.

Visual QA: 4.5:1 body-text contrast target, 3:1 meaningful graphical indicators target over representative backgrounds; check at actual device DPI plus grayscale. Measure rather than assert accessibility from screenshots. Screen snapshots at narrow/tablet/desktop, real selection/empty/pending/error/long names/rail fold, cold startup, restore/resize and rapid taps. Do not introduce full-screen blur if panel scrim achieves the same result. See AcceptanceCriteria.md.
