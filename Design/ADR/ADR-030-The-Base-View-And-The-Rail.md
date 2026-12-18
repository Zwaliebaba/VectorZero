# ADR-030 — The base view and the event rail

> **Note (D198, 8 December 2026).** The module this record calls Defences, and the base's walls, is the Shield on screen now. Only the text changed: `ModuleKind::Defenses`, the `walls` fields and the save keep their names.

Status: accepted for review, 7 December 2026. Implements SA.5 and SA.6 of `MvpPlan.md` 2.1, for `Game/Stage-A.md` D85, D91, D92, D102, D103 and D104. ADR-027 is reserved for the tutorial and ADR-029 for SA.1's base model.

## Context

Stage A replaces the list screens with a base view, also called the planet screen, and an event rail (D117). The base model that feeds them, SA.1, is being built at the same time on another branch and has not landed. The views must therefore be built and seen without it, without reaching `GameLogic` (ADR-001, S3.6), and without showing a figure that no rule computes. Nothing of the stage A run exists in the world yet: the server still runs Arden (D86).

## Decision

**A view model in GameApp, fed by a fixture.** `BaseModel.h` holds what the view reads: a `BaseSnapshot` with the sites, the queue, the pool and its age, staffing and the rail's items, and a `SiteOffer` for each module a tapped site could take. The view asks for offers, queues builds and cancels them through `BaseOrders`, a set of functions shaped like `SeatOrders`. Its types mirror SA.1's one to one so that wiring is a translation:

- `ModuleKind` has the same order and values, spelling `Defenses`, as R11 asks; the screen says "Defences".
- `BuildRefusal` has the same reasons in the same order.
- `ModuleCost` matches.
- Levels are `std::int32_t`.
- `BaseQueueEntry` carries what SA.1's `QueuedBuild` does: a kind, a level and a done time for a build under way. It adds two things for the view: when each build finishes if nothing more is added, and what cancelling it gives back. The client therefore computes no schedule, and the outpost report that SA.5 adds will carry both.

Where a module stands is the outpost's: SA.1 keeps a site for each kind, an order for a new module carries the site the player tapped, and an upgrade keeps its site. D94's start has Command on site 0 and the Mine and the Ice works on sites 1 and 2. The fixture keeps the same.

**The fixture plays 3.1's tables by SA.1's rules.** `BaseFixture` stands in for SA.1. It holds one base, at the D94 start or on day 3 of the first week (the evening the raider scout is sighted, D122). It plays the provisional tables of `Game/Outpost-Modules.md` 3.1 by SA.1's rules:

- one module of each kind per outpost;
- one level of a module queued at a time;
- refusals in `BuildRefusal`'s order;
- paid when queued, from what lies above the reserve;
- built by Command's crews in the order queued;
- cancelled for all its cost while it waits and for half once a crew has begun it (D126);
- output above a store's limit lost (D127).

Nothing is gated by research, which is SA.2's. The fixture includes the tuning model's ties-to-even rounding of the cost shares, so its costs match the printed table. Its build times, costs, unlocks, staffing, store limits, rates, the scout's arrival and the age of its light all come from those tables and the flight rules. The only figures it states are the day-3 stores and which modules stand then, because a fixture has no history to compute them from. It is shown only behind `--base` or the developer page's "Open the base view (fixture)", and never fed to a real run. It is deleted when the view is wired to SA.1.

**The screen opens only when asked, for now.** `--base` and the developer page open the base view; the default launch is unchanged. Once SA.4 gives a real outpost run, the base becomes the screen a new run opens on (D91). Until then, opening a new real run on it would show a fixture's outpost beside a live Arden run. The old screens, the drill and the application smoke are untouched (D117). "Briefing" in the base view's top bar returns to them.

**Layout.** The base view is landscape when the kit's size class is two panes or more and the screen is wider than tall; otherwise it is the phone's. Both layouts are D103's:

- **Landscape.** The rail is a column on the right, about a third of the screen and at most 82 mm. A summary of the outpost sits at the upper left and the build queue at the lower left. The site sheet stands beside the body, which moves left to make room.
- **Phone or portrait.** The top bar takes two rows and a one-line summary sits under it. The queue shows the build that ends first. The rail is a strip along the bottom that pages sideways. The site sheet covers the screen below the top bar.

**Sites.** Command stands in the middle of the face. Sites 1 to 5 are on an inner ring on the surface, and sites 6 to 9, which Command 2 to 5 open, are on an outer ring by the rim, in the gaps of the inner one. Each site's angle is fixed by its index, so a site never moves as the base grows. The rule is the same in every layout. It is an engineering choice, and the owner can overturn it; the mockups' two layouts differed, and `Game/Stage-A.md` leaves the layout open. Each site is a disc at least 9 mm across, so the mark is itself a full target. It is drawn as:

- a module's sign with its level in a badge;
- a dashed ring with a "+" for a free site;
- an arc for a build under way, and a dashed outer ring for one waiting.

In landscape each site has a label, placed below its mark if that is clear of every mark and label, else above, else to either side, else wherever it covers least. On one column there is no room for a label a site at the 3.5 mm body em, so the mark alone stands and the sheet names it.

**The rail.** `RailCards` orders what the model gives:

- decisions, the nearest decide-by first and those with none after;
- news, the newest three first;
- what is in flight, then what is coming up, each the soonest first, with every build of the queue coming up as it ends;
- one "next news" card, the soonest of those.

A decision is amber with a diamond and its deadline as a chip ("Decide by …", or "No deadline"). Every card made from a fact whose light left somewhere else carries "Seen … ago", and the time and age are pinned to the card's foot, so they are never cut. A card jumps to:

- a site, which opens its sheet;
- the queue, which is marked;
- another place of the group, which marks its line until SA.8's zoom gives it a screen.

A store that is full while it still fills gets a warning card among what needs the player, red with a triangle: what passes the limit is lost (D127). It comes after the decisions, so that the first decision of a run, what to build on the free sites, still leads the rail (D106). D128 starts the stores below their limits, at 100 materials and 40 propellant, so the first screen carries none. The rail computes nothing but the order, the next news and whether a store is full.

**Cancelling.** The sheet of a site whose build is in the queue shows when it is done and what cancelling it gives back. Its action is "Cancel build", drawn as the kit's danger button.

**Look.** The overhaul's screens follow D64's steel-blue palette through the kit's `DEFAULT_THEME`, not the older tokens of `Archive/Interface.md` 4 that the mockups drew. The mockups are direction only (D104). No text is smaller than the body em. The moon is drawn with the shapes pipeline's existing icy planet material, lit from the upper left, with Hollin dim behind it. Module signs, dashed rings, arcs and the stars are lines and circles of the same pipeline. There is no new shader, texture or dependency.

**The kit gains `Ui::Area`.** This is a target over something a screen drew itself, such as a card or a site. The kit draws only the pressed outline and the focus over it, so keyboard focus and Enter reach cards and sites (D83).

**Wired to the outpost report (amended with ADR-034).** The view model's kinds of module, refusals and costs are now CommonLogic's.

- `BaseFeed` turns the seat's latest `OutpostReport` into the `BaseSnapshot`:
  - a site's offers are `CommonLogic::RefusalFor`'s answers on the report's state, then whether the stores, carried to now by `CommonLogic::Pool`, hold the cost above their reserves;
  - a module that stands higher than in the last report is news, and so is a build order refused when it landed, with why.
- The view's orders go out as the seat's: Build, with the tapped site for a new module, and CancelBuild.
- The fixture keeps one outpost by the same rules and writes the same report, read through the same `BaseFeed`, so its copy of 3.1's tables is gone. The base view opens on the seat's own outpost when its view has heard of one, and on the fixture until SA.4 places an outpost in the run.

**The walls (D131).** Defences take no build site: they are the base's walls.

- They are never offered on a site.
- They are drawn as a ring just outside the body, dashed until they stand, with their badge in the one gap the sites leave on the rim, to the upper right.
- The badge, and in landscape its label, open the walls' sheet, which builds and upgrades them as a site's sheet does.
- Until D131 reaches main the rules still ask Defences for a site, so the walls' sheet shows that refusal.

## Consequences

- The view can be reviewed now, on the Linux preview (`Tools/ScreenPreview`, scenarios `base-start` and `base-week1`), in tests, and natively behind `--base`.
- Wiring to SA.1 replaces `BaseFixture` and the enum, and leaves the screen, the sheet and the rail as they are.
- The fixture's rules are a copy of the tuning model's, so a change to 3.1 must be made in both until SA.1 lands.
- On a phone, site names are read from the sheet, not the body.
- What this forecloses: a free layout of sites (D85 already set it aside), and labels on the phone's body at body size.
- Not yet run on x64 or on the ARM64 tablet. SA.5's done-when is that run, which is the owner's (AGENTS.md §3).
