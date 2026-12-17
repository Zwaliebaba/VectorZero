# Vector:Zero — UI improvement review, 9 December 2026

**Archived (D326, 17 December 2026):** the review is closed. Its rules are in `UIDesignSystem.md`, and what it left is in `Plan.md`. No rule is read here. **The owner's brief** was a multidisciplinary review of the Outpost screen against one line: "Less dashboard. More command centre. The universe is the interface."

**This is the review's record:**
- what was found;
- what was changed and where;
- what was measured;
- what is left.

**Where the other records are:**
- the rules it settled: `UIDesignSystem.md`;
- the owner's decisions: D206, D207, D208, D209 and D210;
- the engineering: ADR-047.

The pictures are in [Mockups/UIReview/](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/UIReview/). Every "after" there is the preview's software render (`Tools/ScreenPreview`), not a GPU capture.

---

## 1. What was found

The screen was read at three timescales, because a 4X outpost is looked at in three ways.

**The glance (seconds).** Is anything wrong, and is anything waiting for me?
- The bar showed 100 / 150 materials, but not that they were rising at 6 a day and would be full in under nine days. Nor did it show that, once full, a Mine's output would be lost (D127).
- A loss and a decision were both cards in an opaque rail. The header counted decisions only, so a store losing its output read "0 DECISIONS".
- The world said almost nothing. Every site was the same diamond, and the night half of the planet was black.

**The session (minutes).** What is building, what comes next, and where do I act?
- A build appeared twice: once in the queue panel at the lower left, and once as a rail card. Research appeared in the rail too.
- The rail took a fifth of the desktop screen and a third of the phone, opaque, even when it held only a hint and "Nothing is due".
- The site sheet said "Site 2 · built" and nothing about what the module was doing.

**The campaign (days).** Is my outpost growing well?
- No figure on screen gave a rate.
- The planet did not change as the outpost grew: a level-3 Mine looked like a level-1 one, except for its label.

**Specific defects, from the pictures:**
- **The dark disc in a diamond read as a hole on lit ice.** On the desktop before-picture, the Mine and Build site 04 are dark discs with a thin blue edge.
- **The night side was 3.5% of the surface colour,** so the limb disappeared and the marks on the dark half floated.
- **The tablet's stats column ran under the planet,** so the values of "Command level" and "Build sites" were hidden. *Fixed after the review; see 4, item 2.*
- **Colours were set per file.** `DEFAULT_THEME` held the palette, but corner radii, paddings, opacities and durations were constants in the files that used them.

## 2. What was changed

| Area | Change | Where | Status |
|---|---|---|---|
| Tokens | The brief's palette in the `Theme`, `positive` added; motion, surfaces, measures and the meter threshold in one engine header | `NeuronClient/Ui.h`, `NeuronClient/DesignTokens.h` | Done |
| Resource bar | Amount, limit, rate a day by state, meter, staff; a popover with time to limit and reserve; a flash on change | `GameApp/TopBar.*` | Done |
| Operations | Grouped, deduplicated, translucent, foldable; builds as one Active card to the queue; "NEW" marks; one attention count on every size | `GameApp/EventRail.*`, `GameApp/SystemScreen.cpp`, `GameApp/BaseScreen.*` | Done |
| Facility marks | Shape by family, state apart from shape, a halo for contrast | `GameApp/OutpostCues.*`, `GameApp/BaseArt.*`, `GameApp/BaseScreen.cpp` | Done |
| Site sheet | A line saying where, what state, and what it makes and takes | `GameApp/OutpostCues.*`, `GameApp/SiteSheet.cpp` | Done |
| Planet | A cool night fill | `NeuronClient/Shader/PlanetPS.hlsl`, `Tools/ScreenPreview/Render.py` | Done; the HLSL is compiled by CI only |
| World activity | Lights round standing modules at night; docked ships on an orbit, tappable | `GameApp/BaseScreen.cpp`, `GameApp/OutpostCues.*` | Done |
| Docs | This review, the design system, ADR-047, D206 to D210; `Interface.md` 4 points to the design system | `Design/` | Done |

**What was deliberately not changed:**
- **No rule, duration or balance.** Every figure the bar and the sheet show comes from the snapshot or `CommonLogic`'s own per-level functions.
- **No new dependency.**
- **No hover tooltips,** because the input model has no hover (ADR-008, `UIDesignSystem.md` 8).

## 3. How it was verified

- **Tests.** The GameApp suite was run on Linux, against the preview's objects, under a g++ stand-in for CppUnitTest. 250 ran, and one failed: the Windows path test, which must fail on Linux. The NeuronClient suite ran 87 with no failures. The new tests cover:
  - store states, rates, time to limit and the bar's fitting;
  - the Operations order, grouping, deduplication, folding, new marks and attention count;
  - facility families, outlines and states;
  - the site sheet's line;
  - the night share, the site lights and the docked ships' angle.
- **CI.** Workflow runs were dispatched on the branch, with MSVC, Debug|x64, the real test DLLs, the WARP smoke test of the first week, and clang-tidy. The run on the Operations commit built, tested and smoke-tested green. Its clang-tidy step failed on three things, all fixed in the next commit:
  - a member that made three screens throwing-movable;
  - a missing `reserve`;
  - an unchecked optional in a test.
- **clang-tidy 18,** run here on every changed file with the repository's checks, is clean on everything this work wrote.
- **Format and build shape.** `Build/CheckFormat.py` and `Build/CheckProjectFiles.py` are clean.
- **Pictures.** Before and after were rendered by the preview on desktop (3200 × 2000), tablet (2560 × 1706) and phone (780 × 1688), and looked at.

**What was not verified:**
- **No Windows machine was used here,** so nothing was run on a GPU by hand. The shader change is seen only through its numpy mirror.
- **There was no ARM64 device run.** The lights, the night fill and the orbit are exactly the kind of change `AGENTS.md` 3 asks to be looked at on the device.
- **Release was not built.**

## 4. What is left, in order

1. **Look at it on the device,** and on a GPU: the night fill, the lights, the halo, and the translucent panel over the real shader.
2. **Done, 9 December 2026: the tablet's stats column ran under the planet.** The body now moves right, as little as it must, to clear the name and its stats; where it already stands clear, as on the desktop, it does not move (ADR-047, "The body clears the stats"; [Mockups/UIReview/outpost-tablet-stats-clear.png](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/UIReview/outpost-tablet-stats-clear.png)). Still to be looked at on the device.
3. **The red's contrast on a panel** (D207): `#DB7272` or keep.
4. **The ships panel** is a full panel when it says only "NONE". D180 asks for "a count with no ships". It could fold into the queue panel's heading.
5. **The developer's base view** (no system offered) still draws D201's circles. It is a developer tool, but the two screens now disagree.
6. **The panel's memory of what was seen** is lost on restart (ADR-047). Keeping it would put view state in the save.
7. **A second theme** for high contrast or colour-blind play: the `Theme` is a value, but nothing passes one yet.

## 5. Gameplay recommendations

These are proposals for the owner. None is built, and none is a decision.

- **Say when a store will be full before it is.** The bar now gives the time, in the popover. A rule-side warning, such as an Operations card a day before a Mine's output starts to be lost, would make the loss of D127 something the player can act on. It needs the server to emit it; the view should not invent it.
- **Make staffing visible where it binds.** The bar says "2 short" when staff needed exceeds staff housed. D98 makes staff a cap, and whatever the rules do with a shortfall should be on the mark of the module that suffers it. Today nothing suffers, so nothing is drawn.
- **Let the planet show growth.** Lights already follow a module's level. If the owner wants the day side to show growth too, such as small structures by level, it should follow the same rule: drawn from level, never from time or chance.
- **Fold the hint into the first decision.** "Your first build: Mine 2" sits alone in Operations on the first visit. It could be the Requires attention card's own suggestion when a site is free and nothing is queued. That is D182's ground, and the owner's call.
