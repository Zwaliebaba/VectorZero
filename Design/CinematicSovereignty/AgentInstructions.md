# Codex implementation instructions — future opt-in workflow

Status: proposed design. This file is a ready implementation brief for the owner to give Codex **after** review. Do not execute it just because the design PR exists. Repo AGENTS.md and CLAUDE.md control all agents: explicit opt-in before parallel multi-agent run, leader owns design, adjudication, integration, commits, PR, tests and decision process. Workers return narrow reports/patches; never unilaterally commit, push, open PR, change shared contracts or merge. No code change in the design PR.

## Copyable kickoff

> Implement only Cinematic Sovereignty phase 0 then, if approved, the Cradle orbital-station vertical slice (phase 1). Read Design/CinematicSovereignty/README.md and linked documents, AGENTS.md, CLAUDE.md, current Design/README.md, Plan.md, GameDesign.md, UIDesignSystem.md, relevant topics/ADRs and the actual source on the latest main. Reconcile all drift since 5f55f5a; do not assume proposals supersede current decisions. Present baseline metrics and owner decision questions CS-Q1–Q6. Stop until approved. Keep existing gameplay, simulation, persistence, network protocol, seat knowledge boundary, delayed intelligence, actions, ARM64/x64 Windows touch-first, C++23 MSBuild, native Direct3D12 and R14. Do not change GameLogic or server for presentation. Do not invent UI actions or resources. Use actual owner GLBs. No new dependencies, no new engine, no replacement UI framework. Follow the live plan and gate schedule. Run physical devices or explicitly mark blocked. If I explicitly authorize parallel work, follow the agent packets below; otherwise execute sequentially. Produce scoped reviewable PR(s) and evidence, no automatic merge unless authorized under repo workflow.

## Leader steps

1. Fetch main, create dedicated implementation topic from latest approved baseline; record SHA and source/decision drift. Inspect status and current PRs; never overwrite concurrent or owner edits.
2. Inventory C-73, C-12/C-13, G0/G1B and existing captures. Phase 0: baseline with exact scenario/device, audit tests, propose delta and owner approval. If no physical hardware available, ask owner for capture/testing path and mark gate blocked; do not fabricate.
3. Agree precise shared contracts and file ownership. Each worker uses a distinct patch/worktree or read-only review; if same file needed, serialize or leader makes integration edits. No speculative interface until a demonstrated seam requires it. Do not expose server/sim objects to client. Keep shared headers and project graph under leader; preserve current project-file guards.
4. Checkpoint each packet with baseline SHA, assumptions, files, patch summary, proof, issues. Leader reviews diffs against source, runs relevant tests, resolves conflicts, confirms acceptance. Avoid blanket clang-format or unrelated fixes. If design decision conflict, stop and ask, update live topic/plan and ADR with implementation if approved; still adhere to one live plan.
5. Present before/after and measured proof; create scoped commits and PR per approved workflow; request owner review. Do not claim entire AAA package implemented after slice. No mechanics changes, no phase 3/4 unless separately requested.

## Work packets (explicit owner opt-in only)

| Packet / role | Inputs and scope | Required deliverable / stop rule |
| --- | --- | --- |
| P0 — source + rule auditor (read-only) | AGENTS, CLAUDE, Design, latest source, current tests/provenance, plans | File/symbol evidence, drift matrix; flag conflict. No edits. |
| P1 — render/lighting engineer | NeuronClient Renderer, DrawList, MeshPipeline, MeshLights, MeshStarShadow, MeshPS, SwapChain; C-73 baseline | Trace per-pass costs/limits, visual gap and smallest changes; preserve MSAA/depth, existing checks; no HDR/PBR/texture changes without explicit approval. Own render files only; test and profile. |
| P2 — UI interaction engineer | BaseScreen, existing Native UI helpers + theme, direct viewport/selection, SeatOrders | Proposed screen states and minimal local implementation with real callbacks, measured targets, hit priority and responsive tests. Do not modify shared renderer/camera headers or authoritative logic. Own BaseScreen/UI-specific files as agreed. |
| P3 — camera/input engineer | SystemCamera, SystemZoom, Handoff, actual station camera/gestures | Fit/arrival, interruptible transition, reduced-motion, no duplicate pick, stable ID; tests with actual timing and delta; coordinate with P2 via leader, do not edit same file concurrently. |
| P4 — art/asset steward | Actual GameData/Models, Tools/StationModels and concept references; initially read-only | Part silhouette, materials, socket/berth inventory, original asset provenance, validated tiny experimental delta only with owner permission. Never rerun Seed scripts or overwrite owner art. |
| P5 — verification/QA (independent read-only review + assigned tests) | AcceptanceCriteria, existing ScreenPreview and test harness | State/knowledge trace, fixture/golden matrix, native builds/device evidence, issue list incl blockers, no claimed device result if absent. Own approved test/fixture files not production changes. |
| Integration — leader | P0–P5 evidence and patches | Review conflict/decision log, serialize shared edits, one actual working order flow, verification, commits and PR. |

Dependency order: P0 then baseline/owner ruling; P1 and P4 investigation with actual current assets; P2 and P3 agree viewport/selection contract under leader before implementation; P5 begins test plan early, verifies integrated patch late. Never let a worker expand beyond its assigned packet. Suggested worker prompt: "Read repo guidance and this packet, report actual code evidence, work only on assigned files, use existing APIs, no commit/push, return diff and test/log proof; stop on authority, scope or owner-asset conflict." Leader can run sequentially without agents.

## Review checklist

- [ ] Scope diff only approved presentation/assets/tests and relevant design ADR/topic updates; game logic, protocol, save and commands unchanged.
- [ ] Actual scene and commands, no screenshot substitute; opaque or stale intelligence never promoted to truth.
- [ ] Native ARM64/x64, MSBuild/native framework, C++23 and no unauthorized packages; project graph guard preserved.
- [ ] Touch-first physical metrics, interruption, reduced motion, cadence and error path verified.
- [ ] Hardware baseline/candidate and test status accurate; no new hard geometry caps.
- [ ] Original assets, actual names/socket/palette rules; no generated placeholder shipped as finished art.
- [ ] Owner approves aesthetic direction, tech exceptions, schedule, and acceptance deviations; no adjacent feature creep.

## Stop / ask owner immediately

Potential mechanics, persistence, wire, clock or intelligence change; change to existing plan gates/decisions or asset owner files; request for new dependencies, formats/material pipeline or engine migration; lack of physical data for a hardware gate; unclear selection/command safety; incompatible source drift; expensive renderer experiment or regression without budget; any implementation requires client access to GameLogic. State what is blocked, evidence, minimal alternative, and decision needed. No workaround that silently violates constraints.

End report format: baseline/candidate SHA; implemented and not implemented; changed files; test/device matrix with Pass/Fail/Not run/Blocked; acceptance IDs and evidence; owner decisions/ADRs; risks/rollback; PR link. Do not claim testing not conducted. 
