# Phased implementation roadmap

This is a proposal, not a replacement for Plan.md. Gate C-12 physical x64 and ARM64 and C-13 remain owed; source baseline after PR354 C-73. Owner explicitly chooses whether the isolated transformation slice precedes G0 or follows it. Never skip G0/G1B gates or mix unrelated work.

| Phase | Outcome | Work / deliverable | Exit / rollback |
| --- | --- | --- | --- |
| 0 — Baseline and ruling | Known starting quality | Capture station/system/ground on current main, physical x64 and ARM64 C-12, C-73 counters, current interactions, repo checks; owner settles CS-Q1–Q6 | Report raw baseline and agreed targets. No implementation without ruling. |
| 1 — Orbital station vertical slice | Real station feels premium | Actual station assembly and existing actions; camera fit/arrival and stable selection; UI composition, callouts, material/lighting tuning only after profiling; baseline vs candidate captures; no game code changes beyond presentation | Acceptance CS-01–CS-12 and hardware evidence. Revert presentation patch/experimental feature, no migration. |
| 2 — Shared pattern extraction | Proven UI patterns reused | Only after slice identifies real shared helpers: standardize theme roles, responsive layout, overlays and state transitions with existing UI layer | Existing screens remain fully functional; no unnecessary framework. |
| 3 — Astronomical command map | Readable causal system | Improve actual SystemScene composition/labels and handoff, optional approved derived intelligence layer, time semantics and historical/unknown cues | All map and knowledge tests; no scale distortion or exact guessed data; revert optional layer. |
| 4 — Cradle surface operations | Spatial production workspace | Actual twelve-field visualization and paired rail; authentic surface visual studies; preserve level semantics, queues and power links | Baseline mechanics parity, readability and device checks; no new resources. |
| 5 — Finish and harden | Cohesive visual product | Apply approved assets, polish input and interrupted transitions, profile and regressions, docs/ADR cleanup and release candidate | Physical device performance, accessibility, playtest, original plan gates. |

## Phase 1 deliverable breakdown

A. Capture a reproducible snapshot: one occupied/one unbuilt station state, real docking state, selected Lab or actual available part, rail expanded/collapsed, one pending or error action. Use existing preview fixtures; do not introduce new mechanics to satisfy concept.

B. Composition prototype (native preview, no production dependency): actual model parts at real positions, lighting direction, camera fits, no decorative tracks. Compare three poses and choose one based on silhouette, accessible selection and shell readability; avoid obsessing over exact generated framing.

C. One complete interaction: select real part by existing hit/list, inspect, issue one genuinely available order via existing contract, see pending and authoritative result; touch and pointer, no simulation change. Demonstrate selection handoff, dismiss and reopen rail, interruption, reduced motion.

D. Polish: style tokens, context hierarchy, annotations and transition states, device sizes. Make UI feel integrated with geometry; preserve list fallback and all existing actions. Render improvements earned by A profiling; separate risky optional texture/finish experiments.

E. Validate: tests, snapshots, physical device report and side-by-side video of same series before/after; any proposed exceptions recorded in relevant topic and ADR with implementation. Owner sign-off on fidelity to visual intent, usability and performance. Ship as a normal scoped PR, not entire-game rewrite. Stop if scope changes mechanics.

## Ordering and effort

No calendar promises without hardware and code estimates. Each stage is a bounded work packet with review and rollback. For owner + Codex, suggested sequencing: one audit PR/report, then small camera/UI and asset/render experiments separately, then integration PR. Prioritize improvements that affect most pixels and reduce complexity: framing, hierarchy, lighting coherence, interaction. Avoid engine overhauls or large art catalogs before slice accepted. Do not merge an experiment into an ongoing gate test baseline without owner agreement. Feature switches only if existing pattern or necessary to isolate risk; remove throwaway alternatives after decision, not permanent parallel UI stacks.
