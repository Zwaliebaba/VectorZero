# ADR-037 — The system screen, and the trader's ship as a contact

Status: accepted for review, 7 December 2026. SA.8: the zoom between the system map and the planet screens (D100, D164, D165), and the trader's ship on the map (D140), by ADR-032's plan. Amended by ADR-040: the map's confinement, the body sheet and the "System" button gave way to D175, D176, D177 and D178.

## Context

Before SA.8 the first week showed one screen, the base view of the home outpost (ADR-030, ADR-035). The tilted system map of D59 (ADR-017, ADR-021) was the Ruler's Desk's. It had:
- a toolbar of signals and ships;
- three fixed framings;
- an inspector and a transit list.

`Client` built the base view's snapshot itself, for the first outpost the seat had heard of.

D100 asks that a tap on a body glide into its planet screen, and that Back glide out. D164 gives a body without a base a sheet instead of a planet screen. D165 gives the way out: "System" and a discrete pinch. D140 puts the trader's ship on that map. ADR-032 left two ways to make it a contact, a neutral force or a second kind of contact, and the choice to SA.8.

## Decision

### The system screen

**`GameApp::SystemScreen` is the first week's screen.** It owns:
- the map, confined to the home group;
- a `BaseScreen` for each outpost the seat's view has heard of, each with its own `BaseFeed`;
- one event rail, shown with the map.

`Client` hands it the seat's feed, its orders and the wall clock, and nothing else. Under `--desk`, the developer's base view over the fixture stays as it was. The preview driver runs the same class over a hosted run.

**It opens on the home base** (D91): the first outpost in the view's list, with no glide.

**The zoom is a small state machine, `SystemZoom`.** It runs on the wall clock, never sim time: a glide takes as long at every speed of the run, and a paused run still glides.

| Stage | On screen | Ends in |
|---|---|---|
| Map | The home group's map and the rail | ZoomingIn, on a tap on a body or a card that lands elsewhere |
| ZoomingIn | The map, its camera gliding onto the body | Planet if the body has a base of the player's, Body otherwise |
| Planet | That outpost's planet screen | ZoomingOut, on "System" or a pinch out; ZoomingIn, on a card for another outpost |
| Body | The map close on the body, and its body sheet | ZoomingOut, on "Close" or Escape; ZoomingIn, on a tap on another body |
| ZoomingOut | The map, its camera gliding back to where the player left it | Map |

While a glide is under way, nothing starts another. A glide takes `ZOOM_MILLISECONDS`, 450 ms, eased at both ends. Both are guesses, to be judged on the device.

**The camera's path.** It glides from the map's view to a view of the body, `BODY_CLOSE_SHARE` (8) times narrower than the group framed whole. The width changes by the same factor each step. The centre closes on the body as fast as the width closes on its end, so the body drifts to the middle and never races across a narrow view (`ViewBetween`). Out from a planet screen the game opened on, the glide ends on the group framed whole.

**The map is confined to the home group** (`MapScreen::Confine`), for stage A. Only the group's bodies are drawn and can be tapped. Every track is still drawn, wherever it is, so a raid's inbound contacts show. The view widens no further than four times the group's framing. The Desk's toolbar, inspector and fixed framings are not drawn. Confined, the seat's mark is left out while it is docked: it stands on its base's body, and a tap there would open a chooser between the two. The owner has since decided that, docked, it shows as a "You" badge on its base's mark (D169), built after the pause.

**The rail spans both.** Over a planet screen, the rail is that outpost's, plus every other outpost's items under its name, plus the raids' (ADR-036). Over the map, it is the home's in the same way. A card's jump carries the body it lands on (`RailJump::body`):
- A site, the queue or an answer lands on its outpost's planet screen, gliding there first when another screen is on.
- An answer lands on the outpost of the settlement its situation concerns, or on the home.
- A place glides onto its body.

On a planet screen of the system screen, `BaseScreen` hands its rail's jumps up to be routed (`OfferSystem`). On its own, it does them itself, as before.

**The way out (D165).** On a planet screen:
- "System" sits in the top bar, left of "Briefing" when that is offered.
- A pinch that closes to 75% of where it started (`PINCH_OUT_TO_SYSTEM_SHARE`) goes out, once per gesture.
- So does one notch of the wheel towards the player (`WHEEL_OUT_TO_SYSTEM_NOTCHES`).

The base is never scaled on the way. The thresholds are guesses.

**The body sheet (D164)** is `BodySheet`. Its contents are `ReadBodyFacts`, worked out without a window from:
- the survey the seat last heard of, with when and by whom the body is settled;
- once surveyed, the sites a base founded there would have: Command 1's six less `OUTPOST_FEWER_SITES`, with Command up to `OUTPOST_COMMAND_HIGHEST_LEVEL`, as the Universe founds;
- the errands that fit. A survey is offered while none has been heard. A founding is offered on a surveyed body that no one has settled, in the home group (D90). A move is always offered.

In landscape the sheet stands beside the map. On a phone it covers the map, as the planet screen's sheets do. The map under it is then neither drawn nor touched.

**"Send a ship here" (D166) is not in this change.** The sheet names the errands and sends nothing until the ship orders' send sheet is on main. `BodyFacts::errands` is what will fill that sheet's destination and errand.

**The map's clocks read from the run's start.** `SeatFeed` gains `startSinceMonday`, which defaults to the Desk's 07:00. The map and its captions read every clock through it. Before this change, the first week's map read 07:01 at 19:01.

### The trader's ship as a contact (D140)

**The neutral force.** A trader's ship flies with a force of `CommonLogic::TRADER_EMPIRE` beside it:
- It is empire 255, so that it is never a scenario's own.
- It has `TRADER_SHIP_STRENGTH_POINTS`, 1 point, since a force of 0 points is a destroyed one.
- `Ship::force` holds it, as it holds a guard ship's force, and the save already carries the field.
- The force flies the ship's own flights: planned from the same body, to the same body, at the same moment, on the same profile. So it docks and leaves when the ship does.
- No empire is hostile to the trader empire, so the force never fights, besieges or is besieged.

**The ship's docking still hangs on the ship's own arrival, not the force's.** ADR-032 asked for the force's arrival. Nothing can stop or turn a force that no one fights, and the two arrivals fall on the same millisecond. So the ship's events stay as SA.3 wrote them, and a run saved mid-trade before this change still loads, its ship flying without a force.

**The region names it at the call.** `World::Announce` sends the region an identification of the force, from the region itself, as a shadow's sighting is sent. The region passes it on to its seats as it passes any identification. It reaches the region before any sensor's report of the force can.

**The Governor counts only what may be an enemy.** A contact named as of an empire that is not hostile:
- raises no situation, as before;
- no longer weighs against the reserve when the Governor decides whether to relieve a settlement at once.

Both now go through one test, `MayBeHostile`.

**One trader waits at its port.** A trader that has gone home is docked at Veil, still a held or dark contact there. The next call sends the same force if it is docked where the call starts and no ship is calling with it, so the map shows one trader and not one for every call.

**The map draws it as the trader's.** A track whose contact the seat's view names as of the trader empire (`IsTrader`):
- is drawn in the theme's steel, neither the player's blue nor a contact's coral;
- is called "Trader's ship";
- has no card to open.

Its shape still says its track's state.

**Measured.** With a probe built from this tree under GCC 13 at -O1, a first week from `HOSTED_RUN_SEED` was saved at 100 minutes, after a trader called at 10 minutes:

| The first week holds | Before | After |
|---|---|---|
| No trader | 1,735 bytes | 1,735 bytes |
| A trader's ship flying to Cradle | 1,826 bytes | 2,371 bytes |

The 545 bytes are the force and its flight, the force index on the ship, and in the region's view and the seat's: the force's track readings and its identification. The universe format is unchanged.

### Tests

`GameAppTests` grows from 197 tests to 212, with `SystemScreenTests.cpp`'s 15:
- **The zoom:** it opens on the planet screen; map, zoom, planet and back; a body without a base ends in its sheet; a glide takes no other; the ease and the steady narrowing.
- **The system screen, on a phone and a tablet:**
  - it opens on the home base, "System" glides out, and the map is the home group's with the rail;
  - a pinch out past the threshold goes out, and a small one does not;
  - tapping a base glides onto its planet screen;
  - each outpost has its own planet screen, and its rail items are on the other's rail under its name;
  - a rail card for another outpost glides there and opens its site;
  - a body without a base opens its sheet, and "Close" glides back.
- **The body sheet:** an unsurveyed body offers a survey and a move; a surveyed free body offers a founding and its sites; no founding where one is settled, or outside the home group.
- **The trader's mark:** only a contact named as the trader's is a trader.

`GameLogicTests` grows from 254 tests to 256, with two of `FirstWeekTests`.

`ACalledTraderIsNamedBeforeItIsSeenAndRaisesNothing` takes the trader's offer in one run of the first week and declines it in a twin. Then, minute by minute until the trader is home:
- whenever the seat tracks the trader, it has already been told it is the trader's;
- the seat's situations are the twin's: what was raised, its act-by, what was applied and when it ended. So the Briefing's raid cards, the standing orders' alerts and their responses are the twin's too;
- every force of the player's is where the twin's is, at the same strength, so no reserve went out.

With the announcement switched off, it fails at the trader's first sighting.

`TheTradersShipIsAContactNamedAsTheTradersAndNoThreat` calls the trader directly:
- the force is the trader empire's, of one point, hostile to no one, on the ship's flight;
- half way, the seat tracks and names it, and no situation is raised;
- a save and reload in flight gives the same state hash, and still does after the ship is home;
- it docks and flies home with its force;
- the next call sends the same force.

The counts are those CI's run lists, on this branch against main at a4ef322: 690 tests in all, every one passing.

ScreenPreview gains:
- the scenarios `system-run`, `system-run-scout` and `system-run-trader`;
- the actions `wait:`, `body:` and `pinch:`;
- the shots `t-system-map`, `p-system-map`, `t-system-zoom` (mid-glide), `t-system-veil`, `p-system-veil` and `t-system-trader`.

## What it forecloses

- A second kind of contact (ADR-032's other way): a contact stays a `ForceId`, and anything seen on the map is a force.
- The trader empire's id, 255, for any scenario's own empire.
- A planet screen without a base (D164).
- A continuous pinch from the base onto the map, for A (D165).

## Not done here

- **"Send a ship here"** waits for the ship orders' send sheet on main (D166). *Done since: D166's send sheet, and far places by D224 (ADR-050).*
- **The map beyond the home group** is stage B's. *Done since: stage B's map, SB.8 (ADR-065 to ADR-067).*
- **The owner's device run.** The zoom's glide and the pinch are judged on the ARM64 device. The previews are software pictures of the draw list, and say so.
- **The Governor's relief with a trader inbound** is checked only through the twin run: no situation is raised, so relief is never weighed with a trader inbound. `MayBeHostile` in the relief's count has no test of its own.
