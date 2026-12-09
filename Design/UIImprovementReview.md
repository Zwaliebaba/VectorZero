# Vector:Zero — Outpost UI improvement review

Review date: 9 December 2026. Baseline: `fc5fadd` (`main` at checkout). Scope: the Outpost, shared resources and Operations, contextual facility actions, and procedural presentation. The implementation uses the existing C++23 client UI and D3D12 renderer. No simulation tuning is part of this work.

## Authority and review

`GameDesign.md` defines the game. `Overhaul.md` carries the outpost-first decisions, including the later amendments to physics, planetary materials, queue presentation and navigation. `Interface.md` and `Tutorial.md` retain useful language and interaction rules, but their retired list screens and parked tutorial do not describe the current launch. `MvpPlan.md` records which systems have actually landed. The reviews of 4 December are historical proposals against `abe29a5`; they cannot override later decisions. In particular, do not reintroduce a console-first plan, rigid Cradle/Veil flights, personnel as a resource, or upkeep merely because an earlier review recommended one.

The game design, UI/UX, architecture and rendering reviews exchanged the following constraints before implementation:

| Question | Agreed implementation boundary |
|---|---|
| What does the resource bar describe? | The region in view, not a universe-wide stockpile. Keep the report age when the reading is delayed. |
| What can be spent? | Amount above the protected reserve. Capacity, total stock, net rate and reserve are distinct facts. |
| What is personnel? | Automatic module commitments against staff housed. Commitments include queued module levels; there is no assign-personnel action or population cargo. |
| What is an upgrade doing? | The existing level continues to operate while the next level is built. Construction state does not replace facility type. |
| Where is the Shield? | `ModuleKind::Defenses` is named Shield. It takes no build site; the `WALLS` target is a contextual/tactical target. |
| What does a progress indicator mean? | `done` identifies work under way. Waiting entries have a position and forecast finish, not fabricated active progress. Completion remains the report's decision. |
| Can the UI animate a fleet? | Only spacecraft known to the seat, on supported orders and trajectories. Decorative orbiting ships are excluded. |
| Can the planet gain a city network? | Only facilities in the snapshot may be represented. There are no physical connection relationships or surface coordinates in the model. |
| Can the interface show efficiency, damage or inactivity? | Only if an authoritative model supplies it. Current module reports do not supply individual efficiency or damage. |

The owner's current request explicitly changes presentation choices from the earlier mockups: a collapsible Operations surface supersedes D103's rejection of a drawer; one operational list supersedes D180's permanent separate construction queue; semantic facility marks supersede uniform diamonds; and restrained pending-action feedback refines D201's construction highlight. The queue rules and the next-news promise of D50 remain. The 1920 × 1080 reference supplements the existing physical-size layout; it does not change Windows on ARM touch targets into desktop-only targets.

## Baseline findings

The existing implementation already has a useful separation of concerns. `CommonLogic` owns shared module, research, flight and refusal rules. `GameLogic` executes orders and reports outcomes. `BaseFeed` reads reports and orders, then supplies a `BaseSnapshot` and contextual offers. `BaseScreen`, `SiteSheet`, `TopBar` and `EventRail` render and dispatch through those interfaces. `BaseArt` draws the planet and site marks. These are extended rather than replaced.

The main presentation problems were duplicated construction information in the lower-left queue and the rail, a repeated next-news card, the full-height rail background, and a wide permanent stats column. Different facility signs were present, but the shared diamond frame made type recognition weak. The site sheet already supplied costs, durations, benefit text and refusal explanations, but its modal presentation obscured spatial context. The resource popover contained useful detail that the default bar did not expose together. Empty fleet chrome competed with the planet. These findings concern presentation, not a lack of underlying mechanics.

Some requested features have no model support. There is no controllable facility personnel allocation, efficiency percentage, power grid, individual facility damage, fleet route editor, physical facility latitude/longitude, or relational surface connection graph. A ghost site is a build target, not a forecast of the next structure. Ship construction remains a Shipyard action with research, level, queue, berth and goods gates. There is no extra build-ship shortcut that bypasses these checks.

Cradle must remain D194's airless ice moon with reddish lineae and chaos terrain. Open ocean, water clouds, a blue atmospheric shell, and generic Earth terrain would contradict the authoritative body design. D193–D195's actual moon positions and flights also supersede the older rigid-group proposal in the original review.

## Implementation and evidence

The source implementation is integrated. Rendering and device acceptance remain partial, as distinguished below. No gameplay proposal from this review is implemented.

| Phase | Implemented | Validation boundary |
|---|---|---|
| 1 — Foundation | Shared semantic tokens; stock/capacity, signed daily net rate and utilisation; reserve/usable-stock details; committed personnel; compact identification; collapsible, content-bounded Operations; removal of the duplicate permanent build queue and empty fleet panel. | Inspected software captures show the changed hierarchy and actual starting resources. Native text and display-density behaviour remain to be checked. |
| 2 — Interaction | Semantic facility silhouettes with independent selection/construction layers; focus/selection/hover disclosure; contextual facility/build-site actions; supported upgrade requirements and refusal explanations; paging; existing navigation; actual-refund confirmation for cancelling started module, research and ship work. | The game layout/input code is exercised through ScreenPreview and the portable test harness. Native mouse-hover delivery, touch and pen have not been run on Windows. |
| 3 — Visual immersion | Procedural tangent relief and terminator shading; small static footprints/lights only for reported built facilities; snapshot-derived construction progress and countdowns; existing LIVE/construction presentation pulse. Known spacecraft movement stays on the System map. | Software images inspected and shader syntax checked. Native shader appearance and rendering cost remain unverified. No rotating globe, decorative fleet or unsupported facility state is introduced. |
| 4 — Validation and polish | Repeatable resolution presets and shots; source tests covering resource presentation, progress, selection, queue projection, deduplication, cancellation, input and navigation; updated design/architecture documents. | Final integrated test totals and checks are recorded in the capture/validation record. Debug x64 and ARM64 builds, 781 native tests and the application smoke passed CI; the final clang-tidy gate and hardware visual/input/performance acceptance are tracked separately. |

Operations is a projection of the same received construction, research and Shipyard queues that the contextual sheet reads. It distinguishes attention, active work, waiting work, guidance and recent intelligence, with a single concise next-news summary. Exact duplicate keys are coalesced; different source times and destinations remain distinct. Collapse and newly seen attention are presentation state, not acknowledgement or deletion of an event. Report age is retained. A percentage reaching its end cannot complete a job independently of the next report.

The contextual sheet states **built** and **rated output**, rather than asserting every facility is currently operating. Its staffing figures come from the shared rules. Static surface lights identify a reported built footprint; they do not represent throughput, power supply or a physical network. The title no longer repeats the personnel commitments already present in the shared resource bar.

Architecturally, the existing immediate-mode UI, physical-size metrics, draw primitives and D3D12 shader pipeline remain. `PresentStore` and the queue/progress projections are presentation helpers; offers and command execution retain their existing shared/server rules. Selection, hover, paging, popovers and collapse stay outside authoritative state. [ADR-047](ADR/ADR-047-The-Outpost-Command-Surface.md) records that boundary. No runtime framework, major dependency, external asset pack or new report/save format is added.

### Rendered review and reproducibility

The comparison and repeatable capture commands are in [Playtests/OutpostCommandSurface](Playtests/OutpostCommandSurface/README.md). The initial desktop comparison shows the large permanent stats column, empty Ships panel, separate construction queue and full-height Events backing giving way to a compact identity line, shared resource indicators, contextual actions and floating Operations. The active-work capture shows one started Shipyard job, one waiting Shield job and the same forecast in its next-news summary. The phone facility capture shows the actual Mine level, staff requirement, rated output, protected reserve, next-level cost, duration and pinned upgrade action without inventing personnel management.

These are **software previews of the real game's draw list**, using Inter in place of native Segoe UI. They validate visible layout and the source of displayed words and numbers. They do not validate native DirectWrite glyph placement, swap-chain presentation, shader execution, GPU timing or physical input. The regenerated desktop default with the larger globe and the compact identification line was inspected after the final layout change. The world-canvas allocation differs from the literal area of the planet's circular disc: no unmeasured percentage is claimed here.

### Verification record

| Check | Evidence / status |
|---|---|
| Linux ScreenPreview build | The portable driver compiles the production sources it supports; this is not a Windows solution build. |
| Shader syntax | DXC syntax compilation completed; it does not establish native GPU appearance or performance. |
| Automated tests and repository checkers | Final integrated run and counts are supplied in the [validation record](Playtests/OutpostCommandSurface/README.md). Intermediate failures are not reported as a final pass. |
| Before/after and contextual images | Desktop default, active/queued Operations and phone facility output inspected. Additional resolution captures and their final checks are listed with the reproduction commands. |
| Native Debug x64 / ARM64 builds and application smoke | Both builds passed CI on `d728f7b`; 781 native x64 tests and the actual application smoke passed. See the capture record and PR #107 for the final clang-tidy gate. |
| Actual D3D12 GPU capture, ARM64 GPU, touch/pen and performance | Pending device verification. No performance-regression or native-visual acceptance claim is made. |

The detailed delivered behaviour belongs in [OutpostScreenDesign.md](OutpostScreenDesign.md), shared tokens in [UIDesignSystem.md](UIDesignSystem.md), appearance in [VisualDesign.md](VisualDesign.md), and input in [UXInteractionModel.md](UXInteractionModel.md). This review records outcomes, limitations and the next work rather than restating those specifications.

## Remaining implementation and validation priorities

1. **Complete the final CI gate and maintain native checks.** Both Debug builds, the native test suite and application smoke passed. Confirm the corrected clang-tidy gate on PR #107, and retain these checks for subsequent changes.
2. **Inspect actual GPU output on desktop and Windows ARM64.** Compare the terminator, relief, typography, maximum-site scene and all resolution layouts with the software reference. Verify the default world remains dominant and selected actions stay readable.
3. **Exercise physical input.** Check touch/pen targets, pinch-to-map behaviour, covered-target blocking, focus traversal, Escape/back and unpressed mouse hover in the actual application. Hover is implemented as an optional presentation path; software input tests cannot certify Win32 event delivery.
4. **Measure rendering cost and idle behaviour.** Compare baseline and changed CPU/GPU timings on the same scenes and hardware, including the actual ten-site cap plus Shield. The bounded primitive count and added shader samples are design choices, not a measured performance result.
5. **Observe a first-time player.** Validate resource warning comprehension, distinction between active and waiting work, discoverability of facility actions, and the next-news promise. Extra facilities, physical surface geography, output/damage states and a richer orbital layer require model work and remain proposed.

## Gameplay timescales — recommendations only

The UI can make a wait legible; it cannot create a meaningful decision that the rules do not provide. The following is a review of the existing pace, not permission to change it.

| Timescale | Existing supported decisions and feedback | Potential empty period | Recommended validation |
|---|---|---|---|
| Immediate | Inspect a site, compare the next level's benefits/costs, queue or cancel a build, inspect reserves and staffing, choose research when the Lab exists, set standing answers. | Mine 2 and Shipyard 1 queued at the start occupy the only crew for their actual durations; repeated checking creates no new decision. | Ask a newcomer what they have set in motion and when they expect its next report. Keep the next-news time visible and preserve truthful progress. |
| Tactical | Send a known survey ship, inspect bodies on the System map, respond to offers and heard contacts, revise standing orders. | The first Veil flight lasts hours; the survey onward to Marrow is conditional on hearing Veil's result. The first old light does not itself imply an available action. | Play D184/D190/D192's first-session chain with hints alone. Measure which existing decisions were undiscoverable before proposing extra content. |
| Strategic | Module progression, the two-item research queue, founding and planning expansion. Existing resource, berth, research and site gates create choices. | A fully queued Lab can run for a day; high module levels take days. The stage-A content ceiling and the seven-day home siege can leave repeated countdown visits. Governors and convoys belong to stage B. | Use G0 visit logs and the day-4 median exactly as D168 defines them. Review unprompted return visits and the siege debrief before balancing. |

Prioritised future design work:

1. **Validate the first-session chain with a newcomer.** Confirm the player can find the existing survey, research and standing-answer choices without opening every panel. This needs observation, not new mechanics.
2. **Test quiet visits after the first survey and while research runs.** Preserve D121: extra attendance is for enjoyment, not economic advantage. Consider presenting an existing optional opportunity or a known future report more clearly; do not manufacture a threat or demand a visit at a specific hour.
3. **Review the home siege after G0.** D172 reserves its seven-day length for tuning from actual return-visit data. A shorter timer, staged siege decisions or extra defensive actions would be gameplay changes requiring owner approval.
4. **Build stage B's intended change of scale.** Governed projects, supply rules and requests can change what the ruler decides after the local content ceiling. They are separate systems, not UI polish or fake activity for the Outpost.
5. **Assess later report-history coarsening.** Exact duplicate suppression helps a screen, but meaningful summaries after long absences require a designed history policy. Do not silently drop distinct dated events in pursuit of a cleaner rail.

No construction duration, resource price, production/consumption rate, reserve, staffing limit, ship prerequisite, research duration, raid strength or simulation rule is changed by these recommendations.
