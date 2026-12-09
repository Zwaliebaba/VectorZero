# Vector:Zero — Outpost command surface

This is the implemented presentation specification for the December 2026 improvement. It amends the permanent-panel portions of the older [Overhaul](Overhaul.md), as recorded in [GameDesign](GameDesign.md). It changes no prices, durations, queue capacities, flight rules or personnel mechanics.

## Five areas

1. **Strategic navigation and regional resources.** The shared top bar retains Outpost and System map and their 1/2 keys. Materials and propellant show stock, capacity, net change per day and storage utilisation. Personnel is committed staff against housing, including queued levels; it is not a stockpile. Resource activation reveals reserves, available stock, limits and report age.
2. **Outpost identification.** A compact name and live/report-age line establish location. Command level and used build sites remain local facts. Detailed upgrade requirements belong to the selected entity.
3. **Planetary canvas.** The planet, fixed schematic sites, Shield and actual built footprints dominate the default screen. Type symbols remain visible; labels disclose on hover, focus, selection and active/queued construction when space permits. Markers retain full touch targets.
4. **Operations.** One list derives construction, research and Shipyard activity from the same `BaseSnapshot` queues used by the contextual sheet. Decisions and actual resource loss lead; active work, waiting work, guidance and recent intelligence follow. Exact repeated events are coalesced without erasing different dates or locations. There is no duplicate next-news card or permanent build queue.
5. **Contextual actions.** A selected facility, free site, decision, offer or ship opens the existing action sheet. It closes when dismissed. Build / upgrade is a compact entry to a free site or the upgrade picker. Fleet space exists only when reported ships exist.

## Layout

1920 × 1080 is the primary desktop reference, not a hardcoded canvas. Physical millimetres and the existing width classes remain authoritative for text and touch targets. In landscape, expanded Operations uses at most 25% of the width, with a content-bounded height and no full-height opaque ground. The remaining canvas is the universe. Its allocation is measured separately from the inscribed planet's circular area. Collapse releases the width back to the world while keeping the Operations summary available.

The old large stats column, duplicate permanent construction panel and empty Ships panel are removed. A compact fleet list pages through all known ships. Docked ships open existing send options; flying or founding ships can navigate to the associated place. The Shipyard remains the only ship-construction entry, with all existing level, research, berth and resource checks.

On one-column and portrait layouts, navigation and resources stack. Operations uses a bounded horizontal strip that collapses to its summary. The selected entity uses a bottom overlay, retaining the outpost identity and a band of the world. Covered facility targets cannot receive input. The footer's existing System map route remains available. Short windows retain the primary action rather than shrinking the entire screen.

## Selection and contextual truth

Facility type, build state and selection are distinct layers. A built Mine remains recognisable while its upgrade has an amber ring. The ring is clamped progress from the entry's reported start/finish; a waiting entry has no active percentage. A label is moved clear of marks and other labels; when no position is clear, the sheet remains the source of detail.

A free-site sheet first asks for a module. Choosing one collapses the grid into a change-module control so the cost, duration and benefits remain above the pinned action. The contextual sheet shows the current built level and required staff. Mine and Ice works output is labelled **rated**, using shared module rules. There is no invented efficiency or manual staff action, and a built level is not proof of actual live output. The next level keeps the existing model-supplied costs, duration, finish forecast, benefits, prerequisite/refusal explanations and command callback.

Cancelling started module, research or Shipyard work first shows the actual refund and requires confirmation. Keep build, Keep operation or Escape backs out. A waiting cancellation retains its full refund and existing command path. Construction completion is never performed by an animation or progress bar.

## Operations and time

Operation categories use descriptive words and semantic shapes. Countdown text, progress, report age and associated-site jumps remain available. Paging exposes additional entries and the summary counts active/waiting work. New attention reveals itself once; a changing countdown does not repeatedly reopen the panel. Collapsing does not acknowledge, delete or alter an event.

The concise next-news summary preserves D50's promise to state when work can report. Research and Shipyard entries come from the same projection on the local screen and when aggregated from another outpost. Delayed reports carry their age rather than claiming current knowledge.

LIVE and the active construction head use the existing restrained wall-clock pulse. Construction progress and resource quantities advance from the simulation. The System map remains responsible for actual flight/orbit motion. There are no decorative ships, invented facility links or independent globe rotation.

## Boundaries

The current simulation supports at most ten sites plus the Shield; validation must include that actual cap. Arbitrary hundreds of facilities, damage/efficiency management, surface geography and orbital fleets are future model work. Native Direct3D, Windows ARM64, touch and performance validation remain separate from software screenshots. See [UIImprovementReview](UIImprovementReview.md) for completed checks, limitations and prioritised recommendations.
