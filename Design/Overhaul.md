# Vector:Zero — The Overhaul: outpost first, visual 4X

The design of the overhaul of how the player plays Vector:Zero, as far as it has been decided. `GameDesign.md` says what the game is, and its decision log carries every decision recorded here; `Interface.md` says how today's screens look and read; `MvpPlan.md` says the order the build is made in. This document says what the overhaul changes.

**How to read it.** As `GameDesign.md` is read. Every statement is in one of three states, and the document keeps them apart:

- **Decided** — the owner has decided it.
- **Open** — not decided yet. A proposal that is waiting for an answer is open, and is marked **Proposed, not decided**.
- **Set aside** — considered and not chosen.

Where the owner gave a reason, it is written as **Why.** Where the owner chose without giving one, none is written; where the option chosen was the one recommended to the owner, the reason it was recommended is given as such, and it is not the owner's.

**Status.** The owner started the design session on 7 December 2026 and answered its questions the same day (D78 and the 89 after it), the readings stage A left on the day it paused (D168, D169, D170, D171, D172, D173 and D174), the look of the system map and the outpost (D175, D176, D177, D178, D179, D180, D181 and D182), and on 8 December the gates after A and the first session, step by step (D183, D184), and the star, Cradle as an ice moon and Hollin as a gas giant from the owner's playtest, the sun scaled with the zoom and the map's sizes ordered by true radius (D189, D194, D196, D197, D199, 2.17), and the 3D system view (D200, 2.18), and the defence module's name, the Shield (D198). On 9 December the owner made the system map one continuous view (D219), and on 10 December approved the design that implements it, 2.19 (D220, D221, D222, D223, D224 and D225), and answered what its build left open (D226, D227, D228, D229, D230, D231 and D232); from a playtest of main the same day, the owner settled surveys of known bodies, a close cross on every sheet, a shorter answer sheet, and moons drawn at every zoom (D233, D234, D235 and D236). What is open now is tuning, and the questions only play can settle (section 4). Stage A is mostly built (`MvpPlan.md`, "Paused"); the Ruler's Desk and its screens (`Interface.md`) are retired by SA.9 (D117), and the code they left behind was removed before G0 (D238).

**Paused, 7 December 2026.** The owner paused development with stage A short of its gate G0. `MvpPlan.md`'s section "Paused" says what is built, what is not, and what comes next. The owner's readings it listed are answered by D168, D169, D170, D171, D172, D173 and D174 (2.14).

**Mockups.** Static mockups of the overhaul were in `Design/Mockups/Overhaul/`; only the far colony's is kept, the rest superseded by D200, D201 and the UI review (removed on 10 December 2026; in git at `78e941f`, see `Design/Mockups/README.md`). They set the direction (D104), and they are illustrative and not a specification, as D49 said of the console mockup: where they differ from this document, this document is right.

## 1. What the overhaul is, and why

The owner asked on 7 December 2026 to move the game from today's mainly text- and list-driven screens to a more visual interaction on a traditional 4X setup, in which the player starts with a small outpost that grows over time.

Today's build starts in month 3 with the empire already built (D31), and is read on lists and two written clocks (D49, as amended by D58). The game the design describes begins as one small outpost (section 1 of `GameDesign.md`), whose first session D23 and D50 decided, and which the MVP did not build. The overhaul builds that start, and redesigns the interaction around it.

## 2. The decisions

### 2.1 Scope and reference

**Decided (D78). The overhaul covers both the start and the interaction.** The run begins as one small outpost and grows, as D23 and D50 already decided and as the MVP skipped by starting at Arden in month 3 (D31). The interaction is redesigned around that start. The outpost-first early game, building, surveying, founding settlements and a growing economy, is designed together with the visual interaction, not after it.

**Set aside:** an overhaul of the interface alone, on today's month-3 start; and the interface first, with the outpost later.

**Decided (D79). The visual interaction follows two traditional 4X references together.** A galaxy or system map with a screen per planet or colony, in the manner of Master of Orion and Stellaris; and a base builder with build queues and upgrade timers, in the manner of mobile 4X games.

**Set aside:** a free-layout outpost in the manner of a city builder.

**Decided (D99). The universe stays one star system.** The strategic view is the system map, D59's tilted map, and the bound groups play the part a 4X galaxy gives to stars. D79's "galaxy or system map" is read this way.

**Set aside:** a small cluster of star systems, which would need a compressed clock or another fiction for crossing between them, and would reopen 3.1 of `GameDesign.md`.

### 2.2 What is kept

**Decided (D80). Short visits are the one commitment held as hard.** A visit takes 5 to 10 minutes at any empire size, and nothing urgent happens at night (D10, and the fourth test of D33). The owner was offered three other commitments to hold as hard, that every fact carries its age, that standing orders lead and that the game is touch-first, and left all three open for trade. The owner then decided two of them: the age of a fact, drawn instead of written (D81), and touch-first (D83). Whether standing orders lead stays open for trade.

**It changes how the five tests of D33 are held, and not what they say.** D33 already makes them tests and not laws (D8). For the overhaul one of them, the fourth, is held as hard through D10; the third, every fact carries its age, is kept by D81 in a drawn form; and standing orders leading (the second test, with D7) is one the overhaul may trade against, saying so when it does. D33's text stands.

**Decided (D81). Light delay stays a rule, and is shown visually.** The delay stays in the rules. A near place is live and fully drawn. A far base or planet is drawn as it was last reported, with an age stamp, and fades as the report ages, instead of being shown as text cards and two clocks.

**Recommended because** light delay is what distinguishes the game from OGame, Stellaris and mobile base builders.

**Set aside:** softening the delay to long range only; and dropping it, so that information is instant.

**Decided (D93). A far base is drawn as last reported, and fades.** It is drawn exactly as the last report showed it, with an age stamp, and it loses colour as the report ages. Anything the report did not cover is drawn as an outline marked "not heard since". This is how D81's far place is drawn.

**Set aside:** a framed, dated snapshot of the last report; and a summary card of figures with no drawn base.

**Decided (D105). Contacts are drawn in the four states of a track, not as a cone.** The four states are held, on rails, bounded and lost (4.2 of `GameDesign.md`). A contact on the overhaul's map is drawn in one of them, each by one rule, as today. D49's setting aside of a cone of probability stands. The first mockups drew a "may be now" cone, and it is being replaced.

**Decided (D83). Touch-first stays.** Windows-on-ARM tablets come first, as `AGENTS.md` says. The base view and the maps are designed for fingers, and work with a mouse.

**Set aside:** touch and mouse on an equal footing; and desktop first.

### 2.3 Growth

**Decided (D82). The player runs the home base and the near colonies by hand; a far colony is handed to a governor.** The governor gets a build plan and priorities, and the player looks in when they choose. This is D9 and D51, regions with governors and one autopilot, given a face.

**Recommended because** one planet screen per colony makes a visit grow with the empire, against D10; and far is where orders are slow anyway.

**Set aside:** one queue for the whole empire, with planet screens for looking only; and a small number of big colonies.

**Decided (D90). The step from near to far is the bound group, by charter.** Settlements in the home bound group, light-seconds apart, are run by hand. Founding a settlement in another bound group needs a governor's charter, which is an item of research (D88), and that colony is governed. It builds on D37, under which a region is one bound group.

**Recommended because** it makes the move from commander to sovereign a choice the player makes.

**Set aside:** a fixed threshold of light-time; and the player's choice for each colony.

**Decided (D84). Progression is module levels plus a small research list.** A short list of about 10 to 20 items unlocks modules, ship types and better thrust, with one research queue beside the build queue. Its contents are open (section 4).

**Set aside:** module levels only, which was the recommendation, for the cost of content and the length of a visit; and a full branching tree.

**Decided (D88). Every item of research is an unlock.** Each item unlocks something the player then decides with: a kind of module, a type of ship, an option of thrust, a governor's charter. No item adds a percentage, such as "+10% output".

**Recommended because** of the fifth test of D33: a percentage adds balancing and changes no decision.

**Set aside:** mostly unlocks, plus a few upgrades that can be explained; and a mixed classic tree.

**Proposed, then settled by D108:** examples of items. The settler ship; low-thrust drives (D22); running dark; a long-range array; dug-in defences; convoy escorts; a governor's charter (D90).

**Decided (D89). Research happens at home, in a lab module.** It runs live at the home base, and its queue is set by hand there. It adds a Lab to the modules (section 3).

**Set aside:** labs in every colony adding up, with far output arriving at light speed; and research bought with delivered goods.

**Decided (D108). The research tree has four short branches, about 14 unlocks, and the player chooses the order.**

- **Reach:** Settler ship, then Freighter, then Governor's charter. It decides where to found a settlement, what to ship between groups, and when to step outside the home group.
- **Sight:** Deep array, then Picket buoy, then Survey drone. It decides how far out the player sees live, where to put sensor cover, and what to look at.
- **Drive:** Low-thrust drive, then Hard-burn drive, then Running dark. It decides fast and expensive against slow and cheap (D22), and whether to be seen.
- **Guard:** Guard ship, then Dug-in defences, then Convoy escort, then the Relief standing order. It decides what to defend, and with what.

Research costs Lab time and goods, and a higher level of the Lab opens a branch's later items. The Lab lists an item only once its rule exists, so the seven items without one are hidden from the build G0 is played on, and each returns to the Lab with its rule (D266). The charter is third in Reach, so a player who rushes it reaches it by the end of week 1 (D96), at the price of Sight and Guard. The Lab's levels, and each item's cost and time, are provisional in 3.1 and tuned on G0.

**Set aside:** one list in a fixed order, which gives no choice of order; and five or six smaller branches.

**Decided (D109). Research ends.** Once the tree is done, the Lab's work is over, and it can be torn down to free its site. By then the decisions have moved up a level, to regions, propellant and campaigns (D51's rule of scale). The Lab lists only the items whose rule exists (D266), so for the player the tree is done once those are researched. The Lab then says "Every item is researched.", while the core's own count of the whole tree is unchanged (D287).

**What it costs.** A Lab with nothing to do, and a universe with no endless research.

**Set aside:** turning the Lab to surveying the unclaimed groups; and repeatable late items, which would amend D88.

**Decided (D110). The governor's plan has three parts.** A dial: grow or arm (D112; it was first grow, arm or ship). A supply rule, such as "keep 10 days, send the rest home". And one named project the governor works towards, such as Shipyard 2. This settles, for the overhaul, the development policy proposed in 5.3 of `GameDesign.md`, and adds the project.

**Recommended because** the one project is what lets a player say a colony did what they told it, while the rest is not management by hand through a delay (D82, D101).

**Set aside:** the dial and the supply rule only, with the governor choosing every build; and an ordered list of builds, which means more taps, with every change delayed.

**Decided (D111). A governor has a temperament, chosen at the charter.** Cautious, steady or bold: a preset of the doctrine defaults the colony starts with, such as its accepted odds and what the governor asks for. It reuses doctrine, so it is cheap, and it gives each colony a character.

**Set aside:** identical governors; and named characters with traits and loyalty, a richer story but much more content.

**Decided (D112). The dial is grow or arm, and the supply rule alone ships.** It refines D110. The dial says what the governor builds, economy or defence. The supply rule alone says what leaves the colony. There is no "ship" setting.

**Recommended because** the "ship" setting overlapped the supply rule: without it there is no overlap, and one setting fewer.

**Set aside:** keeping grow, arm or ship, with "ship" meaning freighters, the Dock and pushed exports.

**Decided (D113). A governor is replaced by sending a new one.** The new governor travels from home by ship, and until they arrive the old one keeps the colony. Changing one's mind costs real time.

**Set aside:** replacing a governor by an order at light speed; and no replacing, with the temperament fixed for the colony's life.

**Decided (D114). What a governor may ask for.** Each request arrives on the rail as a drafted operation (D51), to send, alter or refuse. A governor may ask for any of four things:

- **Reinforcements:** guard ships from home, when a threat exceeds what the colony can meet.
- **Goods:** a convoy of materials or propellant, when its stores fall below the reserve.
- **A change of project:** a different named project, such as Defences when raiders are sighted.
- **Permission to found** a new settlement inside its own group.

The temperament (D111) shapes how readily a governor asks. What fills a quiet visit in week 2 is these requests, with the research picks and the base builds.

### 2.4 The base, the map and the rail

**Decided (D85). The home body is drawn with a fixed set of build sites.** More sites unlock as the base's command module grows. The player taps a site to build or to upgrade.

**Set aside:** a free grid layout; and an orbital station that grows ring by ring.

**Decided (D91). The screen the game opens on follows the empire.** While the empire is one bound group, the game opens on the home base view. Once the player holds a far colony (D90), it opens on the system map. This follows D23's arc from commander to sovereign.

**Set aside:** always opening on the base, with the map one tap away; and always opening on the map.

**Decided (D92). The event rail replaces the Briefing's "what needs me, and by when?".** It is a compact strip of cards along the edge of whichever view is open: decisions first, then news, then what is due. A card jumps to the place it concerns. The base and the map stay the main thing on screen.

**Recommended because** this answer is what keeps a visit to 5–10 minutes (D10). Without it, the player hunts across planets for what changed.

**Set aside:** markers on the map and the base only, with no list; and keeping a restyled Briefing page as a tab.

**Decided (D100). Tapping a body on the system map zooms into its planet screen.** The planet screen is D85's base view for that body. Back zooms out. *Amended by D177 (2.15): a tap selects the body and shows its card; "View base" zooms.*

**Recommended because** it reads well on touch, and is cheap with D59's orthographic view.

**Set aside:** a continuous pinch from the system down onto the base, which is the most work; and a separate screen opened with no zoom.

**Decided (D101). On a governed far colony's planet screen, the player sets the plan only.** The player changes the governor's build plan and priorities (D82), and the change travels at light speed, like any order. There is no building site by site there. The screen is drawn as last reported (D93).

**Set aside:** setting the plan, or queuing a specific build, as a delayed order.

**Decided (D102). The planet screen's layout.** The body is drawn large in the middle, with its build sites around its rim and on its surface. The player taps a site to build or to upgrade it. The layout works in portrait and in landscape.

**Set aside:** a horizon view, with the surface side-on and the modules standing on it like a skyline; and a top-down patch of surface, with the sites as pads.

**Decided (D103). Where the event rail sits.** On a tablet or the desktop in landscape, the rail (D92) is a column of cards on the right edge. On a phone, or a tablet in portrait, it is a horizontal strip along the bottom.

**Recommended against the drawer because** "what needs me" would no longer be readable at a glance (D92).

**Set aside:** a bottom strip in every layout; and a pull-out drawer behind a badge.

### 2.5 The first session

**Decided (D94). The starting outpost.** The run begins on a moon inside the home bound group (Cradle, D107). The base starts at Command level 1 with six build sites (D85), three of them built: Command, Mine 1 and Ice works 1. So Command, Mine and Ice works exist; the full list of modules is D97's (section 3).

**Recommended because** it fills the first session with choices about the other three sites.

**Set aside:** an emptier start, with only Command built; and starting on a planet with 8 to 10 sites.

**Decided (D95). Build times grow slowly and steeply.** Level 1 takes minutes, so D23's fast near and D50's first session hold. The top levels take days.

**What it costs.** A slower game, in which the build queue (D50) carries more of the growth, and in which a visit has to find enough to decide while builds run.

**Set aside:** the recommended curve, which ran from minutes to hours to about a day at the top; and a faster curve that stays within a few hours.

**Decided (D96). The governor's charter (D90) can be researched by the end of week 1.** The near game hands over to the governed far game before the near moons run out of things to do.

**Set aside:** weeks 2 to 3; and the first days.

**Decided (D106). There is no research until a Lab stands.** The first decision on the rail is what to build on the three free sites (D94), with the Lab among them. The first choice of research appears once a Lab is built.

**Amended (D182).** The choice of what to build on the free sites is shown on the rail as a hint, not a decision: it has no clock, and it is not counted with the decisions.

**Set aside:** starting with a Lab already built, four of six sites; and slow research at Command before a Lab.

**Decided (D184, 8 December 2026). The first session, step by step.** On D94's outpost at Cradle, against D50's contract. The times are D95's curve as 3.1's tables give it:

- At the start, queue Mine 2 (21 minutes: the Mine's level 2 is step 2) and Shipyard 1 (8 minutes: step 1). Command 1 has one crew, so the two build one after the other (3.1, the modules).
- Build a survey ship (20 minutes, 3.1's ships) and send it to Veil, the near moon. It flies 3 h 33 at 1 g (3.1's ships and layout): the thing due within hours. *Amended by D195: with Cradle and Veil real moons, in conjunction at the start, it flies 3 h 29 on day 1 (measured).*
- Build Array 1 (8 minutes: step 1), which shows the first old light: a drive plume stamped hours old.
- Build a Lab on a free site (8 minutes: step 1, D106) and research the settler ship, due tomorrow: a tier 1 item takes 12 hours (3.1, research).
- Set a standing answer for unknown ships, and see "next news" on the rail (D92).
- On day 3, a raider scout is sighted two days out: it launches at 10:00 on day 3, 0.5 AU out at 1 g, and arrives on day 5 (3.1, the scripted raids).

The owner gave no reason, so none is written. 3.1's figures are provisional until G0, and these times move with them.

**Amended (D190).** The research step queues a second item: the settler ship, then the guard ship, so the standing-answer step finds three things in flight (2.17).

**Amended (D192).** After the survey at Veil, a step sends the survey ship on to Marrow (2.17).

**Amended (D262, 12 December 2026).** The builds are reordered so that the first sitting has no long wait: a Shipyard and Array 1 at the start, the Lab once the Shipyard stands, and Mine 2 last, once the Array stands. The first opportunity arises 7 minutes in, inside the first session. A newcomer on the hints is done with these steps 29 minutes in, and never waits more than 8 minutes (measured; ADR-042). The times above are unchanged.

### 2.6 The mockups and the working names

**Decided (D104). The mockups set the direction.** The look and the structure of the mockups in `Design/Mockups/Overhaul/` are the direction: the base with its sites around the body, the site sheet, the tilted system map with the bright, live home group against greyed far places, the far colony's planet screen with the governor's plan, and the rail. They remain illustrative and not a specification: D49's rule stands, and where they differ from the documents, the documents are right. Their figures, costs, queue slots, Habitat caps and the controls of the governor's plan are placeholders, not decisions.

**Decided (D107). Working names.** The star is Valen. The home group is Hollin, a gas giant, with Cradle as the moon the run starts on and Veil as the near moon. The far group is Tessaly, with the colony Tessaly Reach. Marrow is an unclaimed group. They are working names, used in the design from now on, and can change later. Arden's names are unchanged: Arden stays the test scenario (D86).

**Amended (D144).** B founds its governed colony at Marrow, not at Tessaly Reach as D107 and the mockups name it; Tessaly stays the further group for later. D107's text and the mockups are not rewritten.

**Amended (D185).** Marrow has a circular orbit of its own, 0.6 AU outside Hollin's and in line with it at the start of the run, where it shared Hollin's orbit, 0.6 AU behind it (2.17).

**Amended (D193).** Hollin is a super-Jupiter of 8 Jupiter masses, and Marrow is its distant moon, 0.6 AU from it on a retrograde orbit (2.17).

**Amended (D195).** Cradle and Veil are real moons of Hollin, on prograde circles of 2.0 and 2.4 million km round it (2.17).

### 2.7 Today's build, and the work in flight

**Decided (D86). Arden in month 3 stays, as a test scenario.** The new game starts at an outpost. The Arden month-3 scenario remains, for testing the rules (G1's sweeps) and as a reference for what an empire grows into. It changes where a new run begins, which D31 set at month 3 for the MVP.

**Decided (D87). The work in flight on today's screens is on hold.** The tutorial build (MvpPlan S4.20, `Tutorial.md`) and G1's play half stay on hold. Nothing new is built on today's screens until the new interaction is decided, and the tutorial is then redesigned for it. G1's sweeps go on, on the Arden scenario (D86).

### 2.8 The first playable

**Decided (D115). Two stages, A then B, each with its own gate.**

- **A, "the first week".** Played in real time for 7 days. In: the home group only (Cradle and Veil, D107); the modules a first week needs; the build queue; the Lab and the first items of research; a survey ship, and a settler founding on Veil; the rail; and a scripted raider scout on day 3, with at least a day of warning (D50). Out: governors and far colonies.
- **B, "through the charter".** A, plus the charter, one far colony with a governor (D110 to D114), freighters and convoys between groups, and the system map with its faded far places. Played for 2 to 3 weeks; it tests the week-2 risk. B's gate is D141's, its start D142's and its scope D143's (2.12).

**What it costs.** A good first week says nothing about week 3, so A answers only whether people come back.

**Set aside:** going straight to B as one stage, with one gate and later first feedback; and A alone, planning B after A's results.

**Decided (D116). Gate G0, "the first week", for A.**

- **Pass:** each player returns on at least 5 of the 7 days without being asked, and the visits a day hold steady from the first three days to the last three. And a newcomer finishes the first session, D50's three things in flight and one standing answer, with only the hints in the game.
- **Change course:** if the median visit is longer than 10 minutes by day 4, the median of day 4's own visits (D168), the build queue and the rail are revisited before B. Visit length is measured, but it is not a pass criterion.

**Set aside:** visit length as a pass criterion; and "every visit ends with something in motion and a next-news time" as a criterion, which the owner did not choose.

**Decided (D117). The list screens are retired when A's screens replace them.** What goes: the Briefing, the order composer, the regions, what's coming, the drill, and the capture of the native dashboard. They stay until A's base view and rail are playable, and then go in one change, with the application smoke test in CI moved onto the new screens. Arden's G1 sweeps run headless and are unaffected (D86).

**Set aside:** retiring them now, which leaves no playable build until A lands; and keeping them for players as a list mode.

**Decided (D118). A teaches through the chamberlain's hints on the rail.** D67's chamberlain gives short first-encounter hints as cards on the rail: the first build, the first research, the first old light, the first threat. The real tutorial reuses them later.

**Set aside:** no teaching, with testers told in person; and designing the tutorial first.

**Decided (D119). G0 is played by the owner and at least one newcomer** who has not read the design. "Finishes the first session with only the hints" is judged on the newcomer.

**Set aside:** two or more newcomers; and the owner alone.

The tasks for A are in `MvpPlan.md` 2.1 (D124), and those proposed for B in 2.2.

### 2.9 The tuning's findings

The owner decided these on 7 December 2026, after the model of 3.1 had been run against the first tables.

**Decided (D120). A stream of opportunities fills the quiet visits.** This gives D24's optional opportunities a supply. They arrive steadily from the world: a survey find, a trader's offer, a derelict, a body worth claiming. Each one is optional, quick to decide, and expires. The provisional rate and mix are in 3.1. Through G1B the stream keeps every kind; after G1B, claims, and survey finds met when no research is under way, leave it (D266).

**Why.** The model showed that the quiet visits come from the content ceiling, not the pace. Cradle has nothing left to build from about day 12.

**Set aside:**

- "Week 2 belongs to B" on its own.
- More to build at home, which means more content to write and balance.
- Recurring raider pressure.

**Decided (D121). Attendance does not pay, and that is accepted.**

- Two visits a day is enough. Extra visits are for pleasure, not advantage.
- D10's "a few visits a day" is read as the comfortable rhythm, not the optimum.
- It follows pillar 4: being at the screen at the right hour buys nothing.
- An opportunity therefore expires later than the longest gap between a busy player's visits.

**Set aside:** tuning so that three or four visits a day beat two by a small margin.

**Decided (D122). The day-3 contact is a scout, beatable with warning.**

- It is weaker than one guard ship.
- A player who answers it in person, with the day of warning, always holds.
- The first raid that can really hurt comes later, in week 2.

**Set aside:** a real test decided by the order of research; and a scout that only watches.

**Decided (D123). Scale is retuned in B, not now.**

- A's figures stand, because A has no war beyond the scout.
- The price of strength, or the Mine curve, is set when B is planned, against Arden's fight rules.
- The model measured about 32 materials a day by day 14, against Arden Home's 10.

**Set aside:** lowering Mine output now; and raising the price of strength.

### 2.10 Stage A's plan, the trader, builds, and the stores

The owner decided these on 7 December 2026.

**Decided (D124). Stage A's plan is adopted.** The tasks of `MvpPlan.md` 2.1, SA.1 to SA.10, and then gate G0, are the plan for stage A (D115).

**Decided (D125). A trader's offer in stage A works by a trader's ship calling.** Accepting an offer (D120) brings a trader's ship to Cradle, and the goods change hands when it docks, hours later. The ship is visible on the map.

**Why.** It keeps D45: nothing changes hands except by convoy, a trader's goods included.

**Set aside:**

- An instant swap, in stage A only.
- No traders in stage A.

**Decided (D126). A build is paid when it is ordered, and can be cancelled.** Its goods are taken when it is queued, so the queue never stalls overnight for want of goods. A build that is still waiting can be cancelled for a full refund; a build under way can be cancelled for half its cost, rounded down to whole tenths of each good. Cancelling frees the build's site, its staff and its queue slot.

**Set aside:**

- Paying when it is ordered, with no way to cancel.
- Paying when a crew starts the build, so that the queue can stall.

**Decided (D127). In stage A, output above a store's limit is lost.** The rail warns when a store is full. D45's policy of spending or shipping what lies above the limit comes with convoys, in stage B.

**Set aside:** pausing production when a store is full.

**Decided (D128). The start's stores sit below Command's limit.** The run starts with 100 materials and 40 propellant, against Command 1's limits of 150 and 60: about two-thirds, so nothing is lost in the first hour and the first screen shows no warning that a store is full.

**Why.** With D127, starting at the limit warned that both stores were full and lost Mine 1's output from the first minute.

**Set aside:**

- Raising Command's limit.
- Keeping the stores full, as a nudge.

### 2.11 Answering the first raids

The owner decided these on 7 December 2026, after D128's start left the day-3 scout winning in the model.

**Decided (D129). Fix the model first.** The model's in-person answer to a sighting (D122) uses D126's cancels to fund defence: at the first visit after a sighting, before spending anything else, it cancels module builds, waiting ones first for their whole cost and then ones under way for half, to fund the guard ship and then Defences. The game is retuned only if the scout still wins after that.

**Decided (D130). The guard ship costs materials only:** 30 materials and no propellant. The figure is a guess, at or near the owner's 30, that the model supports. Propellant stays the good for moving and for industry.

**Decided (D131). Defences take no build site.** They are the base's walls: levelled like a module, but never on a site, so they never count against Command's sites.

**Why.** Every base can always dig in, and site planning stays about the economy.

**Decided (D132). The charter's timing (D108) is decided after the rerun.** Research costs are retuned only if a rushed charter still lands after day 8.

**Decided (D133). Defences 1 needs no research, and only Command 1.** Every base can build its first level of Defences at any time, from the start; the Dug-in defences research unlocks level 2 and up, which also need whatever Command level the tables set. The Dock keeps its own rule, Command 2.

**Why.** With the guard at 30 materials, no run could pay for one by the scout, and Dug-in defences was not researched in time. A first dug-in point that needs no research and no Command 2 held the scout while it was half a point (3.1).

**Decided (D134). The day-3 scout has one point of strength, not half.** Points stay whole, as GameLogic holds them. The model's fight follows GameLogic's: a guard at its own settlement counts its dug-in points, a settlement with no guard has no defender and is besieged, and one guard ship dug in at Cradle makes the scout refuse battle at 3:2 and go home.

**Decided (D135). A base's Defences defend it with their dug-in points even when no ship stands there.** With no guard, the walls are the defender, dug in and there first; the raider decides first, at 3:2, whether to fight them. With a guard, the guard's points and the dug-in points add up. Dug-in points come only from Defences' levels, none at level 0. This applies to bases only, not to Arden's settlements.

**Decided (D136). A fight at the walls costs the base Defences levels.** Each dug-in point the walls lose in a fight takes the Defences level down, so that the level's dug-in points equal what is left. The lost levels are rebuilt at their normal cost and time. Losses follow `CommonLogic::Fight`: at double strength or better the stronger side wins outright and loses half the loser's strength; otherwise each side loses half the other's points, and at least 1. With a guard and the walls together, the losses fall on the ships first, then on the walls. So a 1-point scout against Defences 1 is destroyed, the walls hold, and Defences drop to 0.

**Why.** Under D135 the walls lost nothing, so a fight at them cost the base nothing and the week-2 raid no longer hurt a rushed player (3.1).

**Decided (D137). One lost Defences level is enough harm for stage A.** Under D136 the week-2 raid costs a rushed player one Defences level, and a balanced player nothing (3.1). That is accepted for A, and nothing is retuned now.

**Why.** Stage A tests whether the player digs in. How hard a raid hurts belongs to B's retune of scale (D123).

**Decided (D138). The first week is the default launch now.** A plain launch of VectorZero.exe starts, or restores, the first week in `%LOCALAPPDATA%\VectorZero\FirstWeek`, on the base view and its rail, as `--base` did. The Ruler's Desk moves behind `--desk`, with its own folder, its screens and the drill. `--base` is still accepted, and changes nothing. `--dev` still reaches the Briefing and the old screens. This brings D117's switch of the default forward; SA.9 still retires the old screens and the drill.

**Amended by SA.9 (D117), 8 December 2026.** The old screens and the drill are retired, and with them `--desk` and the Ruler's Desk's launch. `--dev` no longer reaches the Briefing or the old screens, and a launch runs the first week only. `--base` is still accepted and changes nothing.

**Why.** The owner wants to play the new game by default now, even though the rail's raid cards and the ship orders are still to come.

**Decided (D139). The trader's ship starts near Hollin, in the home group.** A trader's offer, taken, sends a trader's ship from the home bound group, so that it docks at Cradle within hours, as D125 says: from Veil, 3 h 33 at 1 g. The offer still arises at Marrow. *Amended by D195: with Cradle and Veil real moons the leg depends on the date, 3 h 38 to 11 h 58 at 1 g over the first three weeks (measured): still hours.*

**Why.** From Marrow, where the offer arises, the ship took more than two days to dock, which is not D125's "hours later".

**Decided (D140). The trader's ship becomes visible on the map with SA.8's map work, not before.** Until then the ship is not seen, and a trade shows on the rail as news when the ship docks. ADR-032 holds the plan: a neutral trader empire or a new kind of contact, with the Governor changed so that a trader is no threat.

**Why.** Making the ship a contact touches the sensors, the tracks and the Governor's threats, which is more than the hooks of stage A should carry; SA.8 builds the map it is seen on.

**Decided (D163). A raid is one story.** When raiders arrive and lay siege, the card for the inbound ships gives way to the siege's card, which belongs to the same raid. "Raid on Cradle: over" appears only when the siege ends, whether the raiders are beaten off, sack the base or are paid off. It never appears at their arrival. Until then, the raid's arrival is not news on its own. A raid that lays no siege, because the walls or a guard turned it back or it went home, is over when it arrives, as before.

**What it means at Cradle.** A home is never taken, and its siege clock is 7 days, not an outpost's 24 hours. An undefended Cradle that never answers is besieged by the day-5 scout from day 5 until a sack on day 12, and the week-2 raid arrives into that siege on day 11. D167 settles what follows the sack.

**A raid that arrives into a standing siege is carried on by it,** whether it laid the siege or joined it. Two raids carried by one siege end together, as one card.

**Decided (D284). The siege and its recovery are told for their whole length.** These are the owner's choices of 14 December 2026, for C-06.
- **The siege's card.** Once the siege is heard, its card stands in Next news until the sack, at the sack's hour. It is not counted as a decision. "Cradle under siege: Raiders take the stores at Day 12 09:42. Help that beats them, or paying them off (50 materials), ends it." The price is the answer sheet's own Buy them off, read when the card is drawn.
- **The recovery's card.** After a sack, "Cradle recovering" stands in Next news until output returns, at that hour: "Output returns at Day 19 09:42. The raiders took the stores above the reserve."
- **Each hour is stated once,** in the game's clock, and not counted down.
- **On the map,** a raided contact is named RAIDERS. Its line reads "inbound for Cradle · Day 4 09:42" while it is inbound, with the same hour as its decision's card, and then "besieging Cradle". Once its raid is over, its course and corridor are no longer drawn. The home base's line reads "under siege since …", then "recovering until …", then "live".

**Why.** When the day-5 scout reached an undefended Cradle and laid siege, the rail called the raid over while Cradle was under siege.

**Decided (D289). The threat's sheet says what each answer needs and what it costs, and standing orders have a place at rest.** These are the owner's choices of 14 December 2026, for C-09.
- **What you have there.** The sheet's first line says what the struck place has, from the last reports: "At Cradle: no Shield · no guard ship.", "At Cradle: Shield 1 · no guard ship.", or "… · guard strength 3." The Shield clause is left out where no report of the outpost exists. The line predicts nothing.
- **What each answer costs.** Raise the alert: "Ships stay in port; Cradle makes a quarter less." The share is the alert's own output ("half" at 50%, otherwise a percentage). Pay them to leave: "Raiders take 40 materials and go." Its price is the one the siege's card names (D284).
- **What it would do now.** Where an answer needs a guard and the place has none, its line says so: "Now it would raise the alert: no guard there." A guard not yet reported counts as none.
- **The chosen answer** opens to what it does and what it risks.
- **At rest,** the home base carries one line, "Standing orders · Raise the alert ›", that opens the standing orders' sheet. The name is the region's standing answer to unknown ships.

**Why.** The sheet did not say that an answer needs a guard ship, did not show what raising the alert costs, and did not name the Shield; and the standing orders could be opened only from a threat (P-12).

**Decided (D167). After a sack at home, the raiders leave with their plunder, and the raid closes as "sacked".** There is one sack, and the siege ends with it. The rail's card reads "Raid on Cradle: over — sacked" and says what the raiders took. This applies to the overhaul's bases only, as D135 does; Arden's homes keep their siege.

**Why.** Under the old rule a home's siege clock simply started again after a sack, with the raiders still there. At Cradle's 7-day clock the scout's siege, laid on day 5 and sacked on day 12, would then run on to a second sack on day 19, past stage A. With D167 the siege ends at the sack instead of outlasting A, and the harm stays bounded, in keeping with D137's small harm in A.

**Set aside:**

- The raiders leave after a set number of sacks.
- The siege goes on until it is answered: beaten off or paid off.

**Noted, not decided: the length of a home's 7-day siege is left to G0's tuning.** Whether a week under siege is too long for stage A is a question for the measured play of G0, not for the model now. D172 (2.14) has since decided so.

### 2.12 Stage B's shape

The owner decided these on 7 December 2026, when stage B was planned: its gate, start and scope (D141 to D143), then the questions its plan raised (D144 to D162). The tasks for B are in `MvpPlan.md` 2.2. Each **Why** in this section is the Why, as adopted by the owner from the conductor's draft.

**Decided (D141). B's gate: returns hold into week 3.** Each player keeps returning on at least 5 of 7 days, without being asked, through week 2 and through week 3, as G0 asks of week 1 (D116); and each player founds a governed colony by day 28 (D90, D212). The model's measure of empty visits, about 1 visit in 10 in week 2 (3.1), is checked against SB.12's logs, which count the empty visits by week through day 28 (D263), and it is not a pass criterion. The gate is `MvpPlan.md`'s G1B. This settles the open item on B's gate.

**Why.** D115 put the week-2 risk on B, and says that a good first week says nothing about week 3. A gate on returns through weeks 2 and 3 asks the same question G0 asked of week 1, at the weeks the risk lives in (section 4, item 6).

**Set aside:**

- The share of empty visits as a pass criterion. It is the model's figure, and the model plays no real player (3.1).
- Returns alone, with no colony founded: a run that never takes the charter has not been through it.

**Decided (D142). B starts from the player's own stage-A save.** B continues the run each player began in A, charter and all: the 2 to 3 weeks are one run. A's save format must therefore carry forward into B. A's format is extended in place through stage A, as SA.1 to SA.5 did with format 12 (ADR-006); D193's moons took format 13, which is what the build G0 is played on writes. B moves to the next format number, 14, with a stated rule for loading a save of A's (D193, ADR-054).

**What it costs.** For the first time a save is converted rather than refused. ADR-006 and `MvpPlan.md` 3.7 have refused every format but the one that wrote the save; B's build loads 13 and 14, and refuses the rest, format 12 included. A's format is fixed from the build G0 is played on: a change to format 13 after that strands the testers' runs.

**Why.** It follows from D115's two stages: B tests the weeks after the first, and a run that began again at day 1 would spend B's first week replaying A's.

**Set aside:**

- A fresh run for B that starts at day 1 on B's build.
- A scripted start at the charter, around day 8, which would skip the week the player built.

**Decided (D143). B's scope: 2.8's list, with one far colony.** B builds:

- one charter (D90, D108);
- one governed colony, in one bound group other than Hollin;
- freighters, and convoys between the two groups (D21, D45);
- the governor's plan (D110, D112), the temperament (D111), replacement by travel (D113) and the governor's requests (D114);
- the system map, with its far places faded and drawn as last reported (D93, D101).

Several colonies are set aside for B. The colony is founded at Marrow (D144).

**Set aside:** more than one governed colony in B.

#### B's questions, answered

The owner answered the questions B's plan left open on 7 December 2026, adopting the conductor's recommendation on each, with Marrow named for the colony (D144). The options set aside are the draft's alternatives.

**Decided (D144). The colony is founded at Marrow, and Tessaly stays the further group for later.** Marrow is 0.6 AU and 5 light-minutes from Hollin. A settler at its 0.3 g reaches it in 4 d 1 h (3.1's flights, measured). With the charter on day 8 rushed and between day 10 and day 11 in normal play (3.1), a settler built ahead and sent at once founds there, after its two days, around day 14 rushed and day 17 normally: worked from 3.1's figures, not run in the model. The colony feels far through governance and summaries (D145), not through light-hours. This amends D107 and the mockups (D104), which name Tessaly Reach as the governed colony; their text is not rewritten. *Amended by D212 (3.1): run in SB.1's model, the settler waits days for propellant after the charter, and the founding falls between day 19 and day 23.*

**Why.** Tessaly, at 34.8 AU and 4 h 49 of light, takes a settler 30 d 19 h at 0.3 g, and even a 1 g ship 16 d 20 h (measured), so no colony could be founded there inside B and D141 could not be passed. And any group a 0.3 g settler reaches inside a week lies within about 1.8 AU, 15 light-minutes (worked by 3.1's rule of `2√(d/a)`): light-hours of delay and a colony founded inside B cannot both be had.

**Set aside:**

- Tessaly as laid out, unreachable inside B.
- Tessaly moved in, which brings its delay down to minutes as well.

**Decided (D145). A governed colony reports as a far region does, whatever its distance.** It sends the daily summary (D9, D60), and anything that has a clock breaks through at once (D51). Its screen is drawn from those reports, and ages through the day (D93).

**Why.** "Governed" is the charter's line (D90). At Marrow's 5 light-minutes a colony that reported every change, as Cradle's outpost does (ADR-034), would be drawn almost live, and D93's fading would barely show.

**Set aside:**

- Every change, as at home, with its 5-minute stamp.
- By light-time, at ADR-011's hour, under which Marrow counts as near.

**Decided (D146). A new colony starts as a founding in A does.** Command 1 (ADR-032), with Marrow sized as Veil is, two sites fewer and Command 4 at most (a guess); its own region, with empty stores but for a cargo the settler carries from home, sized in SB.1's model.

**Why.** It reuses the founding A already built, and leaves the governor something to build from the first day.

**Set aside:**

- Cradle's start (D94): Command, Mine and Ice works at level 1.
- Empty stores, with the first goods arriving by convoy only.

**Decided (D147). What the governor builds with the dial.** The project first, whenever the stores above the supply rule's keep can pay for its next level. Then, on grow, the cheapest useful level of Mine, Ice works, Depot, Habitat or Command, as the model's greedy player chooses; on arm, Defences, then guard ships once its Shipyard can build them.

**Why.** The project is what lets a player say the colony did what they told it (D110), and one rule for the rest is the rule the model already plays.

**Set aside:**

- A fixed build list for each setting of the dial.
- A mix weighted by the temperament (D111).

**Decided (D148). The supply rule, and D45's policy for what lies above a store's limit.** One rule per region: "keep so many days of each good, and send the rest to" a named region. The days are 2, 4 or 7 (D240), counted in days of the region's own output of that good, and never keep less than the store's reserve (D216). A freighter loads only at its base, and leaves only with a full load of 30 units of what lies above the keep, materials first; its flight is paid from what lies above the propellant's keep (D241). Once it has unloaded it returns, empty, to the region it was sent from (D217). At the colony it is the governor's rule (D110), set by the colony's plan, which starts by keeping two days and sending the rest home (D240). At home, what lies above the limit is still lost, with A's warning (D127), until the player sets the same rule there, from a line at the foot of home's ships panel shown once the seat has heard of a colony (D259). A rule can be lifted, and a lifted region keeps all it makes, as one with no rule does (D260). This is the policy D127 deferred to B.

**Why.** One rule serves both regions, and nothing at home changes behind the player's back.

**Set aside:**

- At home, shipping the surplus to the colony by default.
- Spending the surplus on the next build in the queue.

**Decided (D149). Convoy escort is ADR-012's Escort aim, unlocked by research.** The Convoy escort item (D108) unlocks the Escort aim for a guard ship. A convoy is met only at the ends of its flight (ADR-011). B scripts no raid on a convoy.

**Why.** It reuses the escort already built, and B's threat is the raid on the colony (D150).

**Set aside:**

- A scripted raid on a convoy at the colony's dock in week 3.
- Convoy escort left out of B.

**Decided (D150). B's raids.** A's raid on day 9 stays. One scripted raid falls on the colony in week 4: strength 1, launched at 10:00 on day 24 from the raiders' base and landing at 22:38 on day 26 (D213, 3.1). It is sized so that a colony with neither Defences nor a request for reinforcements answered is besieged and sacked, Arden's half of what lies above the reserve (3.1), and a colony that digs in or is reinforced holds. That is the harm D137 deferred to B, inside D12's week. The raid stands so through G1B, whose logs are read for who was away when it fell (D267).

**Why.** It tests the governor's temperament and its request for reinforcements (D111, D114) against a real loss.

**Set aside:**

- Raids on the home group only.
- A raiders' base that can be found and struck, as Arden's is.

**Decided (D151). A far colony's timers run as fast as any base's.** One curve (D95) for every base.

**Why.** A governed colony is slow because it is far, not because its timers differ.

**Set aside:**

- A step faster at the colony, so that it grows inside B.
- A colony that starts at higher levels.

**Decided (D152). The home group's settlements stay hand-run after the charter.** Cradle and Veil are run by hand as before (D82, D90). Only the screen the game opens on changes (D91).

**Why.** D90 draws the line between hand and governor at the bound group, and the charter does not move it.

**Set aside:**

- Veil handed to a governor too.
- The home group as a governed region, governed from the seat.

**Decided (D153). D123's retune of scale lowers the Mine curve's upper levels.** A point of strength stays at Arden's 20 materials. The new curve is set on SB.1's run, after G0, since it changes A's figures. The model measured 26 to 28 materials a day by day 14, against Arden Home's 10 (3.1). *Amended by D214 (3.1): the curve is the flatter one, 6, 8, 9, 10, 11, 12, 13 and 14 materials a day for Mine 1 to 8.*

**Why.** 3.1's units are Arden's, so that a raid, a sack and a guard mean the same in both; the Mine curve is a chosen guess, and the price of strength is not.

**Set aside:**

- Raising the price of strength.
- Both, by smaller steps.

**Decided (D154). B runs to day 21.** It is weeks 2 and 3 of the run, the span D141 judges. The colony is governed for a week or so (D144). *Amended by D212 (3.1): B runs to day 28, its set-aside below, since on SB.1's run the colony is founded only between day 19 and day 23.*

**Why.** It is the span the gate is stated over.

**Set aside:** running to day 28, so that the colony is governed for a fortnight, with week 4 measured and not judged.

**Decided (D155). Loading an A save resumes the run where it was saved.** A run's clock is the wall clock (ADR-015), so a G0 save opened weeks later in B's build would catch up those weeks. Loading it into B's build moves the run's clock anchor so that the run resumes at the moment it was saved. The pause is logged, and its days do not count against returns.

**Why.** D142 makes A and B one run, and a run that caught up a pause between builds would begin B with weeks nobody played.

**Set aside:**

- B's build ready before G0 ends, so that the run never pauses.
- Catching up the pause, as any absence is.

**Decided (D156). The temperament is chosen when the settler is sent,** since the governor sails with it, and again for each replacement (D113). This reads D111's "chosen at the charter".

**Why.** A temperament belongs to a governor, and the charter is one item of research for the empire.

**Set aside:** choosing it once, when the charter's research is done.

**Decided (D157). A new governor travels as an errand of any ship from the home Shipyard.** The survey ship is the cheapest, and reaches Marrow in 2 d 5 h at 1 g (measured).

**Why.** It needs no new kind of ship, and D113's real time is the flight.

**Set aside:**

- A ship kind of its own.
- Only in a settler.

**Decided (D158). What sends B back for change.** If more than about 1 visit in 5 is empty in week 2 or in week 3, the ceiling 3.1 checks D120 against, the stream of opportunities and the governor's requests are revisited before more is built. It adds a change of course to D141, which set none. Beside the count, the gates' report prints the player's answer to "Did you want this visit?" for each visit, and whether a card or the player began each order (D264). None of them is a pass criterion.

**Why.** It is the ceiling the model already holds the stream to, so the gate and the model read the same measure.

**Set aside:** no change of course, as D141 alone gave.

**Decided (D159). G1B is played by G0's players, on their own saves** (D142). A player who missed G0 starts at day 1 on B's build.

**Why.** D142 makes B the continuation of A's run.

**Set aside:** fresh runs for everyone.

**Decided (D160). The colony's group gains a second small body,** so that all four of D114's requests can arise, permission to found among them. Marrow and Tessaly each hold one body (ADR-033).

**Why.** Without it the fourth request can never be made.

**Set aside:** leaving the fourth request out of B.

**Decided (D161). Upkeep stays out of B,** unless SB.1's run shows it changes something a player sees. 3.1 kept it out of A, to wait for B's fleets.

**Why.** In A the model found it changed nothing a player sees (3.1); a rule with no visible effect is a rule to explain for nothing.

**Set aside:** upkeep from B, at a rate SB.1 measures.

**Decided (D162). The stream of opportunities goes on through weeks 2 and 3** at A's rate, at Cradle (D120). The colony gets none in B.

**Why.** It keeps what the model measured for week 2, and the colony's visits are filled by its governor's requests.

**Set aside:** opportunities that arise at the colony and reach the seat at light speed.

### 2.13 The system map and the planet screens (SA.8)

The owner decided these on 7 December 2026, while SA.8 built D100's zoom. D163 is another task's. Each **Why** in this section is the Why, as adopted by the owner from the conductor's draft. ADR-037 holds the engineering.

**Decided (D164). A body without a base of the player's opens a body sheet, not a planet screen.** Tapping it zooms onto it, as D100 zooms onto a base, and opens a sheet over the map: what the survey has found, its build sites once it is surveyed, and "Send a ship here" with the errands that fit it: survey, found, move. There is no planet screen until there is a base. In Valen's home group today the one such body is Veil. Hollin is drawn as the group and is no body of the map, and the group has no other moon (ADR-033).

**Why.** A planet screen is where a base is built, and an empty one has nothing to build. What the player can do at a body without a base is send a ship there, and the sheet says which errands fit.

**Set aside:**

- An empty planet screen with greyed-out sites.
- Bodies that cannot be tapped.

**Replaced (D177).** The body sheet is replaced by the body card of 2.15: tapping any body selects it and shows its card, with "Send a ship here", and nothing zooms on the tap.

**Decided (D165). In A, the way out from the base view to the map is a "System" button, and a pinch out past the base's widest zoom.** The pinch is a discrete step: past a threshold it goes out to the map, and it does not scale the base on the way. It is not D100's set-aside continuous pinch. The game still opens on the base while the empire is one bound group (D91).

**Why.** A button can always be found, and a pinch out is what a touch player tries first. A discrete pinch costs almost nothing, where the continuous one is the most work (D100).

**Set aside:**

- A button only.
- Back only.

**Amended (D175).** The tabs of 2.15 replace the "System" button; the pinch out stays, as a shortcut.

**Decided (D166). There is one send-ship sheet.** The ship-orders work builds the orders to build, cancel and send a ship, and the rules both halves share, then a ships strip on the base view with a send sheet whose destination is chosen from a list. A body sheet's "Send a ship here" (D164) opens that same sheet with the destination filled in.

**Why.** One sheet means one set of refusals and one way to read a flight's cost and time, wherever the send starts.

**Set aside:** sending only from the map.

### 2.14 The readings left by stage A

The owner answered these on 7 December 2026, while development was paused short of G0. They are the points the building of stage A could not settle, each recorded where it arose and listed in `MvpPlan.md`'s section "Paused". The Whys of D164 to D166 in 2.13 were confirmed with them. The logs' run clock was found not to be a design question, and is a fix among the next steps there. Each **Why** in this section is the Why, as adopted by the owner from the conductor's draft.

**Decided (D168). D116's "the median visit is longer than 10 minutes by day 4" means the median of the visits on day 4 itself.** `Tools/G0Report` prints it as day 4 on its line of medians a day, and says that is the criterion.

**Why.** By day 4 the novelty is gone, so the question is whether visits are still long. Days 1 to 3 are long anyway, from learning the game.

**Set aside:**

- The median over days 1 to 4.
- Either reading tripping it.

**Decided (D169). While the seat is docked, "You" shows as a small badge on its base's mark on the system map,** not as a mark of its own that can be tapped. Undocked, the seat keeps its own mark. It is built after the pause (`MvpPlan.md`, "Paused").

**Why.** It shows where the seat is without adding a tap target beside its base.

**Set aside:**

- Leaving it off the map while docked, as SA.8 built it (ADR-037).
- A tappable mark offset from the base's.

**Decided (D170). An open offer stays in sight until it expires, in a group of its own under what needs the player.** It is not counted in "N need you", and its expiry is drawn without the colour of a threat's deadline (D265).

**Why.** D92's rail has decisions, news and what is due, and an offer must be seen while it is open. But an offer is optional (D24), and "N need you" counts only what needs the player (D208); counted with the threats, four offers made the day-3 header read "5 NEED YOU" above the first threat of the game.

**Set aside:** hiding offers behind a tap, since an offer must be seen while it is open.

**Decided (D290). How the offers' group looks.** These are the owner's choices of 14 December 2026, for C-05.
- **The group** is headed "OFFERS", directly under Requires attention and above the hint. The soonest to expire comes first, and the heading carries no count.
- **Its mark** is an outlined diamond in the accent colour. The expiry reads "Expires Day 3 01:14" in muted text, and the card's tag is "Offer".
- **Folded,** the panel counts the offers after Attention, under the same mark. A new offer does not open a folded panel: only what requires attention does.
- **With nothing that needs the player,** a muted line under "ALL CLEAR" reads "2 offers are open." or "1 offer is open."; with no offers, ALL CLEAR stands alone. On the phone's bar, " · 2 OFFERS" follows ALL CLEAR only when the whole line fits, and the next news never gives way to it (the leader's reading, for the phone).

**Why.** D265 put the offers in a group of their own and out of the count; the owner chose how that group is seen.

**Decided (D171). "Standing orders lead" stays tradable,** as D80 left it. Section 4's item 5 is closed.

**Why.** A builds standing orders to lead by default, and D80 already lets the overhaul trade that away, saying so when it does. No stage or test could have closed it.

**Set aside:**

- Holding it as hard.
- Judging it at G1B.

**Decided (D172). The length of a home's 7-day siege is tuned from G0's data, with no change before G0.** G0's logs show whether besieged players stop returning.

**Why.** Whether a week under siege is too long is a question of whether players come back through it, and G0 measures that.

**Set aside:** shortening it before G0.

**Decided (D173). The art direction under procedural drawing is decided after G0,** in a pass between G0 and stage B, with mockups for the owner. Section 4's item 2 has that stage.

**Why.** G0 tests whether people come back, not how the game looks, and the base and map are procedural placeholders until then.

**Set aside:**

- Deciding it before G0.
- Deciding it with B.

**Decided (D174). The new tutorial stays parked until after G0.** If SA.7's hints do not carry newcomers through the first session (D50), the tutorial comes next, shaped by what G0 showed. Section 4's item 3 has that stage.

**Why.** G0 judges the first session with only the hints (D116), so G0 is what shows whether a tutorial is needed, and what it has to teach.

**Set aside:**

- Building it before G0.
- Dropping it.

### 2.15 The system map's look

The owner decided these on 7 December 2026, from their mockup of the system map, Design/Mockups/Overhaul/system-map-desktop.png (removed on 10 December 2026; in git at `78e941f`). The mockup is the direction and not a specification, as D104 says of the others, and its figures and content are placeholders. Each **Why** in this section is the Why, as adopted by the owner from the conductor's draft. ADR-040 holds the engineering.

**Decided (D175). A top bar with two tabs, "Outpost" and "System map", is the main way to switch,** with the keys 1 and 2. A pinch out on the base still goes to the map, and a second tap on a selected base views it: both are shortcuts. The "System" button goes. This amends D165.

**Why.** Tabs are always visible, and they say where you are.

**Set aside:**

- Tabs only.
- Keeping D165 as it was.

**Decided (D176). In A, the map shows the inner system.** Valen and the home group are live. The far places, Marrow and any other group in range, are faded and labelled with their distance, light delay and the age of the last report. They can be inspected, and a far place's card offers "Send a ship here" for survey and move, with its flight time at 1 g (D224); founding stays within the home group in A. Tessaly is a pointer at the map's edge, with its distance and light. This brings forward the faded far places planned for B (SB.8), and amends the confinement of ADR-037.

**Why.** The map has a purpose in A, and it shows what lies ahead.

**Set aside:** the home group only.

**Decided (D177). Tapping any body selects it and shows its card,** at the lower left of the map. The card gives:

- the name and kind;
- the report's age;
- the distance and the light delay;
- the actions: "View base", or "View colony" in B, and "Send a ship here" with D166's sheet.

The zoom happens on "View", not on the tap. This amends D100 and replaces D164's body sheet.

**Why.** One way to inspect anything, and no accidental zooms.

**Set aside:** tapping a base still zooms straight in.

**Decided (D178). The chrome is the mockup's.**

- **The top bar** is shared by both tabs: the game's mark, the tabs, the stores with their limits, and the day of the run with the time.
- **The map's controls:**
  - the Tilted and Flat switch;
  - zoom and recenter;
  - the framing menu, "Inner system" and others;
  - Legend;
  - the footer, "Select a body to inspect · Drag to pan", with the tabs' keys.
- **On the map itself:**
  - the large title: the system's name under its breadcrumb;
  - labels on bodies and tracks, a name over a line of what each is.
- **The rail on the right** uses the mockup's cards:
  - a type icon;
  - a kind label: NEEDS YOU, NEWS, IN FLIGHT or COMING UP;
  - the title, the body and a meta line;
  - the count of decisions in its header.

On a phone or a portrait tablet:

- the rail is a sheet;
- the card sits above the footer;
- the top bar has two rows (D102).

**Why.** Most of it was already in the map; it is restyled and placed as the mockup does.

**Amended (D186).** The Tilted and Flat switch is removed: the map is tilted only (2.17).

**Set aside:** changing only the map and the top bar.

**The outpost's look.** The owner added a second mockup on the same day, of the Outpost tab, Design/Mockups/Overhaul/outpost-desktop.png (removed on 10 December 2026; in git at `78e941f`). D179 to D182 decide it, under the same rule: it is the direction, its figures are placeholders, and each **Why** is the conductor's draft as the owner adopted it. ADR-041 holds the engineering.

**Decided (D179). The outpost screen's frame is the mockup's.**

- **The top bar** is D178's, shared with the map.
- **At the upper left:**
  - the breadcrumb ("HOLLIN / HOME GROUP");
  - the body's name, large;
  - under it, "Home outpost" or "Outpost", with a LIVE badge while the seat is there.
- **The stats column:**
  - the Command level;
  - the build sites used of all;
  - the staff assigned of all, in the game's word rather than the mockup's "crew";
  - the light delay to the nearest other place of the group.
- **The planet** is large at the centre. Its sites are diamonds on its surface, each labelled with its name and level. A free site is a dashed diamond with a "+", labelled "Build site 04".
- **The rail** is on the right, in D178's cards.
- **The footer** reads "Select a site to manage construction".

On a phone or a portrait tablet the stats are one line under the bar.

**Why.** One frame for both tabs, with what you build at the centre.

**Set aside:** today's layout, restyled.

**Decided (D180). The build queue is a panel at the lower left.**

- **Its heading** gives the slots used of all.
- **Each build** has:
  - its icon, name and level;
  - its state, "Upgrade in progress" or "Waiting";
  - its countdown and a progress bar;
  - Cancel, in the menu the build opens, its site's sheet.
- **"+ Queue construction"** opens the site sheet on the first free site. With none free, it opens a picker of the upgrades the built sites offer.
- **A "Ships" panel** is stacked with the queue, in the same style. It is collapsed to a count while there are no ships. Tapping a ship opens the send sheet (D166).

On a phone or a portrait tablet the two panels are one strip above the rail.

**Why.** The queue is what a short visit checks first.

**Set aside:** the queue inside the site sheet only.

**Decided (D181). The planet is drawn procedurally, toward the mockup's look.** A pixel shader draws land, ocean and cloud from noise, with terminator and rim-light shading. Each body has its own palette and seed: Cradle as drawn, Veil and the others varied. There are no image assets. It is a placeholder until D173's art pass after G0.

**Why.** It comes close without licensed assets, and it leaves D173's choice open.

**Set aside:**

- Texture images now, which R14's licensing would gate.
- Keeping today's drawing.

**Amended (D194).** No body of Valen has land and ocean, or clouds of water: at 95 K and colder none can. Cradle is an ice shell, drawn as one, and the other palettes keep only what their cold allows (2.17).

**Decided (D182). "Choose your next module" is a hint, not a decision.** Hints have their own style on the rail, and they are not counted with the decisions. Their content comes with SA.7 (D118), and this slice builds only the hint's style and its place on the rail. The one nudge already on the rail, what to build on the free sites (D106), moves into that place.

**Why.** A decision has a clock; a nudge without one would keep the count of decisions from ever reading zero.

**Set aside:** a decision with no deadline.

### 2.16 The gates after A

**Decided (D183, 8 December 2026). G0 and G1B replace G2.** Stage 7 of `MvpPlan.md`, the playtest, and its gate G2 are superseded by stage A with G0 and stage B with G1B. They are not owed after B. The owner gave no reason, so none is written.

**What G2 asked that neither G0 nor G1B asks.** These are dropped, not moved to another gate:

- three readers who did not build the game, reading it for ten minutes each;
- each player retelling one outcome they put down to their own standing answer;
- at least one action in five started by the player;
- at least one expected report landing per visit, on average;
- thrust variety: no single thrust in more than four moves of five;
- after five days away, what was lost feels earned, and the catch-up is read in under ten minutes.

G2's debrief (`MvpPlan.md` section 15) was written for G2 and the Ruler's Desk at Arden, and is kept as it was. G0's debrief is D188's, in the same section.

### 2.17 The owner's playtest, 8 December

The owner decided these while playtesting the first week on 8 December 2026.

**Decided (D185). Two planets never share an orbit, and Marrow gets its own.** *Superseded by D193, below, for Marrow and the raiders' base.* In the owner's words: "The two planets can never be in the same orbit. Planets have different orbits around a sun." Marrow moves to a circular orbit of its own, 0.6 AU outside Hollin's: 9.2 AU from Valen, in line with Hollin at the start of the run, as Tessaly already is. Until now it shared Hollin's orbit at 8.6 AU, 0.6 AU behind it, and the map drew the two on one orbit line. This amends D107's layout, as 3.1 and ADR-033 laid it out.

**B's figures stand.** Measured with the game's `MakeValen`:

| | Start | Day 7 | Day 21 |
|---|---|---|---|
| Hollin–Marrow | 0.600000 AU | 0.600014 AU | 0.600125 AU |
| Change | — | +2,100 km, +0.002% | +18,700 km, +0.021% |
| Light time | 4.990 min | 4.990 min | 4.991 min |

Hollin's period is 25.2 years and Marrow's 27.9, so their synodic period is 262 years.

**What moved:**

- **Flights to Marrow in the game,** measured with `PlanFlight` from Cradle on day 0, 7 and 14. They now match 3.1's still-target figures:

  | Thrust | Before | Now | 3.1 |
  |---|---|---|---|
  | 1 g | 2 d 4 h 34 | 2 d 5 h 08 | 2 d 5 h |
  | 0.3 g | 3 d 23 h 07 | 4 d 1 h 02 to 4 d 1 h 03 | 4 d 1 h |
  | 0.1 g | 6 d 18 h 23 | 7 d 0 h 09 to 7 d 0 h 13 | 7 d 0 h |

  Before, Marrow trailed Hollin and so came towards a ship sent from home. Now it moves across the line between them.
- **The way back from Marrow** at 1 g is 2 d 5 h 08, where it was 2 d 5 h 43.
- **The map.** Marrow has its own orbit line. The inner system is now framed out to the farthest orbit of a group that can be on the map, Marrow's 9.2 AU, with the same quarter to spare (ADR-040). A group whose orbit lies beyond the widest view round Hollin's orbit can only be pointed to at the edge, as Tessaly is. The Tessaly pointer's leader line is an obstacle that no body's label may cross. On a desktop Marrow is labelled. On a tablet its label had no room beside Hollin's; D191, below, decides it.

**Decided with D185: the raiders' base moves along Hollin's orbit.** Straight out from Valen, at 0.5 AU from Hollin, the base would sit 0.1 AU, or 50 light-seconds, from Marrow, where B's colony is founded. 3.1 fixes the base's distance and not its bearing, so it moves to 90°, ahead of Hollin along its orbit. That side is off the lines from Cradle to Marrow and to Veil, and of the two sides its raid flight is the closer to 3.1's 2 days. Measured with `BaseOrbit` and `PlanFlight`:

| | Start | Day 21 |
|---|---|---|
| Base–Hollin | 0.500000 AU | 0.499689 AU |
| Base–Cradle | 0.500002 AU | 0.499671 AU |
| Base–Marrow | 0.781025 AU | 0.788979 AU |

- A raid's flight to Cradle at 1 g is 1 d 23 h 56. The scout lands at 09:56 on day 5 and the raid of week 2 at 09:56 on day 11, 35 minutes earlier than at 0°. Both are seen at launch, two days ahead, by Command's 1 AU hard-burn reach, as before.
- Behind Hollin, at −90°, the flight would be 2 d 1 h 05.
- The base's own orbit is 8.6145 AU, 0.0145 AU outside Hollin's. The base is not a planet, and its orbit is not drawn.
- A save from before the change keeps the base where it was, because a lone group stores its orbit. That matters only once B begins, and B's lift of A's saves (SB.2) can re-place it. The format does not change for it now.

**What did not move:**

- 3.1's tables and `Tools/OverhaulTuning`: `Model.py` and `Model.py --tables` print the same output as before, because they use the straight-line 0.6 AU.
- D144's figures, which are 3.1's.
- The trader's dock times (D139), because the trader leaves from Veil.
- The scripted raids' strengths, launch times and warning (D122).

**Saves.** The save holds the system's kind, not its groups, and the loader rebuilds Valen with `MakeValen`. A first week already under way therefore takes Marrow's new orbit when it is loaded, and the format does not change.

**Decided (D186). The system map is tilted only.** The Tilted and Flat switch is removed from the system map's controls, which keep the framing menu, zoom and recenter. This amends D178. The owner gave no reason, so none is written.

**Decided (D187). Every zoom on the system map keeps the middle of the map fixed, in and out.** This covers the + and − buttons, the keys, the wheel and a pinch. The owner's report: zooming in kept what was in the middle, but zooming out did not, and the sun drifted towards the lower right.

**The cause.** The buttons and the keys already zoomed about the middle. The wheel and a pinch zoomed about the pointer, as the Desk's map does (S5.2). Zooming out about a pointer at the lower right draws everything towards it. Once the view reached D176's widest, one and a half times the inner system, each further notch still moved the centre as if the view had widened, and the screen then held the width about the moved centre. The view therefore slid on with nothing zooming: measured at 838, 1,611 and 2,385 pixels after successive notches on the tablet.

On the system map the wheel and a pinch now zoom about the middle. A pinch's two-finger drag still pans. At the widest the view stops, and the centre does not move. The Desk's map is unchanged.

**Decided (D190). D184's research step queues a second item.** It becomes: research the settler ship, and queue a second item, the guard ship. The Lab queues two (3.1, research), and a waiting item counts as in flight (ADR-038). So at the standing-answer step, the survey ship's flight and the two items make three things in flight, as D50 asks. Without the second item, SA.7's scripted newcomer had two: every 8 to 21 minute build of the steps before had landed (ADR-042, measured). D184's order otherwise stands.

The guard ship is the second item because a newcomer at Lab 1 can afford any tier 1 item and none else, and every tier 1 item costs 3 materials and 2 propellant and takes 12 hours, so the furthest-out choice is a tie. The guard ship breaks it: it is what meets the day-3 scout (D130). It lands 24 hours after the Lab starts, on day 2: due tomorrow, not next week.

**Decided (D191). On a tablet, Marrow is labelled on the system map's inner system.** The owner asked that the room be made in this order, stopping at the first that works:

1. more places for the label;
2. Hollin's label yielding;
3. a smaller margin, derived.

The first works. On the system map, a body's label whose four places (right, left, above, below) are all taken now tries above, then below, once more, each moved on past the marks it would cover. On the tablet Marrow's label stands above its mark, clear of Hollin's planet and of the Tessaly pointer's box and leader line. The margin stays at a quarter. The Desk's map and the other users of the placer are unchanged. The phone stays as it was: on its narrow map Marrow's label is left off and its mark keeps its target.

**Decided: everything the game shows follows the right physics.** This is the owner's principle, given with D193, and a decision in its own right.

**Decided (D192). The survey ship goes on to Marrow.** After the survey at Veil, the next step sends the survey ship on from Veil to Marrow, for D50's "something next week", as 3.1's model has it. It does not hold up the first session: the standing answer and the three things in flight come before the Veil survey is heard.

Measured on main at a251b0c, after D193 made Marrow a distant moon of Hollin, with SA.7's scripted newcomer on the hosted first week:
- The Veil survey is heard, and the ship sent on, about 4 h 30 min into the run.
- The flight planner gives a flight of about 2 days 5 hours. The ship lands early on day 4, at 04:38 on Thursday with the run's 19:00 Monday start.

That is not next week. In D193's layout, Marrow is half the week out, not day 8 as in 3.1's model, which flew to an orbit of its own. And the first session's milestone row cannot name it, since the milestone is reached about an hour in, before the Veil survey is heard. The times are the planner's and move with the bodies (D195).

**Amended (D192, 8 December 2026). The first session's row names what follows the first survey.** The owner accepted Marrow on day 4. The `first-session` milestone row names the onward survey as conditional on the first: "then: survey ship on to Marrow, after Veil is heard". The next body is chosen by the hints' rule, the nearest body the seat has no survey of, so no body is named in the code. The milestone's timing is unchanged, about an hour in (ADR-038, ADR-042).

**Decided (D193). Hollin is a super-Jupiter, and Marrow and the raiders' base are its distant moons.** It supersedes D185 for both.

The problem it answers. The game moves groups on fixed circles with no gravity between them. Nothing goes wrong inside a run, and Hollin would catch the base only after about 92 years, but the physics is still wrong. A Saturn-mass Hollin at 8.6 AU has a Hill radius of 0.39 AU. The base, 0.5 AU from it, sits at 1.3 Hill radii, and Marrow, at 0.6 AU, sits at 1.5. Neither would stay.

- **Hollin's mass is 8 Jupiter masses.** That gives a Hill radius of 1.174 AU at 8.6 AU, well under the deuterium-burning limit of about 13 Jupiter masses.
- **Both moons are retrograde.** Distant moons stay bound to about 0.5 Hill radii prograde and about 0.7 retrograde (Hamilton and Burns 1991). Marrow sits at 0.511 Hill radii, 73% of the retrograde limit, and the base at 0.426, 61% of it.
- **The periods.** Marrow's period round Hollin is 5.32 years at 3.36 km/s, the base's 4.05 years at 3.68 km/s, and Hollin's round Valen 25.2 years.
- **The phases.** Marrow starts straight out from Valen, at 0°, and the base along Hollin's orbit, ahead of it, at 90°. The base stays well off the lines from Cradle to Marrow and to Veil, which both lie along 0°: over three weeks Marrow turns to −3.9° and the base to 84.9°.

Measured with the game's own system and flight planner:

| | Day 0 | Day 7 | Day 21 |
|---|---|---|---|
| Hollin–Marrow | 0.600000 AU | 0.600000 AU | 0.600000 AU |
| Cradle–Marrow | 0.601337 AU | 0.601337 AU | 0.601334 AU |
| Cradle–base | 0.500002 AU | 0.500042 AU | 0.500121 AU |
| Base–Marrow | 0.781025 AU | 0.778285 AU | 0.772776 AU |
| Survey ship to Marrow, 1 g | 2 d 5 h 08 | 2 d 5 h 07 | 2 d 5 h 05 |
| Settler to Marrow, 0.3 g (D144) | 4 d 1 h 01 | 4 d 0 h 58 | 4 d 0 h 52 |
| A raid to Cradle, 1 g | 1 d 23 h 56 | 1 d 23 h 56 | 1 d 23 h 56 |
| The trader, Veil to Cradle, 1 g (D139) | 3 h 32 | 3 h 32 | 3 h 32 |

- The scout leaves at 10:00 on day 3 and lands at 09:56 on day 5. The raid of week 2 leaves at 10:00 on day 9 and lands at 09:56 on day 11. Both are seen at launch, two days ahead, as before.
- Every distance-derived figure stands. Over three weeks the base–Marrow distance falls by 1.1%, and nothing else moves by more than 0.03%, or by more than 9 minutes of flight.
- **The model.** A moon is a group on a circle round another group's centre. ADR-044 records how, and amends ADR-004.
- **The map.** It draws Marrow's ring round Hollin. D186, D187 and D191 hold, and Marrow keeps its label on the tablet.
- **The save.** It names a lone group's parent: universe format 13. A format-12 save still loads; its raiders' base stays round Valen, where it was saved, until B's save lift (SB.2) re-places it.

**Decided (D189). The star looks natural and powerful, and the planets are lit from it.** In the owner's words: the planets look really nice, but the sun still looks like a kind of flat disk; make it look really natural and powerful.

The star on the system map is drawn by a pixel shader of its own, from noise, with no image:
- **Its surface** darkens toward the limb, as a real star's does, and reddens from white-yellow at the centre to deep orange at the edge.
- **Fine cells of granulation** boil slowly over it. Faint spots turn with it, and bright faculae show near the limb.
- **A corona** is added round it: a steep glow from the limb, and softer streamers that drift.
- **The star and its corona are the same size at every framing,** so the star still reads as the system's light zoomed out past Tessaly.
- **Labels near it sit on all but opaque plates,** so the corona never washes out their text.

**The planets are lit from it.**
- **On the map,** each planet's terminator faces the star where the star is drawn.
- **The outpost's planet** is lit from the star exactly as the map lights it, with no key light of its own: everything shown follows the right physics (D193). With Cradle in line with Valen it is half lit, its terminator across the middle of the disc. The star is never on the outpost's screen.

**The surface boils four times a second while the star is on the map, for a minute after the last touch, and then stands still,** so that the map can idle on a tablet's battery.

Like D181's planets, it is a placeholder until D173's art pass after G0. ADR-043 holds the engineering.

**Why.** The planets had a look the owner liked, and the star beside them did not. A lit sphere with fixed noise reads as a flat disc. A star reads as one by what a real one shows: its limb, its granulation, its corona.

**Set aside:**

- An image of the Sun, which R14's licensing would gate, and which D173 leaves to the art pass.
- A star that boils for as long as it is shown, which would keep the map from ever idling.

**Decided (D194). Cradle is an ice moon.** At 8.6 AU from a star of the Sun's mass, Cradle's equilibrium temperature is about 95 K, so open oceans are impossible. Cradle becomes an ice-shelled moon, like Europa: an ocean under the ice is kept liquid by Hollin's tides, and the colony lives under domes. The star and every distance stay as they are.

**How Cradle is drawn.** It has a palette of its own, the ice shell, distinct from Tessaly Reach's ice:
- bright water ice;
- long reddish-brown lineae that arc across the globe and cross one another;
- patches of chaos terrain, broken blocks of ice in darker refrozen brine;
- no clouds, and no air to glow at its limb or halo it.

**Every other body, checked against its temperature.** Each change follows the owner's principle (D193) that what is shown follows the right physics:

| Body | Palette | Temperature | Was drawn with | Now |
|---|---|---|---|---|
| Veil | Rust | about 95 K | white cloud over a third of it | a faint ochre haze; its rim of air stays |
| Marrow | Ash | about 95 K | a rim and a halo of air | no air: no rim, no halo |
| Tessaly Reach | Ice | about 42 K | white cloud | no cloud; a faint rim and halo of thin nitrogen haze |

A body named nowhere above takes one of the four cold palettes. Before, it could have taken the temperate one. The temperate palette is gone: no body of Valen could have it.

This amends D181's "land, ocean and cloud". ADR-041 holds the engineering.

**Why.** The owner asked that what is shown follow physics. An Earth-like moon at 8.6 AU breaks that more plainly than anything else on screen.

**Set aside:** a temperate Cradle warmed by Hollin, which no tide warms that much at the surface.

**Decided (D195). Cradle and Veil are real moons of Hollin.** The physics audit for the owner found that the fixed 400,000 km pair was the least physical thing in the game once Hollin was a super-Jupiter. At 200,000 km from its centre a real moon would circle it in 4.9 hours at 71 km/s, under 2.6 g, and inside the fluid Roche limit (audit item 1). That item is closed.

- **The orbits.** Cradle is on a prograde circle of 2.0 million km round Hollin's centre, with a period of 6.46 days at 22.5 km/s. Veil's circle is 2.4 million km, with a period of 8.49 days at 20.5 km/s.
- **The start.** Both start in conjunction on Hollin's sunward side, 400,000 km apart, as 3.1's pair was, and they are never closer. Every 27.0 days they are 4.4 million km apart on opposite sides.
- **They are well placed.**
  - Hollin's pull is 0.025 g at Cradle and 0.018 g at Veil, well under a ship's 1 g.
  - Both lie far outside Hollin's Roche limit. For an icy moon, such as D194 makes Cradle, the fluid limit is about 303,000 km and the rigid limit about 156,000 km. That takes Hollin's radius as about 1.1 Jupiter radii, typical for 8 Jupiter masses; the design gives it none.
  - Both lie deep in Hollin's stable zone, at about 0.011 and 0.014 of its Hill radius of 1.17 AU.
- **Hollin's own light.** At 8 Jupiter masses Hollin glows with its own heat: a few hundred kelvin, depending on its age, against the 95 K that Valen's light alone gives at 8.6 AU. It warms its moons a little, nowhere near liquid water at the surface, so D194's ice moon with an ocean under the ice stands.
- **Old saves.** A run saved before D195 keeps its Cradle and Veil fixed (ADR-044): the save names the system, and the earlier Valen keeps its own value.

**What moved, measured with the game's flight planner.** Before is D193's fixed pair; after is D195's moons.

| | Before, any day | After, day 0 | Day 7 | Day 21 |
|---|---|---|---|---|
| Cradle–Veil | 400,000 km | 400,000 km | 3,211,963 km | 2,845,586 km |
| Survey ship, Cradle→Veil, 1 g | 3 h 32 | 3 h 29 | 10 h 24 | 9 h 22 |
| Trader, Veil→Cradle, 1 g (D139) | 3 h 32 | 3 h 38 | 10 h 27 | 9 h 17 |
| Settler, Cradle→Veil, 0.3 g | 6 h 28 | 6 h 08 | 19 h 45 | 17 h 40 |
| Cradle→Veil, 0.1 g | 11 h 13 | 9 h 45 | 1 d 11 h 57 | 1 d 12 h 37 |
| Cradle–Marrow | 0.6013 AU | 0.6134 AU | 0.6115 AU | 0.5992 AU |
| Survey ship, Cradle→Marrow, 1 g | 2 d 5 h 08 to 2 d 5 h 05 | 2 d 5 h 43 | 2 d 5 h 38 | 2 d 5 h 04 |
| Settler, Cradle→Marrow, 0.3 g (D144) | 4 d 1 h 01 to 4 d 0 h 52 | 4 d 2 h 06 | 4 d 1 h 54 | 4 d 0 h 50 |
| Cradle–the raiders' base | 0.5000 to 0.5001 AU | 0.5002 AU | 0.5072 AU | 0.5133 AU |
| A raid, base→Cradle, 1 g | 1 d 23 h 56 | 2 d 0 h 32 | 2 d 0 h 19 | 1 d 23 h 39 |

- **Over the first three weeks:**
  - the trader's leg runs from 3 h 38, at the start, to 11 h 58 on day 12.9;
  - the settler's leg to Veil runs from 6 h 08 to 23 h 13;
  - a raid's flight runs from 1 d 23 h 17 to 2 d 0 h 35.
- **The scripted raids.** The scout leaves at 10:00 on day 3 and lands at 09:42 on day 5, with Cradle 0.5134 AU from the base at launch. The raid of week 2 leaves at 10:00 on day 9 and lands at 09:58 on day 11. Command's 1 AU hard-burn reach sees each at launch, with 4 minutes of light, so the two days of warning stand.
- **D184's first session barely moves.** The survey ship reaches Veil 3 minutes sooner, and the model's first session is otherwise unchanged.
- **D139's "within hours" holds:** 3 h 38 to 11 h 58.

**What the model shows, re-run.** `Model.py` flies Cradle and Veil as the game does (`Tables.py`'s `MoonFlightMinutes`), and 3.1's table changes as follows:

- Veil is founded early on day 5, at 01:33 to 04:56, where it was the night of day 4.
- The normal-balanced charter is researched at 04:00 on day 11, 9 h 30 later than before.
- **The normal-balanced run builds Defences 2, not 4, by the week-2 raid.** The later founding moves its builds. It meets the raid with a guard and 2 dug-in points: the raider loses a point and falls back, and the run loses its guard.
- Every other run's raids come out as before.

**The ships keep the velocity of the moon they leave** (ADR-044). A flight inside Hollin's group burns from rest to rest relative to that moon, not to Hollin, so the hop between two moons moving together is short. What it ignores is the velocity left to match on arrival: about 2 km/s near conjunction, and up to about 43 km/s at opposition, against peak speeds of 60 to 200 km/s at 1 g. That is within the stated idealisation below. Flights between groups still start at rest in Valen's frame.

**The stated physics model** (decided with D193's principle; audit items 3 to 7 and 11). These are the idealisations the game states openly. Everything else it shows follows the physics.

- **Flights are brachistochrones.** A ship burns to the midpoint, turns, and brakes, from rest to rest, on a straight line to where its target will be (D2). It ignores the gravity of Valen and Hollin on the way. That is about 1,200 to 15,000 km over a leg, under 0.01%, and Hollin's pull at Cradle and Veil is now 2% of a ship's thrust. It ignores the rocket equation: propellant is charged as strength times delta-v. It ignores the velocity left to match at arrival.
- **Light delay is exact for flat, slow space.** It is the retarded time to a moving receiver, iterated and rounded up to the millisecond. Nothing in the game moves faster than 0.3% of light.
- **A far place is drawn where its known orbit puts it now,** with what is on it as last reported. Its light would show it up to 78,000 km behind (Tessaly, 4.8 light-hours), which is invisible at the map's scale.
- **Orbits are circles.** Distant moons' real paths loop under the solar tide, by about 28,000 km over three weeks at Marrow (ADR-044).
- **Groups do not pull on one another.** Hollin would perturb Tessaly over centuries.
- **Map sizes are a convention ordered by true radius (D199).** Every disc is drawn from its body's true radius by one compressed, strictly increasing curve, so a larger body is always drawn larger, but not in true proportion: at true scale every moon would be invisible. Marks of ships and contacts are symbols. Labels sit where they fit. Nothing is computed from any of these sizes.
- **The system is flat for now.** Inclinations of 0 to 7° come after G1 (D59; GameDesign 3.4).

Audit item 9, Hollin's picture, is closed by D196.

**Decided (D196). Hollin is drawn as a banded super-Jupiter.** The audit under D194 found one more body drawn against its physics. When the system map draws the home group as one world, that world's mark drew the group's first body: Cradle, which until D194 was drawn as an Earth-like sphere. Hollin is a gas giant of about eight Jupiter masses (D193), and the mark now draws Hollin.

Hollin has a palette of its own:
- latitude bands of cream, tan and brown;
- band edges torn by turbulence and sheared along the bands;
- a few storm ovals, one large and reddish, the others small and pale;
- a strong limb darkening;
- no surface;
- a faint cream halo of its upper haze.

The developer's base view outside the system screen draws Hollin behind the moon the same way. Inside the system screen the outpost shows its body alone (D179), so Hollin is not drawn there.

ADR-041 holds the engineering.

**Why.** The group's mark stands for the group, and a group seen as one world from afar is seen as its giant.

**Decided (D197). The sun scales with the zoom, clamped.** In the owner's words, a sun of one size at every framing is "not nice": it should get smaller as the map zooms out. D189 had drawn it at a fixed 9 mm.

- **Its radius follows the map's scale.** It is 9 mm at the home framing, the inner system the map opens on. It halves when the view is twice as wide, and doubles when the view is half as wide.
- **It is clamped,** to a floor of 2 mm and a cap of 18 mm.
  - The cap was picked from the previews. One step of + from the inner system reaches it. At 24 mm the sun swamped a phone's map and crowded the tablet's labels.
  - In the system screen the map widens to at most 1.5 times the inner system (D176), so the sun is never smaller than 6 mm there. The floor binds only on the Desk's map, which zooms out further.
- **Its corona scales with it,** so the glow never dwarfs a small sun.
- **Everything that keeps clear of the sun uses the same size:** labels, marks and the room left round it.
- **Planet marks stay fixed in size.** That was not part of the request. *Superseded by D199, below: every disc is sized by true radius.*
- **The surface still boils** at four frames a second, as D189 has it.

ADR-043 holds the engineering.

**Why.** On a map whose scale changes, an object that keeps its size reads as part of the chrome, not the system. Clamping keeps the sun visible far out, and keeps it from crowding the map close in.

**Set aside:**

- Unclamped scaling, which loses the sun far out and floods the map close in.
- Scaling the planets too, which the owner did not ask for.

**Decided (D198). The defence module is called the Shield.** One name on every screen: "Shield" where none is built, "Shield 1", "Shield 2" and up once it is, and "A shield round the base, which fights on its own" as its description. The research that opens Shield 2 and up, Dug-in defences, is called Hardened shield. D54's "inside the walls" becomes "behind the shield", in what the player reads and in the design's prose; the rule is unchanged. Only text changes: the code keeps `ModuleKind::Defenses` and its `walls` fields, and the save and the logs' column names are as they were. This document's decisions before D198 (D131 to D137, and section 3's measurements) keep "Defences", "the walls" and "Dug-in defences" as they were written; they mean the Shield and Hardened shield.

**Decided (D199). Map disc sizes are ordered by true radius.** The owner spotted the problem at the home framing. The map drew Marrow, a moon, about four times larger than Hollin, its primary of 8 Jupiter masses:
- Hollin was a group mark at a fixed 4.5 or 9 mm (D176).
- Marrow was a body disc of up to 22 mm, shrunk only to keep clear of its neighbours.
- D197's floor had the same flaw: a 2 mm sun would have been smaller than Hollin's 9 mm mark.

**Every body and the star has a true radius in the model.** These are proposed for the owner's review:

| Body | Radius | Why |
|---|---|---|
| Valen | 696,000 km | the Sun's, 1 solar radius |
| Hollin | 78,600 km | 1.1 Jupiter radii, typical of 8 Jupiter masses (D193, as D195's audit took it) |
| Veil | 2,500 km | Titan-class, large enough to hold the thin cold air that gives its haze (D194; Titan is 2,575 km) |
| Cradle | 1,700 km | a Europa-class ice shell over an ocean (D194; Europa is 1,561 km) |
| Tessaly Reach | 1,250 km | a Pluto-like dwarf at 42 K with a thin haze (Pluto is 1,188 km) |
| Marrow | 1,200 km | an airless captured moon on a distant retrograde orbit (D193; Triton, the largest such moon, is 1,353 km) |

The raiders' base, a small captured moon, would be about 250 km. It is not in the client's map of the system, so its radius is not modelled yet. Arden's bodies have none, and are drawn at a stand-in of 1,000 km.

**One rule sizes every disc,** the star's and every body's:
- It is a compressed, strictly increasing curve of the true radius: the radius to the power 0.3.
- That is multiplied by the map's zoom: the home framing's width over the view's, as D197 defined it.
- The result is softly capped at 18 mm.

Why 0.3. Valen is 8.9 times Hollin's radius and Hollin 46 times Cradle's. To the power 0.3 those become 1.9 and 3.2. So the sun reads clearly larger than the giant, and the giant clearly larger than its moons, and the moons are still seen. At the power 1, true proportion, a moon would be a hundredth of a millimetre.

**Sizes in millimetres at each zoom.** The zoom is 1 at the home framing. It is 0.67 at the system screen's widest, and 2 after one step of +. It is held between 0.2 and 6, and 6 is also where it sits for the home group's framing and closer.

| | far out (0.2) | widest (0.67) | home (1) | one step in (2) | close in (6) |
|---|---|---|---|---|---|
| Valen | 2.0 | 6.3 | 9.0 | 14.4 | 18.0 |
| Hollin | 1.0 | 3.4 | 5.0 | 9.3 | 16.9 |
| Veil | 0.4 | 1.2 | 1.8 | 3.6 | 9.8 |
| Cradle | 0.3 | 1.1 | 1.6 | 3.2 | 8.9 |
| Tessaly Reach | 0.3 | 1.0 | 1.5 | 2.9 | 8.2 |
| Marrow | 0.3 | 1.0 | 1.5 | 2.9 | 8.2 |

**The order always holds.**
- The floor is the zoom being held, not a floor on each disc. Far out every disc shrinks by the same factor, so no primary and moon are flattened to one size.
- The cap is a hyperbolic tangent, so two discs near it keep their order.

**This replaces the old size rules:**
- D176's fixed size for a group drawn as one world;
- D197's fixed planet marks;
- the shrinking of each body to keep clear of its neighbours.

**What the new rules do:**
- **A group with a modelled primary,** as Hollin, is drawn as one world only when all its moons are within a target of its centre. It is drawn there, at the primary's size.
- **Otherwise the primary is drawn at its centre,** and the moons apart round it.
- **Discs that meet keep their sizes.** On a phone, Cradle and Veil meet each other and Hollin's disc in the home group's framing. One factor applied to everything was set aside: Marrow sits close beside Hollin at the home framing, so it would have shrunk the sun there too.
- **Taps keep a target of at least half of 9 mm** whatever a disc's drawn size.
- **Labels and obstacles use the drawn sizes.**
- **On a phone the zoom is held to 2, not 6.** This is the owner's answer to the crowded Hollin group.
  - The phone's home-group framing also has half again as much room round the moons' rings.
  - Hollin, its moons and their labels then fit on the narrow map.
  - The far places' pointers at the edge keep clear of Hollin's disc, as they keep clear of the sun.
  - At the phone's held zoom Hollin is 9.3 mm, and Veil and Cradle are 3.6 and 3.2 mm.
  - Everywhere else the same rule applies.

ADR-043 and ADR-040 hold the engineering.

**Why.** A moon drawn larger than its giant reads as the giant. Sizes ordered by true radius keep what the map shows physically ordered, though not to scale.

**Set aside:**

- True scale, at which every moon is invisible.
- A floor on each disc, which flattens a giant and its moons to one size far out.
- Shrinking one body alone to make room.

**Decided (D201). The outpost screen's cues.** The owner chose these from options put to them on 8 December 2026:
- **LIVE** has a yellow dot that pulses slowly, from 35% to full on a 2-second sine; the word and the border are as they were.
- **The Shield's sign** is an energy dome, an arc over a short base line with a faint arc inside, in place of the battlements left from the walls.
- **The job being built** is plain to see: a ring twice as heavy over a dim track, its head a bright dot in a soft glow that pulses with LIVE, and the time it has left under its label ("Shipyard 2 · 1 h 7 min left"). A job that waits has no ring, only its place in the queue ("2nd").
- **A module that is not built**, the Shield on a fresh base, is a ghost: a dashed circle, its sign faint, a small "+" and its label muted, "Shield · not built". A tap opens the same sheet, with the build.
- **A store never leaves the top bar.** On a phone, 103.3 of 150 materials pushed the materials off it, leaving the propellant and the clock. Where both do not fit, each store loses its limit first, or else its word, then both, then its sign; its amount always stays.

ADR-041 holds the engineering.

### 2.18 A 3D system view (D200)

**Decided (D200).** The owner approved the mockups on 8 December 2026: "Approved, build it". It is built in slices, the game playable after each, and the system map in use today stays until the new view replaces it. G0 waits for it. ADR-045 holds the engineering. The mockups are in `Design/Mockups/D200/`. They were rendered by `Tools/SystemViewMockup/Mockup.py` from Valen's real layout on day 2 at 08:26, 48,360 s into the run, as `MakeValen` places it:
1. the full system, on a desktop at 1920 × 1080;
2. Hollin with Marrow's ring, the mid zoom;
3. Hollin's group with Cradle and Veil;
4. the same group on a phone, 780 × 1688, turned 98° so that the line to the sun runs down the tall screen, and tilted to 45°.

**What the owner saw.** On main at 509a4e1, on the desktop:
- Cradle, Hollin and Veil read as three similar planets in a row. Hollin was drawn about twice the size of its moons, where its radius is 46 times theirs.
- One zoom out, Marrow was half Hollin's size against a true ratio of 65, and no sun was in view.
- The flat grid and the large boxed labels read as 2D.

The reference is the feel of a tilted 3D system view, with:
- rings round a glowing star;
- small lit spheres, and moons beside their planet;
- compact tags;
- a nebula behind.

Nothing of any game's art or interface is copied.

**The owner's decisions (D200):**
1. **True distances, as now.** The full system shows the true layout, with Hollin at 8.6 AU and Tessaly at 43.4 AU. The view zooms continuously into Hollin's group to Marrow at 0.6 AU and the moons at 2.0 to 2.4 million km. Labels keep AU and light time.
2. **Moons clearly small.** Each moon is drawn a quarter to a sixth of its primary, and the star is the largest. Order by true radius stands, and D199's radii stand. D199's soft cap and its exponent of 0.3 go.
3. **The camera is perspective, and it tilts and turns.**
4. **Mockups first, then the owner's approval, then the build.** The mockups were approved as drawn, with three corrections from the review:
   - only what the seat knows is shown;
   - D189's lighting is the rule, not D190's (a slip in the brief);
   - night sides keep a faint ambient term.

#### The camera

- **The view.** A perspective camera looks at a focus point on the system's plane, 30° tall.
- **The tilt.**
  - It starts at 55° from the plane's normal.
  - It can be set between 20° and 75°: 20° is near top-down, 75° near edge-on.
- **The turn.** The view turns about the normal through the focus, all the way round.
- **The zoom.** It sets the camera's distance. What it is measured by is the map scale at the focus, in metres per millimetre of screen:
  - from 3.5 × 10^10 m/mm, which is the full system, Tessaly's ring with room round it, 118 AU across a 508 mm desktop;
  - to 10^6 m/mm, close on a moon, 500,000 km across the same desktop.
  - That is a range of about 35,000.
  - A view narrower than the desktop's widens past 3.5 × 10^10, so that its widest still holds the full system: about 2.5 × 10^11 on a phone. That is the built reading of "the full system", where the number alone left the phone at 16 AU across (ADR-045, slice 4).
- **Precision.** The camera works in double, relative to the focus (ADR-017's rule carried into 3D). Only positions relative to the camera are narrowed to float, so a moon 2 million km from Hollin at 8.6 AU lands on the right pixel.
- **The focus.**
  - It follows a chosen body as that body moves.
  - A pan frees it.
  - Recenter returns it to the home group.
  - **Amended by D219:** Recenter centres the selection, else the active Outpost, else the seat's place, at the current scale, turn and tilt. See 2.19.

#### Reading true distances across the range

- **Rings fade by their size on the screen.** A ring under 12 px across, too small to read, is not drawn, and it is drawn whole by 40 px. One wider than 12 screen widths is near a straight line, and it fades out by 40.
  - So the full system shows Hollin's and Tessaly's rings.
  - The mid zoom shows Marrow's and the raiders' base's rings round Hollin.
  - Hollin's group shows Cradle's and Veil's.
- **Everything stays findable.** Below 0.6 mm drawn radius, a body is a point marker with a ring round it, not a sphere, so a far body is never lost. The point is not part of the size order. It is a marker for something too small to draw.
- **The star is always findable.**
  - In view it has a strong glow, which reaches several radii.
  - Off the view, its light rises from the edge it lies beyond, with a compact tag: "VALEN 8.6 AU". Mockups 2 to 4 show it.
- **Only what the seat knows.** Every disc, ring, marker, tag and count comes from the seat's known system: the system its brief names, as `MakeSystem` builds it, and what its view has heard. Nothing comes from the world's truth (D58). On day 2 the raiders' base is unknown, so neither it nor its ring is drawn, and Hollin's count at the full system is "3 moons": Cradle, Veil and Marrow. The first mockups counted the base; they were re-rendered without it.
- **Grouping.**
  - A body whose disc would sit on its primary's disc, with a 3 px gap, is folded into the primary. The primary's tag counts it: at the full system, "HOLLIN · 4 moons".
  - Zooming in unfolds the moons as their distances on the screen outgrow Hollin's disc.
  - A tag that would overlap another, or the edge, tries right, left, above and below in turn, and is left off when none is free. The body keeps its tap target.

#### The size rule

- **The rule.** The drawn radius, in mm, is 5 × (R / R☉)^0.42 × (S_ref / S)^(1/3), and never less than the body's true size at that scale. R is the true radius (D199), and S is the map scale at the focus, in m/mm. S_ref is the desktop's full-system scale, 100 AU across 508 mm.
- **The exponent of 0.42 sets the ratios.** Every moon comes out a quarter to a sixth of Hollin:
  - Veil 1/4.3;
  - Cradle 1/5.0;
  - Marrow 1/5.8.
  - Hollin is 1/2.5 of the star.
  - The ratios are the same at every zoom, with one exception close in. Below about 1.5 × 10^6 m/mm, Hollin's true size takes over from the rule, and the moons come out smaller still, down to 1/6.4 at the closest zoom. The floor stands: never drawing a body smaller than it really is beats an exact ratio there, and the order holds.
- **The cube root makes the bodies separate as you zoom in.** Distances grow with the zoom, but sizes only as its cube root.
- **There is no cap.**
- **There is a floor at true size.** At the closest zoom the true size takes over for anything truly larger than the rule. The larger of two increasing functions is still increasing, so the order holds.
- **The size is set at the focus's depth,** as a radius in the world. Perspective then draws nearer bodies a little larger and farther ones a little smaller, as a 3D view should.

**Radii in mm at each zoom.** The scale is in m/mm; the phone's is its own camera's.

| | full system (3.5 × 10^10) | mid, Marrow's ring (5.6 × 10^8) | Hollin group (1.4 × 10^7) | phone, Hollin group (4.3 × 10^7) | close on a moon (10^6) |
|---|---|---|---|---|---|
| Valen | 4.73 | 18.74 | 64.40 | 44.12 | 696 (true size, off the view) |
| Hollin | 1.89 | 7.50 | 25.77 | 17.65 | 78.6 (true size) |
| Veil | 0.44 | 1.76 | 6.06 | 4.15 | 14.52 |
| Cradle | 0.38 | 1.50 | 5.15 | 3.53 | 12.35 |
| Tessaly Reach | 0.33 | 1.32 | 4.53 | 3.10 | 10.85 |
| Marrow | 0.33 | 1.29 | 4.45 | 3.05 | 10.67 |
| Raiders' base | 0.17 (a point) | 0.67 | 2.30 | 1.58 | 5.52 |

At the full system the moons fold into Hollin. Tessaly Reach is a point, and Valen's light, at 4.7 mm, is the brightest thing on screen.

#### The look

- **Bodies are lit sphere impostors in 3D.** Each is a screen-facing quad whose pixel shader rebuilds the sphere's normal in the world, so:
  - a body's bands and features turn with the camera;
  - its light comes from the star's true direction. This is D189's lighting with D193's principle: on the night side of a moon the terminator faces Valen.
  - Looking toward the star shows mostly night sides, which is physical, and accepted. **A faint ambient term, 3.5% of full light, the planets shader's own, keeps a night side reading as a sphere rather than a hole.** It is a stated convenience, like the sizes, not physics.
  - The surfaces are `PlanetPS.hlsl`'s palettes (D181, D194, D196), on the world normal.
- **Rings are drawn on the plane,** thin, pale and slightly blue, fading by their size as above.
- **The star is `StarPS.hlsl`'s photosphere and corona (D189),** with a stronger bloom that is always visible:
  - D197's 250 ms boil stays.
  - D199's ordered size is replaced by the rule above.
- **The backdrop is procedural, behind everything:**
  - a nebula of a few octaves of warped noise, in dim violet and teal;
  - a starfield of points with a power-law brightness, a few with a small cross.
  - No image, and no third-party art (R14 and the owner's content rule).
  - The backdrop is fixed to the camera's turn, not its pan, so it reads as far away.
- **The grid is dropped.** A faint radial scale on the plane can come back if play shows a need for one.
- **Tags are compact:**
  - a thin bar;
  - the name in capitals, about 2.9 mm;
  - one line beneath, about 2.3 mm: distance and light time from home, or for the home group's primary, from Valen.
  - There are no boxes and no plates; the backdrop is dim enough without them.
  - The home base's tag reads "home base · live".

#### Touch and keys

| | Touch | Mouse and keys |
|---|---|---|
| Pan | one-finger drag | left drag; arrow keys while the map holds the focus (D202) |
| Zoom | pinch, keeping the middle of the view where it is (D187: "Screen centre, always"). **Amended by D219:** a pinch zooms about the fingers | wheel; + and −, also about the middle |
| Turn | two-finger twist, about the view's centre | right drag across; Q and E |
| Tilt | two-finger drag up or down, held to 20° to 75° | right drag up or down; R and F |
| Choose | tap, with a 9 mm target whatever the drawn size. **Amended by D219:** any body, Hollin included, and a tap frames nothing | click |
| Recenter | the recenter button | Home |

**Amended by D219:** the framings and the Home group framing are gone, and Home no longer turns the view. D203's composition is what the first visit of a session glides out to. See 2.19.

**Decided (D203): the Home group opens with its moons apart.** The Home group framing, the opening view and Home turn the view to see the line of the group's two bodies farthest apart, as they stand then, side-on across the view or up it, whichever draws them farther apart for their size, fitted on the discs where they are. A player's own twist stays theirs until they choose a framing or press Home. Presentation only.

**Decided (D204): compact edge pointers.** A pointer whose full tag has no clear place takes a compact form, its chevron and the name alone, anywhere along an edge, before it is left off. A tap still shows the distance.

**Decided (D202): the arrows pan when the map holds the focus.** While no control holds the keyboard focus, the arrow keys pan the view and move no focus. Tab moves the focus into the controls as before, and the arrows then move it. Esc, or a click or tap on the map, gives the focus back to the map.

A two-finger gesture is classified on its first 8 mm as one of three: a pinch, by its spread; a twist, by its angle; or a tilt, by both fingers moving the same way vertically. After that it stays that gesture until the fingers lift, so the three do not fight. `GestureRecognizer` gains twist and tilt.

#### What happens to today's code

- **`MapScreen` keeps its role:**
  - the marks, the tags, the selection, the card;
  - the routes and contacts, drawn on the plane;
  - the redraw policy.
  - Its 2D projection goes, and so do its 2D size rules: D199's tanh curve and D176's group mark.
- **`MapCamera` becomes the 3D camera,** with a focus, a distance, a tilt and a turn.
  - Its framings (`HomeFraming`, `FrameGroupFor`) keep their meaning as a focus and a scale.
  - D197's zoom anchor becomes the scale at the focus.
- **D176's confined form, the system screen's,** stays as the one form, with its framing menu: Inner system, Home group, and a new Full system. **Amended by D219:** the framing menu is removed; the map is one continuous view (2.19).
- **D186's removed Tilted and Flat buttons stay removed.** The tilt is a gesture now, with a recenter that restores 55°. **Amended by D219:** Recenter keeps the tilt; 2.19 proposes a separate Level control.
- **The Desk's unconfined form** keeps today's 2D map until the Desk is retired (SA.9), so it is not rebuilt in 3D.
- **The renderer gains:**
  - an impostor pass, from today's planets pipeline with a world normal;
  - a backdrop pass;
  - the stars pipeline with bloom.
  - None of it needs a depth buffer: everything is sorted far to near, as the mockups do.

#### A rough build plan, once approved

1. **The camera and projection.** `MapCamera` in 3D, tilt and turn, double precision, with tests of the projection and the gestures. The map draws today's marks through it.
2. **The size rule and grouping.** It replaces D199's curve, with D199's tests rewritten to the new rule. The fold-into-primary rule is tested at the three zooms.
3. **The impostors and rings.** World-normal lighting from the star, and adaptive rings.
4. **The star's bloom and off-screen light,** and the backdrop pass.
5. **Compact tags,** and placement in 3D, with labels and obstacles from the same sizes.
6. **Touch.** Twist, tilt and a stable gesture classification, on the phone first.
7. **Previews and a device run on the ARM64 tablet.** Then the owner's review, and G0.

### 2.19 One continuous system map

This section holds D219 to D236.

**Status.**
- The eight items under "Decided" are the owner's (D219).
- **The rest is decided too.** It was proposed on 9 December 2026, and the owner approved it on 10 December, answering every question at the end with its recommendation (D220 to D225).
- D220 amends decided item 3: the wheel zooms in about the cursor.
- **After PR 4,** the owner answered the questions the build left open, on the same day (D226 to D232, "Questions after PR 4" below).
- **After a playtest of main,** the owner ended the fold: every moon is drawn at every zoom (D236, "After the playtest of main" below). Where an item below speaks of folding, pips or the count, D236 replaces it.
- The jump extension (M25) is approved with the design.
- Where a decided item changes 2.18, 2.18 carries a note saying so.

**How it was made.** Seven roles analysed the map on main at 4befe1a and then reviewed one another's work:
- a senior game designer;
- an RTS game designer;
- a game UI/UX director;
- an art director;
- a software architect;
- a graphics engineer;
- a QA engineer.

Each figure below names its source:
- **A draw list from the preview driver** (`Tools/ScreenPreview`), at day 2 08:26 unless stated, on the three preview viewports:

  | Viewport | Pixels | Density |
  |---|---|---|
  | desktop | 3200 × 2000 | 7.56 px/mm |
  | tablet | 2560 × 1706 | 9.34 px/mm |
  | phone | 780 × 1688 | 11.14 px/mm |
- **A probe capture.** These came from a private build of the driver with a set-scale action.
- **Arithmetic** on the code's constants.

The roles' working reports are not committed. This section is the one design.

The preview cannot show any of the following, and all of it is the owner's on hardware (decided item 8):
- motion and fades over time;
- GPU line quality and the shaders as the GPU draws them;
- frame pacing;
- touch.

#### Decided by the owner (D219)

1. **One continuous view.** The framing menu and its three framings (Full system, Inner system, Home group) are removed, with every menu, key and preview route to them. The map is one continuous view: zoom, pan, turn and tilt.
2. **The first visit, and later visits.**
   - The first visit glides out from the active Outpost to a local composition that fits the viewport.
   - With no outpost, it frames the seat's known location.
   - Later visits restore the last pose.
   - The pose is remembered for the session only: in memory, not in settings, not in the save.
3. **Zoom anchors.** A pinch zooms about the fingers. The buttons, the keys and the wheel keep the middle of the map fixed. This amends D187 for the pinch only. **Amended by D220:** the wheel zooms in about the cursor, and out about the middle.
4. **Selection.**
   - A tap or click selects any body, Hollin included, and opens its card at the current scale (D177).
   - A tap on Hollin no longer frames its group.
   - `View base`, or a second tap, enters an owned outpost.
5. **Recenter and Home.**
   - They glide to centre the selection, else the active Outpost, else the seat's location.
   - They keep the current scale, turn and tilt.
   - Home no longer levels the view.
6. **Back from the Outpost.** Three things return to the map:
   - the System map tab;
   - the 75% closing pinch;
   - an outward wheel notch, once the base is at its widest zoom. Below its widest, the wheel zooms the base.
7. **The art pass** is held to a named checklist that the owner approves first.
8. **Delivery.**
   - The work lands as sequential pull requests, before G0.
   - Native GPU runs, frame pacing, recordings and ARM64 touch runs are the owner's, on hardware, and out of scope here.

#### What the map is for

**The map answers questions; it is never required.** Every decision the map shows can also be reached from the rail, so a visit never needs the map (D10).

In A, it answers four questions, each within a 30-second look:
- Where am I, and what is mine?
- What is coming, and when could it arrive?
- Where are my ships going, and when do they land?
- What lies beyond, and how far away is it in light?

B adds two:
- How is my colony, and how old is its news?
- What is moving between my groups, and will help arrive in time?

**Three bands, named by content.** They are not switches: every transition between them is a fade.

| Band | What it shows | What must be legible (texts in the draw list) |
|---|---|---|
| **G, Cradle's group** | The moons apart: the first-visit composition. | "CRADLE · YOU" and "home base · live"; VEIL with its line; HOLLIN; every own ship and contact in view, tagged; Valen's edge light and tag; pointers to Marrow and Tessaly Reach (compact on the phone, D204). |
| **N, Hollin's neighbourhood** | Marrow, the raiders' base once known, and the approaches. | HOLLIN with its count and "· YOU"; MARROW with its distance, light and report age; the scout, in plain words with its earliest arrival; the survey ship in flight to Marrow. |
| **W, the whole known system** | Valen, Hollin and Tessaly Reach. | VALEN; "HOLLIN · 3 moons · YOU" ("HOLLIN · YOU" since D236); TESSALY REACH with its distance, light and report age. |

- **G and N carry every decision in A and B. W carries none.**
- **Cradle is folded into Hollin over two thirds of the range from G to W.**
  - It folds from 1.36 × 10^8 m/mm. That is ln(4.37 × 10^10 / 1.36 × 10^8) = 5.8 of the 8.55 ln-units from G to W.
  - The fold point is computed from the size rule, and the probe captures agree.
  - So "· YOU" on a folded group is a requirement, not polish.

**Only what the seat knows, and three figures with one meaning each.**
- **Bodies are drawn where their known orbits put them now.** That is knowledge, not light, so it carries no age.
- **What is on a body is drawn as last reported.**
- **A contact is drawn where MvpPlan 3.5's one rule puts it now.**
- **Nothing comes from the truth** (D58).
- **The three figures:**
  - *Distance and light delay* are one way, from the seat, now, at the run's delay scale.
  - *The light age of a sighting* is now minus when its light left the contact.
  - *A report's age* is now minus the moment the reported state held there (`asOf`), never the moment the report arrived.
- **Tags, cards, pointers and the scale readout use the same functions.**
  - Today the card uses `LightDelay` at the run's delay scale (BodyCard.cpp:58).
  - The tags use the true speed of light, measured from home (SystemScene.cpp:102, 373).
  - The two agree only at scale 100.

**One priority order for tags, pointers and the key cycle.** When they compete, they are placed in this order:
1. the selection;
2. a contact with an open decision;
3. an own ship arriving or in flight;
4. the seat's place;
5. other own places;
6. home-group bodies;
7. far places;
8. the star's tag (its light keeps it findable, D200).

The scene's tags and the plane's marks share this one order. Today the plane's marks are placed after every scene tag and try only right and left (SystemView.cpp:1283-1304). On day 3 at 10:10 that leaves the scout, the one object that needs the player, with no tag.

#### The pose

**M1. One pose.** `MapPose` is a public aggregate:

```
MapPose {
  double logScale;                 // ln m/mm at the focus
  MapAnchor anchor;                // Star | Group(id) | Body(id) | Mark(id)
  CommonLogic::Vec2 offsetMeters;  // focus = AnchorAt(anchor, t) + offset
  double turnRadians;
  double tiltRadians;
}
```

- **The anchor is sampled from the scene.** It uses the same `StarSystem` call, at the same sim seconds, as the scene being drawn.
- **Mark anchors follow a contact or a ship.** Recenter can follow them as well as a body.
  - A contact after an hour's burn at 1 g moves 35 km/s.
  - At G's scale on the desktop (8.4 × 10^6 m/mm), that is 0.25 mm a minute, so following one is cheap.
- **The selection is kept beside the pose,** not in it, because it does not change the projection. It is saved and restored with the pose.

**M2. One writer for each piece.**

| Piece | Owner |
|---|---|
| `NeuronClient::GestureRecognizer` | Events only. It gains `InputKind::TwoFingersUp`, emitted exactly once at the end of every pinch, twist and tilt. It is game-agnostic, so R9 holds. |
| `NeuronClient` input | Key events gain a KeyUp, or a repeat flag, for M5's held zoom. |
| `GameApp::MapIntent` (new) | A pure function from events to intents. It is given the map rect, the covered rects, the overlay state and the keyboard focus. |
| `GameApp::SystemCamera` | **The only writer of poses**: the target, the shown pose, at most one transition, and anchor rebasing. It offers `Apply(intent)`, `GlideTo(pose, ms)`, `Advance(ms) → moving`, `Shown()` and `CameraAt()`. `Wheel`, `Zoom(factor)` and `Level` go. |
| `GameApp::SystemView` | Turns input into intents and draws `Shown()`. It owns the selection, the retained scene, its latches (M40) and picking. |
| `GameApp::SystemScene` | Its API is unchanged. It becomes the retained record of the last drawn frame, marks and edge tags included. |
| `GameApp::SystemZoom` | The handoff state machine only, with no pose arithmetic. `ViewBetween` moves to the camera as `PoseBetween`. |
| `GameApp::SystemScreen` | Routes requests: the tabs, View base, the second tap, the rail, the closing pinch. It supplies the monotonic clock and consumes the gestures that trigger a glide. |

**M3. One pipeline.**
1. `InputEvent` (float, timestamped).
2. `ReadMapIntents` (double).
3. `SystemCamera::Apply`, which sets the target.
4. `SystemCamera::Advance(monotonic ms)`, which moves the shown pose.
5. One `PerspectiveCamera` per frame.
6. The scene, tags, marks and drawing.

The next frame's picking reads that same scene.

**M4. The session's pose lives in `SystemCamera`, for the process's lifetime.**
- It is never serialized.
- It holds the pose, the selection and the scene's latches.
- A new run, started from the developer page, clears it (D221).
- `m_mapView`, `m_glideFrom` and `m_mapViewInner` are deleted.

#### Zoom

**M5. Every zoom is a change of `logScale`, and positive input zooms in.**

| Input | Step |
|---|---|
| A wheel notch | ln 1.5, with fractional notches summed exactly |
| A press of + or − (button or key) | ln 2 (D221) |
| A held + or − | Continuous: crosses the span from the first-visit scale to the widest in 2.5 s, ± 5%. Key repeats add nothing. |

At that rate a held key goes from G to N (ln 40) in about 1.1 s. That is computed, not run.

**M6. A pinch applies −ln(pinchScale), taken to double at once.**
- Each event is read as previous centroid = position − delta, at pinchScale.
- So the recognizer's first bundled 8 mm delta is applied exactly once.
- Split events compose to one event within 1e-9.

**M7. The target is clamped, and overflow is discarded.**
- The range is [ln 10^6, ln widest(viewport)], with the widest as M44 defines it.
- Because overflow is discarded, a reversal at either clamp moves on the next event.
- A control at its clamp is drawn in `mutedText` with a hairline edge and does nothing. The key does nothing either.

**M8. Discrete input eases; gestures do not.**
- **The ease.** The shown pose moves toward the target by α = 1 − exp(−dt / τ), with τ = 80 ms and dt in monotonic milliseconds.
  - Scale, offset, turn and tilt ease together.
  - 95% of a step lands within ln 20 × 80 = 240 ms.
- **The snap.** Motion snaps onto the target when all of these hold:
  - |Δ ln s| < 1e-4;
  - the focus is within 0.05 px;
  - the angles are within 1e-4 rad.
  - A full snap takes about 700 ms after a press, because 80 ms × ln(0.693 / 1e-4) = 707 ms.
- **Frame rate.** Exponential steps compose exactly, so the settled pose does not depend on the frame rate.
- **Gestures** write the shown pose and the target together, cancel any pending ease, and are never eased.
- **There is no inertia.** A visit has nowhere it must reach quickly (D10).

**M9. Input is eased at the time it happened, not the time it was read.**
- The ease is advanced to an event's timestamp before the event is applied.
- **Why:**
  - Applying input at frame boundaries makes the settled pose depend on the frame rate.
  - Measured by arithmetic on AR's rule: + then − 50 ms later settles at ×0.633 at 60 fps and ×0.686 at 144 fps.
- **Reversal.** A discrete input opposite in sign to the pending motion first rebases (target := shown, at the event's time).

**M10. What each input keeps fixed.**
- **Keys and buttons** change `logScale` only. The focus is untouched, so the middle stays fixed in double by construction (decided item 3).
- **The wheel** (D220):
  - Zooming in keeps the plane point under the cursor fixed, by the pinch's solve below, with the same horizon clamp.
  - Zooming out changes `logScale` only, so the middle stays fixed.
  - A wheel event with no cursor over the map zooms about the middle both ways.
- **A pinch** keeps the plane point under the fingers fixed:
  1. W = `ToPlane`(previous centroid), under the shown pose.
  2. Apply the scale.
  3. Solve the offset so that `ToPlane`(new centroid) = W.
  - The solve is closed-form, because `ToPlane(p) − focus` does not depend on the focus (PerspectiveCamera.cpp:82-97).
- **The horizon clamp.** Near the horizon a finger's ray meets the plane very far away.
  - At 75° tilt, one pinch measured by arithmetic moves the focus 2.6 view heights.
  - So W is clamped to at most 4 camera-distances from the focus, along the same screen direction.
  - A ray that misses the plane uses that clamped point.

#### Pan and follow

**M11. A pan is M10's solve with the scale unchanged, with two limits.**
- **Its gain is capped.** A drag of d mm moves the focus by at most 3 × d × S, whatever the tilt.
  - Without the cap, one drag at 75° tilt can move the view about 80 screen heights (computed).
- **The focus is bounded.** It stays within the known system's farthest orbit × 1.15, the same bound as the widest clamp (M44).
  - A place the seat does not know, such as the raiders' base while it is unknown, never widens the bound.

**M12. The anchor.**
- **Recenter** anchors on its target, with zero offset.
- **A pinch** keeps the anchor and solves the offset.
- **A pan** re-anchors once its centroid has travelled 2 mm in total. The new anchor is the group containing the focus, or the star.
- **Crossing 10^8 m/mm** re-anchors Group ↔ Star.
- **Every re-anchor keeps the world focus within 1e-2 m.** A tighter bound is not meaningful: at 43 AU, one ulp of a double is about 1e-3 m.
- **Re-anchoring is invisible,** so it needs no hysteresis.
- **Why the body, not its group:** with only the group followed, as today, Cradle drifts 8.3 px in 10 sim minutes at 1 cm ≈ 0.1 M km (measured).

**M13. A resize or rotation keeps `logScale`, the anchor and the offset.**
- The middle stays on the same world point.
- Only the clamp may change the scale.
- A glide in progress continues and ends on time.

**M14. Not before G0:** bookmarks, a minimap, edge scrolling and fling. Day 2 has five places, and the rail is the bookmark list.

#### Selection and picking

**M15. A tap selects, and moves nothing.**
- **What it selects:** any body (Hollin and Valen included), contact or own ship.
- **What it does:** opens the thing's card at the current scale.
- **The pose stays bitwise equal.**
- **A second tap on an owned outpost enters it,** but only if the camera has not moved between the two taps. Otherwise it counts as a first tap.

**M16. Picking reads what was drawn.**
- A tap is picked against the scene retained from the last drawn frame, before `Apply` and `Advance`.
- Tags, marks, edge pointers and picking all come from that one record.
- Today the tap is picked from the frame being built (SystemView.cpp:814, 1020). Once motion eases, every pick would land a frame off.

**M17. A moon owns its tap target only while it is drawn as its own.** **Replaced by D236:** a moon is always drawn; it owns its target unless it is drawn inside its primary's 9 mm target, and then a tap means the primary. There is no latch.
- It owns the target while its fold latch is on: on at w ≥ 0.5, off again below 0.35 (M41).
- Otherwise the tap goes to the primary.
- In a one-way pinch, the pick at a fixed pixel changes at most once.
- **Why:** with no rule, a pinch out from the group leaves Cradle at 0.3 opacity over Hollin. Whether a tap on the faint moon selects Cradle or Hollin then depends on a value the player cannot see.

**M18. A cluster's card lists what is inside it.**
- A tap on a cluster selects the primary.
- Its card lists the moons, ships and contacts inside its target, in order of light from the seat, as 9 mm chips.
- A moon becomes a chip when its latch goes off (M17), so the chips and the tap targets change at the same moment. **Amended by D236:** a moon is a chip while it is drawn inside the primary's target, the same test that gives its taps to the primary.
- A chip selects its member without moving the camera.
- Where the chips do not fit, "3 moons ▸" opens them as a popover.

**M19. The selection survives folding.**
- A folded, selected moon keeps its selection brackets on its pip (M38; D222). **Replaced by D236:** a selected moon keeps its brackets on its own disc, at every zoom.
- The card never closes because of a zoom.

**M20. New cards.**

| Card | What it gives | Actions |
|---|---|---|
| **Hollin** | "HOLLIN" and "Giant planet · centre of the home group"; "Live"; distance and light from the seat; the members per M18 | None: no errand fits a giant, and ships do not orbit (D28) |
| **Valen** | "VALEN · the star"; distance and light | None |
| **A contact** | The card the rail shows, with its decide-by and its answer | As on the rail |

#### Recenter, Home, Level and jumps

**M21. Recenter and Home are decided item 5,** with two additions:
- **The target is followed** (M12): Recenter anchors on it.
- **Scale, turn and tilt are kept bitwise.**

**M22. A second Home goes home.** When the view is already on the selection, within 2 mm, Home centres the active Outpost (D221). In B it cycles through the owned outposts.

**M23. A long glide arcs out.**
- **When.** The target lies outside the view.
- **How.** The glide widens until both ends fit with a margin, never past the widest clamp, and returns to the current scale.
- **Easing.** Its first and last 0.3 s change scale by at most 4.5 ln-units a second (0.15 a frame at 30 fps), so the fade bands are not crossed within a frame.
- **Duration.** It runs 450 ms to 1.2 s, by the ln-distance covered. This is a proposed value.
- **Why the arc.** Without it, a Recenter on Tessaly from the tablet's group view crosses about 1,900 empty view-widths.
- **Why "outside the view" rather than two widths.** At a 1.5-width target a straight glide also crosses empty sky. The jump to Marrow from G is 10.6 m of desktop screen at G's scale.

**M24. Level.**
- **When it shows:** the turn or the tilt is more than 5° off the default. It hides again below 3°.
- **The default:** D203's turn in the home group, 0 elsewhere, and a tilt of 55°.
- **What it looks like:** a 9 mm button below Recenter.
- **What a tap does:** glides the turn and tilt back about the middle, at the current scale.
- **Why it is needed.** Home no longer levels the view. On touch, a gesture classified as a tilt on its first 8 mm can leave the view at 75°, with nothing to return by (D221).

**M25. A jump from the rail arrives at its subject.**
- **What happens:**
  1. The pose is restored.
  2. The subject is selected.
  3. If the subject is off the view, the jump recenters it (with M23).
- **The old-light hint's subject** is the newest held contact.
- **Why.** Today the hint only glides out, and leaves the scout unlabelled (decided item 2 is extended, not overturned).

#### First visit and restore

**M26. The first visit of a session.**
- **With an outpost:** a 450 ms glide out from the active Outpost to D203's `HomeGroupView` (fit and turn), the turn taking the shorter arc.
- **With no outpost:** the view sits on the seat's group composition, with no glide.
- **What the composition holds:**
  - Cradle and Veil apart, and tagged (D203);
  - Hollin in view;
  - the readout drawn;
  - on the phone, the pointers to Marrow and Tessaly kept (D204).

**M27. Later visits restore the last pose exactly.**
- The pose is anchor-relative, so a moving body returns to the same pixel within 1 px.
- Today the restore stores an absolute centre. Measured on the tablet after a base visit, Hollin's sphere moved:

  | Sim time in the base | Hollin moved |
  |---|---|
  | 60 min | 6.6 px |
  | 600 min | 64.4 px |
- The restore brings back the latches with the pose, so every tag lands where it was.

#### The handoff to the Outpost

**M28. Four states.** `ZoomStage::Body` is deleted.

| From | Event | To |
|---|---|---|
| Map | Enter(b): View base, a second tap, the Outpost tab or key 1, the rail | Entering(b) |
| Entering(b) | the end time is reached | Outpost(b) |
| Entering(b) | Leave | Leaving(b), from the current closeness |
| Outpost(b) | Enter(b′) | Entering(b′), body to body |
| Outpost(b) | Leave: the System map tab, key 2, the 75% pinch, the wheel out | Leaving(b) |
| Leaving(b) | the end time is reached | Map |
| Leaving(b) | Enter(b) | Entering(b), from the current closeness |
| any | the outpost is lost | Map, with no glide |

**M29. A glide never writes the map pose.**
- Entering first snaps the pending ease, so the map pose is the last pose rendered.
- Entering and Leaving draw `PoseBetween(mapPose, BodyPose(b, t), closeness)`.
- `BodyPose` is anchored on b, with zero offset, at the group fit / 8, recomputed each frame from the current aspect.
- The frame that reaches the end time draws closeness exactly 1. So leaving ends on the map pose bit for bit.

**M30. One glide at a time.**
- A reverse request retargets from the current closeness.
- Every other request is dropped.

**M31. The gesture that triggers a glide is consumed.**
- **After a pinch:** the map ignores two-finger events until `TwoFingersUp`.
- **After the wheel:** the map ignores wheel events until 300 ms of monotonic time pass with none. 300 ms rather than 250 ms, to outlast a touchpad's trailing inertia (hardware check H1).
- **Why.** Today a pinch that keeps closing past 0.75 zooms the restored map once the glide ends.

**M32. The base's wheel-out counts within one wheel gesture.**
- The count resets after the same 300 ms of quiet.
- **Why.** Today it never decays (BaseScreen.cpp:729-740): 0.4 of a notch now and 0.6 an hour later leave the base.
- **"At its widest" is vacuous today.** The base has a single zoom, so any outward notch qualifies, as it does now. A zoom range for the base is out of scope (D221).

#### Time and frames

**M33. The camera runs on a monotonic clock.**
- **The clock.** `std::chrono::steady_clock`, read through `WallClock::MonotonicNow()` in whole milliseconds and passed to `Show`.
- **Sim time** only places the anchors. With the sim paused, the camera still eases and the bodies stay still.
- **Edge cases:**
  - a negative dt changes nothing;
  - a dt over 2 s snaps.
- **Why.** Today it is `WallNow()`, `system_clock` (WallClock.cpp:56-59). That clock can step backwards, and at 144 fps a frame arrives as 6 or 7 ms.

**M34. Frames are requested only while something moves.**
- Every 16 ms while the camera eases or a glide runs.
- Otherwise today's schedule holds:
  - 0.5 px of mark motion;
  - the star's 250 ms for 60 s.
- Detail adds no frames.

#### Detail by approach

**M35. Detail is a function of the pose drawn.**
- Every opacity and fold weight is computed in `BuildSystemScene` from the rendered pose. None runs on a clock of its own.
- The only state carried between frames is the discrete latches. They live in a `SceneMemory` that `SystemView` owns, keyed by stable ids, updated every drawn frame and saved with the session's pose.
- So a settled pose draws identically at 30, 60 and 144 fps, needs no frames of its own, and is testable without a GPU.
- **There is no clock-driven label fade.** Tag switches are instant under hysteresis. **Amended by D228:** a tag that finds or loses its room beside its body, the body still drawn, fades in or out over 0.2 s on the monotonic clock.

**M36. Every fade band spans at least a factor of 1.5 in scale.**
- In a sweep of 1.10× steps, no element's opacity changes by more than 0.25 from one step to the next.
- Nothing appears or disappears above 5% opacity.
- **Why.** A button or wheel step then passes through a band over several eased frames, and reads as approach, not as a cut.

**M37. Moons fold by a ratio that does not change with the turn.** **Replaced by D236:** no moon folds, and nothing below is built.
- **The ratio.** q = (a / S) ÷ (r_primary(S) + r_moon(S) + 0.3 mm), in mm on the plane, unforeshortened. Here a is the orbit's radius, S the scale, and r the drawn radius.
- **The weight.** The moon's disc, tag and ring carry w = smoothstep(1.0, 1.5, q). **Amended by D227:** the band is 1.0 to 1.51, which holds Marrow to M36's 0.25 a step.
- **Why the plane, not the screen.** Turning the view never changes the grouping. Today the fold reads the gap on the screen, so a twist refolds at a fixed scale. On the tablet at 8.1 × 10^7 m/mm, both moons fold at 120°.
- **Why 1.5, not 1.3.**
  - q goes as S^(−2/3), so a band of q from 1.0 to b spans b^1.5 in scale.
  - The graphics engineer's 1.3 spans 1.48× and moves w by about 0.34 per 1.10× step. Both break M36.
  - With 1.5 the band spans 1.84×. The steepest change is 1.5 / 0.5 × 1.25 × 2/3 × ln 1.1 = 0.24 per step.
- **Fold points:**

  | Moon | Folded above | Whole below |
  |---|---|---|
  | Cradle | 1.36 × 10^8 m/mm | about 7.4 × 10^7 |
  | Veil | 1.71 × 10^8 | |
  | Marrow | 3.6 × 10^10 | |

  - The "folded above" points are measured with the 1.3 band and hold under 1.5, since the fold point q = 1 does not move.
  - The "whole below" points move with the band and are re-measured in PR3.
- **This replaces 2.18's "a 3 px gap on the screen"** with a ratio on the plane. The intent, that moons unfold as they outgrow the primary's disc, stands.

**M38. A folded moon stays visible as a pip on its primary's limb, at its true bearing** (D222). **Replaced by D236:** there are no pips; the moon itself is drawn.
- **Where.** The pip is drawn at the primary's projected rim, along the screen direction to the moon's true place.
- **It fades into the real disc** as w rises.
- **The selection brackets and "YOU" stay on the pip,** so the selection never jumps onto Hollin's disc.
- **Spacing.** Pips stand at least 1 mm apart, or merge into the count.
- **Picking.** A pip is pickable only while the primary's drawn radius is at least 2 mm. Below that the tap goes to the primary, whose card lists the moon (M18).
- **What this solves.** No pose can draw Hollin's three known moons apart: Marrow at 0.6 AU and the inner moons at 2.0 to 2.4 million km cannot share a view as discs. "The day-2 fixture shows Hollin's three known moons" is read as the count "3 moons" plus the pips.

**M39. A body's sphere and its point mark cross-fade.**
- The cross-fade runs over 0.5 to 0.7 mm of drawn radius. 2.18's 0.6 mm sits inside it.
- Both shapes are drawn, at complementary opacity.
- The 9 mm tap target is the same before, during and after the cross-fade.

**M40. Hysteresis, on discrete switches only, in physical units.**
- **The folded count** (**gone with D236**)**:** a moon joins the count at w = 0.5 and leaves it at 0.35. **Corrected by D231,** after M17: a moon is its own from w ≥ 0.5 and folds below 0.35, so it joins the count below 0.35 and leaves it at 0.5.
- **A tag keeps last frame's corner** while that corner is still free.
- **Recenter's emphasis and Level's presence** switch at 2 mm and 1 mm, and at 5° and 3°.
- An exponential ease has no overshoot, so the latched state after settling is the same at any frame rate.

**M41. Rings fade by their size in mm, and are drawn once each.**
- **Opacity.** α = smoothstep(1.3 mm, 4.3 mm, D) × (1 − smoothstep(12, 40 view-widths, D)). A moon's orbit is also multiplied by its w (**gone with D236**).
  - D is the analytic projected diameter at the ring centre's depth.
  - This is 2.18's 12–40 px, restated in mm at the tablet's density, so a phone and a desktop read alike.
- **Width and colour.** 0.12 mm (at least 1 px), in `mutedText`. `accent` is kept for the selection, links and buttons.
- **One draw per ring.**
  - Today a ring is 360 overlapping capsules. Their caps overdraw to as much as 4.7× the asked opacity, which reads as beads (measured on the draw list).
  - PR3 draws an adaptive polyline instead: chords of at least 4 px, no caps at interior joints, and max(32, π / acos(1 − 0.25 / R_px)) samples.
  - An analytic ellipse shape in `ShapePS` is deferred, because a ring that crosses the camera's plane projects to a hyperbola, not an ellipse.

**M42. The star hands off between its corona and the edge.**
- Let e be the distance of Valen's centre outside the view, in units of its corona's reach.
- **The edge glow** has strength smoothstep(0.3, 1.0, e), and the in-view corona keeps its own falloff. Today both show at once.
- **The tags:**
  - "VALEN n AU" shows at the edge when e > 0.5. **Amended by D230:** it reads "VALEN · 8.59 AU", in the card's words;
  - the in-view tag shows while the disc is in the view;
  - the distance is from the seat, by the three figures above.
- **The edge light is drawn under the rings and bodies.** Today it paints over them.

**M43. The widest zoom fits the whole known system, at any tilt.**
- **The fit.** The known system's farthest orbit × 1.15, in both map dimensions, at the least foreshortened tilt (20°).
- **The source.** It is computed from what the seat knows, not from a desktop constant.
- **Two consequences:**
  - The clamp never changes while the player tilts at the widest.
  - The system fits on every viewport. Today the widest fits the width only.
- **The cost.** On the desktop the widest scale grows about 11%: 1787 px × 1.15 at 20° against an 1855 px map. That is computed from a flat probe capture. **Replaced by D231** with ADR-050's measured widest: the phone −16%, the tablet +18%, the desktop +26%.

**M44. Labels.**
- **Tags follow the priority order above.**
- **A cluster's tag** always carries "· YOU" when the seat is inside it, and adds "· 1 contact" when a contact inside it has an open decision.
  - Where only one word fits, the open decision wins: what needs the player outranks where the player is.
  - Measured: at W on day 3 at 10:10, the scout's disc lies inside Hollin's cluster target.
- **A far place's tag line** is distance · light · report age, for example "0.60 AU · 5 min light · no report yet".
  - An open offer or an own ship bound there shows on the tag.
  - This restores D176 and ADR-040's age stamp, which the 3D tag dropped (SystemScene.cpp:371-374).
- **A home-group body with no survey** reads "Live · not surveyed", not "No report yet" (D81).
- **A contact's tag** reads in words and time: "in sight · could reach Cradle Thu 20:45", or the dark states' plain words with "dark 3 h". Today it reads "CONTACT 1 / Held". A contact of a raid the seat has heard is named RAIDERS, and its line keeps the hour: "inbound for Cradle · Day 4 09:42", then "besieging Cradle" (D284).

**M45. Precision.**
- **Double:** world positions, orbits, the pose, the focus, the eye, zoom anchors and sim time.
- **Float:** anything relative to the camera, every pixel coordinate and every shader input.
- No world coordinate reaches a shader.
- This is already true of today's code; the rule is stated for the ADR.

**M46. What goes in a shader, and what in the scene.**
- **In the shader** go per-pixel functions of one instance:
  - surfaces, the photosphere, the corona and the backdrop;
  - surface detail by the instance's own radius, each feature fading over 0.5 to 1.5 px of its own width. Today's surface detail has no level of detail and aliases.
- **In `SystemScene`** (CPU, plain data, testable):
  - projection, q, w, every opacity, the latches and the edge-light strength;
  - the tags.
- **`SystemView`** only turns the scene into draw calls.
- **Cost.** A map frame costs 0.15–0.17 ms of CPU in the preview build (measured over 3,000 frames). No new dependency.

#### Controls and what the player reads

**M47. The cluster.**
- **Size.** Without the menu it is three 9 mm targets (+, −, Recenter) with 1.5 mm gaps: 30 mm wide on every class.
- **The gap** between + and − is 1.5 mm, not 0.5 mm, because the two do opposite things. This is an assumption until the touch run.
- **Outlines.** The buttons are `Secondary` on one `SURFACE_OVERLAY_ALPHA` panel. A Quiet button over the corona or the nebula has no edge.
- **Recenter's emphasis.** It is `Secondary` while its target is more than 2 mm from the middle, and `Quiet` otherwise. So it lights up when the player drifts away, which teaches what it does.
- **Recenter's label.** It reads "⌖ Recenter" in landscape, and the glyph alone on the phone.

**M48. The scale readout is a bar.**
- **Where.** It sits over the cluster, in the menu's old slot.
- **The bar.**
  - It is horizontal and true at the middle. The camera's right vector is level, so a horizontal length at the focus is exact at any tilt and turn.
  - It is 8 to 24 mm long, showing the largest 1-2-5 distance that fits.
- **The lines.**
  - The distance line is above the bar, bold, in `text`.
  - The light-time line is below it, regular, in `mutedText`.
  - Both are at the body em, on the world-label backing (`background` at 0.82).
- **The units:**

  | Distance | Distance line | Light line |
  |---|---|---|
  | under 1 million km | "200,000 km" | "0.67 s light" |
  | 1 to 10 million km | "2 million km" | "6.7 s light" |
  | from 0.1 AU | "0.5 AU" | "4.2 min light", "2 h 46 min light" |

- **Never "0".** The closest zoom reads "10,000 km". **Corrected by D231:** it reads "20,000 km", the largest 1-2-5 distance within the 24 mm bar. Today, at 0.06 AU, it reads "0 MIN LIGHT".
- **One light function.** The light time comes from the same function as the cards, at the run's delay scale.

**M49. The crumb says where the player is.**
- It names the group at the focus once its moons have unfolded ("HOLLIN / NAVIGATION"), and the system otherwise ("VALEN / NAVIGATION").
- It reads M40's latch, so the crumb and Hollin's count never disagree.

**M50. Edge pointers for the selection and the Outpost.**
- The selection and the active Outpost each get an edge pointer when they are off the view.
- In the priority order, they come before the far places.
- PageDown and PageUp cycle the selection through the same order: the selection, contacts with an open decision, own ships in flight, the seat's place, then the bodies by light from the seat.

**M51. Discovery, with no coach mark.**
1. **The first glide out.** The readout counts up during it, so the readout is seen to be the zoom.
2. **The resting composition.** The pointers and Valen's edge light invite zooming out.
3. **The footer, which teaches by interaction mode and stage, at the body em:**

   | Mode | Footer |
   |---|---|
   | Touch, at first | "Pinch to zoom · drag to pan" |
   | Touch, after the player has zoomed and panned this session | "Tap a body for its card · twist to turn" |
   | Mouse | "Click a body · drag to pan · wheel to zoom · right-drag to turn and tilt", with key chips "+ − zoom · Q E turn · R F tilt · Home recenter" |

**M52. The keyboard.**
- **The map holds the focus on arrival,** so the arrows pan (D202).
- **Tab order:** +, −, Recenter, Level (if shown), the card's actions, Legend, the bodies' tags (nearest the middle first), the edge pointers, the rail, the footer tabs, the top bar.
- **Enter on a tag** does what a tap does. A second Enter on an owned outpost enters it.
- **Esc** closes the legend, then gives the focus back to the map, then puts the card away.
- **Focus rings** on the map carry a 0.3 mm `background` keyline outside them. A bare `focus` ring reaches only 2.13:1 against the corona's bright side (measured around the VALEN tag in `d-view-full`).

**M53. Layout by class, unchanged.**
- **Landscape:** the cluster at the upper right, the card at the lower left, Legend at the lower right.
- **The phone:** the cluster at the upper right, a full-width card above the footer, Legend above the card.
- **The phone's covered strip across the foot (0 to 46.4 mm) is freed** for tags and pointers.
- **A map too short for the card (D229).** On a phone turned to landscape, where the card would reach the title or the cluster, the card is a sheet up from the map's foot beside the cluster, and the title and Legend stand aside while it is open.
- **Interaction mode changes words only, never positions.** A 2-in-1 that folds its keyboard back must not move a control under the finger (ADR-048).

#### What goes

- **The framings:** `SystemFraming` and its menu (`FrameHome`, `ShownFraming`, `HomeFraming`, `m_pendingFraming`, `m_framing`, `FRAMING_POPOVER` and the menu's covered rect, SystemScreen.cpp:49, 692-695, 855-885).
- **Hollin's re-framing** (SystemView.cpp:1057-1083).
- **`Level`** and the levelling in Recenter. M24's Level is a new glide, not that code.
- **`ZoomStage::Body` and `_hasBase`.** `Glide` returns before reaching it (SystemScreen.cpp:230), so the stage is dead today.
- **The bench helper `Framed()`,** with its 15 references.
- **The 15 `Shoot.py` routes** that tap "Inner system ▾" (Shoot.py:83-85, 100-111).

#### The art checklist, for the owner's approval

**The target.**
- The target is the approved mockups `Design/Mockups/D200/1-full-system-desktop.png` to `4-hollin-group-phone.png`, not `slice4/`. Slice 4 is today's map (D223).
- Each item is judged on the day-2 08:26 fixture, on the desktop, the tablet and the phone, at the widest, mid and near poses.
- "Preview" means a metric script on the software render or on the draw list. Items marked *hardware* are confirmed on WARP or the device, because the preview's lines are aliased.

| # | What changes from today | How it is judged |
|---|---|---|
| AC-1 | Stars sit on the sphere they are seen along. Today a placement bug in `BackdropPS` leaves 7 stars where the formula gives about 838 | At least 0.4 stars brighter than 0.12 per 100 mm² of map on the desktop (the mockup has 0.58; today 0.007), and at least 2.0 brighter than 0.03 (mockup 1 has 2.6; D226). No star is brighter than half a point mark's ring |
| AC-2 | Star density is the same per millimetre of screen on every device (D223) | Per 100 mm², the phone and the tablet within 1.5× of the desktop |
| AC-3 | A few bright stars carry a small cross | Stars brighter than 0.8 have four arms of 1.5 mm or less. At least 3 on the desktop's widest view |
| AC-4 | The teal clouds return | Teal weight above 0.25 on 15–28% of map pixels, and violet on 28–44%, in every view (the mockups have 17–26% and 30–42%; narrowed by D226) |
| AC-5 | The nebula has finer structure | At least 4 base noise cells across the desktop map (the mockup has 5.3; today 1.6) |
| AC-6 | The sky stays dim | The backdrop alone has a mean map luminance of 25/255 or less on every device (today the phone is at 40.7). Its clouds' luminance at the 98th percentile is 28/255 or less, and their chroma at the 90th 27/255 or less (mockup 1: 24.7 and 24.0; D226) |
| AC-7 | Rings are continuous (M41) | Along a ring, the line's peak luminance varies by 10% or less (today +51% every 15.4 px). On the draw list: blended opacity at Marrow's ring at the widest is within ±15% of the asked value. *Hardware* |
| AC-8 | Rings are hairlines in `mutedText` | 0.15 mm wide or less, at M41's fade. *Hardware* |
| AC-9 | No body is a hole | Each drawn disc's mean luminance is at least 1.3× its sky ring at 1.5 to 3 radii (Marrow at mid is 0.84× today). "As last reported" dimming stays, above this floor |
| AC-10 | Valen is the brightest thing at the widest view | Its photosphere's peak is above every other element's on all three devices |
| AC-11 | Text and focus read against the sky | Tag text reaches 4.5:1 against the 95th percentile of the sky within 5 px of its box (the median hides a star or a corona streak), with a 0.3 mm dark halo, `background` at 0.82. The readout's lines reach 4.5:1. Map focus rings reach 3:1 against the corona and lit discs, by M52's keyline. Controls over the world keep an outline |
| AC-12 | Valen is findable from every pose | Off the view: the edge light and "VALEN n AU", clear of every covered rect (the cluster, the title, the card, Legend). In the view: the corona |
| AC-13 | Hollin at mid and near | At least 12 mm at mid on the desktop, with at least 5 band edges across the disc. At near, at least one storm oval on the lit half. Side by side with mockups 2 and 3 |
| AC-14 | Cradle and Veil are distinct at a glance | A lit-half ΔE76 of at least 40 at near on every device (54 today). Cradle's lineae visible at 8 mm or more, side by side with mockup 4 |
| AC-15 | Veil's limb is warm | On the day side, the outer 10% ring has b* at least that of the interior. The hue stays the approved mockup's rust (D223) |
| AC-16 | Overlay sizes in mm hold on every device | The name at 2.9 mm, the line at 2.3 mm, the point mark at 1.2 mm with its ring, measured from the draw list. This is recorded in UIDesignSystem 4 as D200's exception to "nothing smaller than the body em" |
| AC-17 | Nothing pops | M36's sweep, on draw lists, at all three bands and on all three devices |
| AC-18 | Folded moons stay findable (**retired by D236**) | At the phone's widest view, where Hollin is 10.9 px across, pips stand at least 1 mm apart or merge into the count, and the selected pip's brackets stay visible (M38) |
| AC-19 | The world and its overlays are drawn in layers | The draw list is in three layers. 1, the world: the sky, Valen's edge light, the bodies far to near with the corona. 2, the diagram: rings, point marks, the selection. 3, the labels: tags, pointers, the readout, the controls. Diagram and labels are flat Theme tokens, never lit. Judged by the order of shape kinds in the draw list, and by Veil's lit half within ΔE 3 with and without the edge light |
| AC-20 | Every overlay colour is a Theme token | No colour literal in the map's overlays. Tag bars are `accent` and rings `mutedText`; amber keeps meaning "requires attention" (D223) |

#### The test plan

**The bench.**
- **The clock.** The camera's clock is injected through `Show`, in milliseconds. `Run(ms, fps)` steps it by round(k × 1000 / fps), counted cumulatively, so every rate meets at whole seconds. `Settle()` steps 16 ms frames until no motion frame is asked for, and fails after 10 s.
- **No test reads real time.**
- **Fixtures in one shared header,** registered in the test project's `.vcxproj` and `.filters`:

  | Fixture | Pixels | Density | Mode |
  |---|---|---|---|
  | Desktop | 3200 × 2000 | 7.559 px/mm | Mouse, matching the preview |
  | Tablet | 2560 × 1706 | 9.343 px/mm | Touch |
  | Portrait phone | 780 × 1688 | 11.143 px/mm | Touch |
  | Landscape phone | 1688 × 780 | | |

  The header also holds:
  - the moment: day 2 08:26, `SimTime{} + 48,360 s`, with Cradle's report heard;
  - day 3 10:10, with the scout;
  - a run with no outpost;
  - delay scale 500;
  - tilts of 20° and 75°.

  `DAY_TWO_SECONDS`, duplicated today in two suites, moves into it.
- **Every loop in a test asserts a minimum count.**

**New tests, by the rule they prove.** All settle unless stated.

| Test | Rule | What must hold |
|---|---|---|
| `EveryDiscreteZoomKeepsTheMiddle` | M5, M10 | Buttons, keys, wheel −2 and 8 × −0.25 notches, off the star: the middle drifts ≤ 1 px, and 8 × 0.25 equals 1 × 2 within 1e-12 in ln s |
| `TheWheelZoomsInAboutTheCursor` | M10 (D220) | Wheel +2 with the cursor on Tessaly at the widest: Tessaly's pixel moves ≤ 1 px; at 75° tilt the horizon clamp holds |
| `APinchKeepsThePointUnderTheFingers` | M10 | A centroid at (0.3w, 0.7h), scale 1.5, delta (40, −25): the plane point follows the fingers within 1 px. One event equals N split events within 1e-9. At 75° the horizon clamp holds |
| `TheFirstBundledPinchIsAppliedOnce` | M6 | The recognizer's output gives Δ ln s = ln 1.25 ± 1e-6 |
| `AReversalRebases` | M9 | Wheel +3, then −3 at 50 ms: ln s returns within 1e-12, and the path never goes further in after the reversal |
| `BothClampsDiscardOverflow` | M7 | At the widest, − ×4 then + ×1 lands one step in. The same at the closest. The control's disabled state is set |
| `HeldZoomRate` | M5 | Held + with no KeyUp: the rate is within ±5%, and repeats add nothing |
| `SameSettledPoseAt30_60_144Fps` | M8, M9 | Wheel +2 at 0 ms, a 200 px pan at 120 ms, wheel −3 at 250 ms. Settled: ln s within 1e-12, the focus within 1 m, the angles exact. Mid-ease within 1e-9 |
| `NinetyFivePercentWithin250Ms` | M8 | A press reaches 95% of its step by 250 ms, and snaps by 1 s |
| `MotionEndsAndStopsAskingForFrames` | M34 | 16 ms while easing; then the star's schedule; then nothing. A dt of −5 s changes nothing; a dt of +600 s snaps; no NaN |
| `APausedSimStillEases` | M33 | The ease completes with bodies bitwise still. At the closest zoom on Cradle, at 1 sim min per frame for 60 frames, Cradle stays within 0.5 px |
| `RecenterFollowsTheBody` | M12, M21 | Scale, turn and tilt are bitwise unchanged. The target stays centred within 1 px over 10 sim minutes |
| `ReanchoringIsInvisible` | M12 | Group ↔ Star at 10^8 m/mm, and Body → Group on a pan: the focus moves within 1e-2 m |
| `ATapOnHollinSelectsItAndMovesNothing` | M15, M20 | Hollin's card shows, and the pose is bitwise equal |
| `ASecondTapEntersOnlyIfNothingMoved` | M15 | Cradle tapped twice enters. A pan between the taps does not. Veil tapped twice stays on the map |
| `ATapPicksWhatWasDrawn` | M16 | During an ease, a tap at X's last drawn pixel selects X |
| `APickChangesOnceInAOneWayPinch` | M17 | A fixed pixel over Cradle and Hollin, in 30 pinch steps outward: the pick changes once |
| `AClusterCardListsItsMembers` | M18 | At W, Hollin's card lists Cradle, Veil and Marrow, and on day 3 the scout. A chip selects without moving the camera |
| `TheGestureThatLeavesIsConsumed` | M31 | 30 pinch steps of 0.95, crossing 0.75 at step 6; and wheel −1 then 15 × −0.1 every 33 ms. Both settle on the captured pose |
| `TwoFingerGesturesEndOnce` | M2 | GestureRecognizerTests: every pinch, twist and tilt ends with exactly one `TwoFingersUp` |
| `TheHandoffTable` | M28 to M30 | One test per row, including both reversals and the lost outpost |
| `TheMapReturnsExactlyAfterTheBase` | M27, M29 | Turn +30°, tilt 40°, a pan, zoom ×4, View base, 60 sim minutes, back: the angles and ln s within 1e-12, the followed body's pixel within 1 px (6.6 px today), the tags in the same places, the last glide frame equal to the destination within 0.01 px |
| `ANewRunStartsFresh` | M4 (D221) | A new run from the developer page opens on the first visit, not the last run's pose |
| `FirstVisitIsLocal` | M26 | On every viewport: Cradle and Veil apart and tagged; Hollin in view; the readout drawn; no text ending in " ▾"; the phone's pointers kept; with no outpost, the seat centred within 1 px |
| `ResizeMidGlide`, `ResizeMidEase` | M13 | A tablet turned to portrait halfway through: ends on time plus one frame, refitted, with Cradle and Veil apart. The middle drifts ≤ 1 px, and no NaN appears |
| `TheWheelOutCountsOneGesture` | M32 | 0.4 of a notch, a 300 ms gap, then 0.6: the player stays in the base |
| `FoldIsTurnInvariant` | M37 | The same folded count at turns of 0°, 90°, 180° and 270°. **Gone with D236;** `NothingAppearsOrGoesAsTheViewZooms` holds every moon in the scene at every step |
| `NothingPops` | M36, AC-17 | 400 steps of 0.05 notch: opacities monotone in size, ≤ 0.25 per 1.10× step, and a ±0.05-notch oscillation makes at most one switch |
| `RingsFadeInMillimetres` | M41 | The same opacity at the same diameter in mm on all three devices |
| `TheStarHandsOff` | M42 | Checks at e = 0.3, 0.5 and 1.0. Never both the corona and the edge tag at full |
| `TheWidestFitsTheKnownSystem` | M43 | No edge pointers at 20° and at 75°. On day 2 Hollin's tag reads "HOLLIN · 3 moons · YOU"; "HOLLIN · YOU" since D236 |
| `ProjectionKeepsPrecision` | M45 | Cradle at the closest zoom with the focus 43 AU away lands on the same pixel within 0.01 px as with the focus at Hollin |
| `TheScaleReadoutFollowsTheScale` | M48 | A table from 10^6 to 2.5 × 10^11 m/mm: the bar's length times the scale equals D within 1%, never "0", and no line cut |
| `TheFiguresAgree` | figures | At delay scale 500, a body's tag and its card give the same light delay |
| `TheScoutIsTaggedFirst` | priority order | Day 3 10:10, at N: the scout's tag is placed |
| `TheOldLightJumpArrives` | M25 | Day 3 10:10, tap the hint: the scout is selected, on screen and tagged |
| `OverlaysOwnTheirInput` | M2 | A wheel over the card or the rail does not zoom. A pinch that starts on the map keeps the map across the rail |
| `KeyboardReachesTags` | M52 | Tab from the map to Cradle's tag, then Enter, gives Cradle's card |
| `TheLayersAreInOrder` | AC-19 | The order of shape kinds in the draw list |

**Existing tests.**

| What changes | Tests |
|---|---|
| **Deleted** | `ABodyWithoutABaseEndsInItsSheet` (dead path); `ATapOnHollinFramesItsGroupAndTheMoonsPart`; the helper `Framed()` |
| **Changed** | `ItOpensOnTheHomeBase…` (drop `ShownFraming()`); `TheStarIsSizedByTheRule…` (start at the widest and settle); `DockedTheSeatIsABadge…` (no menu tap); `EveryZoomKeepsTheMiddle…` (the pinch is split out to M10); `ATapPicksTheBodyUnderItAtEveryFraming` (a loop over scales, where Hollin now gives a card); `TheHomeBaseIsAlwaysTagged`; `TheFullSystemFitsEvenThePhone` (through the clamp); `ATwistTurns…`; `TheKeysTurnTiltAndRecenter` (Home no longer levels); `AtTheStartTheHomeGroupShowsCradleAndVeilApart`; `ThePhonesHomeGroupPoints…`; `TheGlideEases…` (adds turn, tilt and the destination); `SystemCameraTests::TheZoomRange…` (the widest grows about 11%, M43) |
| **Kept and extended** | `AZoomOutAtTheWidest…`; `OutThenInReturns…`; `APinchOutPastTheBasesWidest…`; `ATapSelectsAndViewBase…`; `TheStarBoils…`; `AGlideTakesNoOther…` |
| **Untouched** | The flat `MapScreen`'s suites (FramingTests, MapCameraTests, MapScreenTests, MapLabelsTests, MapMarksTests), which test `FramingKind`, not `SystemFraming` |

**The preview.**
- **New driver actions:**
  - `settle`;
  - `wheel:N[@X,Y]`;
  - `pan:DX,DY`;
  - `pinch:S@X,Y`;
  - `resize:WxH`;
  - `scale:M`, for art captures only and never as a player's route.
- **`Shoot.py`:**
  - The `{d,t,p}-system-home` shots go.
  - The `-view-*` shots are rebuilt as `{d,t,p}-map-{first,widest,mid,turned}`.
  - New shots:
    - `t-map-glide-{0,25,50,75,100}`;
    - `t-map-fade-{1..6}`, in half-notch steps;
    - `t-map-hollin-card`;
    - `t-map-recenter`;
    - `t-map-return-{before,after}`, around `advance:60`;
    - `p-map-rotated`;
    - `d-map-valen-offscreen`.
  - Every shot settles rather than waiting 500 ms.
- **Metric scripts** under `Tools/ScreenPreview/` for AC-1 to AC-6, AC-9 to AC-16 and AC-18. These are development tools (R14).

**The owner's hardware checklist.** It becomes `Design/Playtests/SystemMapHardware.md` in PR2.

| # | What the owner does | What must hold |
|---|---|---|
| H1 | x64, with a detented wheel and then a precision touchpad | The middle holds. Nothing zooms after a base exit or from inertia. 300 ms of quiet is enough |
| H2 | Record a 4-notch zoom on a 60 Hz and a 144 Hz monitor | The ease takes the same time, ± one frame. CPU stays under 6.9 ms during motion at 144 Hz. Frames stop 1 s after settling and after the star's 60 s |
| H3 | ARM64 Snapdragon X, touch: fingertips on Cradle, then pinch | Cradle stays under the fingertips. Twist and tilt classify. The 0.75 pinch leaves without zooming the map. A second tap enters. Targets are ≥ 9 mm. The 1.5 mm gap between + and − holds under a finger |
| H4 | Fold the 2-in-1's keyboard back mid-glide | The layout reflows, and the pose is kept |
| H5 | Rotate or resize mid-glide | No snap-back and no blank frame |
| H6 | The native GPU: the closest zoom on Cradle at high dev speed | No jitter. Valen's edge light shows. A slow touchpad zoom fades rather than pops. Rings are continuous hairlines (AC-7, AC-8) |
| H7 | Sleep, resume, or set the clock back a minute mid-motion | Motion completes or snaps, and never reverses |
| H8 | Hold + on a keyboard | M5's rate, with no stutter from key repeat |
| H9 | Release builds on x64 and ARM64 | H1 to H3 pass |

#### Pull requests

| # | What lands | Done when |
|---|---|---|
| 0 | This section and D219 to D225. No code | Done: approved on 10 December 2026 |
| 1 | **Camera core.** `MapPose`, `MapIntent`, the reworked `SystemCamera`, the monotonic clock (M33), easing, clamps and timestamped input (M5 to M10), the pinch about the fingers, anchors and rebasing (M12), glides as camera transitions (M29), picking on the retained scene (M16), the bench's clock and fixture header, the driver's `settle`, `wheel`, `pan` and `pinch`. ADR-049 lands as a file. The framing menu is still there | The camera tests above pass; Debug x64 and ARM64 build; the checkers and CI are green; the previews differ only where the pinch now holds the fingers. **Landed on 10 December 2026 without `MapIntent` and the fixture header, which move to PR 2** (ADR-049, "Not done here"). The previews' only differences are the 2.4 s that `settle` adds, which moves the star's surface and ends the top bar's change flash, and the draw order of two bodies that do not overlap; no route pinches |
| 2 | **The continuous map.** `MapIntent` and the bench's fixture header, from PR 1. Everything under "What goes". The four-state handoff, its reversal and consumption, with `TwoFingersUp` and KeyUp (M28 to M32). The first visit and restore (M26, M27). Recenter, Home, the second Home, the arc and Level (M21 to M24, per the answers). Selection of any body, the new cards and the cluster's card (M15 to M20). The rail's jumps (M25). The widest clamp (M43). The cluster, readout, crumb, discovery footer, keyboard and layout (M47 to M53). The previews rewritten, the hardware checklist, and the amendments to `Interface.md` 3.3, 8.5 and 8.7, `UIDesignSystem.md` 4 and ADR-045 | The handoff, selection, first-visit, restore, readout and keyboard tests pass; the rewritten shots render; nothing anywhere ends in " ▾". **Landed on 10 December 2026, in five commits** (ADR-050). The latches stay with PR 3, so the crumb reads the scene's fold state until then. The closest zoom's readout reads "20,000 km", not M48's "10,000 km". M43's widest is measured in ADR-050 and replaces the "about 11%" above. The hardware checklist is `Design/Playtests/SystemMapHardware.md` |
| 3 | **Detail by approach.** `SceneMemory` and its latches (M35, M40). The fold ratio, the pips and their picking (M37, M38, M17). The sphere ↔ point fade (M39). Rings in mm, drawn once (M41). The star's hand-off and the edge light under the bodies (M42). One priority order for tags and marks, the cluster tag, far-place ages, "Live · not surveyed", contacts' words, one light function, edge pointers and PageUp/PageDown (M44, M50). A far place's card offers "Send a ship here" for survey and move, and gives its flight time at 1 g (D224). The map-use log (D225) | The detail, label and figure tests pass; `t-map-fade-*` shows no pop on the draw lists; the log's own test pins its header. **Landed on 10 December 2026, in four commits** (ADR-051). M37's band breaks M36 for Marrow by 0.003, left for the owner (ADR-051, Open). The tags give distance in the card's words, so the star's edge tag reads "VALEN  8.59 AU". The map-use log is `MapUse.csv` |
| 4 | **Art.** No camera changes. AC-1 to AC-20: the backdrop's star placement, the teal, the nebula's scale, halos, keylines, layer order and tokens, the surfaces' level of detail (M46). Captures go to the owner, side by side with mockups 1–4 | The metric scripts pass on every capture. The owner approves the captures against the checklist. **Landed on 10 December 2026, in one commit** (ADR-052). `Tools/ScreenPreview/MapMetrics.py` passes AC-1 to AC-6, AC-9 to AC-16 and AC-18 on the nine map shots. `SystemScreenTests` carries AC-17's sweep and AC-19's order. Rings stop where a body stands on them, as the mockups draw them. A moon's tag now fades out with its weight rather than going at the fold latch. Contacts move to `warning`. One tag still loses its room at full opacity in the desktop's sweep, which is left for the owner (ADR-052). The captures and the hardware checks, AC-7 and AC-8, are the owner's |
| 5 | **The owner's answers after PR 4.** D226 to D232: the sky held to the mockups, the band of 1.51, the tag fade on the clock, the turned phone's sheet, " · " in the tags, and the readings confirmed | `MapMetrics.py` passes with AC-1, AC-4 and AC-6 tightened; `NothingPopsOnTheDrawList` follows each fade frame by frame with no pop; the turned phone's card fits. **Landed on 10 December 2026, in one commit** (ADR-052, "After PR 4") |

After PR 5 come the owner's hardware runs, H1 to H9, then G0.

#### ADR-049, draft: "The map's camera: one pose, one pipeline"

It was written here for review, and landed as `Design/ADR/ADR-049-The-Maps-Camera.md` with PR 1, which records what PR 1 left to PR 2.

**Context.**
- The pose is held in three classes.
- Glides store absolute framings, so a return drifts: 6.6 px after 60 sim minutes in the base, 64.4 px after 600 (measured on the tablet).
- Discrete inputs jump.
- The pinch zooms about the middle and does not compose across events.
- The clock is `system_clock`, in whole milliseconds.
- No event marks the end of a two-finger gesture.
- The owner removed the framings (D219).

**Decision.**
- **One pose.** An anchor-relative pose in log scale (M1), written only by `SystemCamera` (M2).
- **One pipeline.** Input → intent → target → shown, eased at τ = 80 ms on a monotonic clock, with input applied at its own timestamp (M3, M8, M9, M33).
- **What stays fixed.** The middle for discrete input; the plane point under the fingers for a pinch, clamped near the horizon (M10).
- **Glides** interpolate without writing the map pose and end on it bit for bit (M29).
- **The handoff** has four states and consumes the gesture that triggered it (M28, M31).
- **Detail** is a function of the pose plus latches kept with the pose (M35).
- **Precision.** Double for the world, float relative to the camera (M45).

**Forecloses.**
- Momentum after a pan.
- Persisting the pose beyond the session.
- Easing by frame count.
- A screen writing the camera directly.
- An absolute framing kept for restore.
- A fade on its own clock.

#### Disagreements settled here

| Between | The disagreement | Settled as | Why |
|---|---|---|---|
| The architect's τ = 80 ms and the RTS designer's "settles within 250 ms" | A full snap takes about 707 ms | "95% within 250 ms" (M8) | With τ = 80 ms, 95% lands by 240 ms. Settling fully in 250 ms needs τ ≤ 28 ms, which reads as a jump |
| The graphics engineer's fold band (1.0–1.3) and the art director's "at least 1.5×, at most 0.25 a step" | 1.48× and 0.34 a step | A band of 1.0–1.5 (M37) | It meets both rules: 1.84× and 0.24 a step |
| The architect's frame-boundary rebase and the graphics engineer's review | ×0.633 against ×0.686 by frame rate | Input applied at its timestamp (M9) | Settled poses must not depend on the frame rate |
| The architect's pinch solve and the graphics engineer's review | 2.6 view heights per pinch at 75° | The horizon clamp (M10) | |
| Rebase tolerance: 1e-6 m or 1e-2 m | | 1e-2 m (M12) | One ulp of a double at 43 AU is about 1e-3 m |
| Follow hysteresis (graphics) against a single threshold (architect) | | A single threshold (M12) | Re-anchoring is exact, so nothing is seen to switch. The graphics engineer withdrew theirs |
| Point ↔ sphere at 0.5–0.7 mm (graphics) or 0.6–0.75 mm (art) | | 0.5–0.7 mm (M39) | The art director adopted it |
| Ring fade at 1.3–4.3 mm (graphics) or 1.6–5.3 mm (art) | | 1.3–4.3 mm (M41) | The art director adopted it. Both are "12–40 px" at different densities |
| A clock-driven label fade (art) against "detail is a function of the pose" (graphics) | | No clock fade; instant switches under hysteresis (M35) | The art director accepted this as the fallback. It keeps settled frames testable |
| Wheel quiet gap: 250 ms (architect) or 300 ms (RTS) | | 300 ms (M31) | It outlasts touchpad inertia; checked on hardware in H1 |
| A long glide: past one view-width (RTS) or two (UI/UX) | | Whenever the target is off the view (M23) | A straight glide at 1.5 widths still crosses empty sky |
| Re-anchoring: on any pinch (architect) or on 2 mm of centroid travel (RTS) | | 2 mm, for a pan; a pinch keeps the anchor (M12) | A pinch about the fingers already holds the point the player is looking at |
| The selection marker on the pip (graphics) or on the primary (UI/UX, RTS) | | On the pip (M38, M19) | UI/UX and art both adopted it. "CRADLE · with Hollin · 3 moons" measured 43.5 mm against 25.9 mm, and the phone's tag already reaches the screen's edge |
| Latches recomputed on restore (art) or saved with the pose (architect) | | Saved (M27, M35) | Otherwise a restored frame can place its tags differently |
| A request during a glide: dropped (QA) or reversed (architect) | | Reversed (M30) | QA adopted it |
| Ring colour: `accent` (art) or `mutedText` (UI/UX) | | `mutedText` (M41) | An accent ring through an accent selection ring hides which one means "selected" |
| The cluster's zoom buttons: Quiet (`Interface.md` 3.3) or Secondary | | Secondary on a panel (M47) | A Quiet button over the corona has no edge. 3.3's example is amended in PR2 |
| Cluster tag: the most important hidden thing (RTS) or always "· YOU" (game designer) | | "· YOU" always, and an open decision appended; the decision wins where one word fits (M44) | What needs the player outranks where the player is, and the second never changes in A |
| Step size for "G to N in 3 inputs" | A 3.4× step makes fine zoom coarse | Met by a held key in about 1.1 s (M5), with presses at 2× | The game designer reworded their requirement. D221 settles 2× |

#### Dissents from the decided items

**D-1, on decided item 3: the wheel should zoom in about the cursor.** The RTS designer raised it, with the game designer's case added in review. **Accepted (D220).**
- **First case, from the draw list.**
  - *Input:* one wheel notch in, with the cursor on Tessaly Reach.
  - *State:* the desktop's widest view. Tessaly is 1121.8 px right of the middle, and the map's half-width is about 1290 px.
  - *What goes wrong:* Tessaly moves to 1682.7 px, under the rail.
- **Second case, which carries a decision.**
  - *State:* day 3 at 10:10 on the desktop. The scout sits 952 px right of the middle.
  - *Input:* one notch in, toward the scout.
  - *What goes wrong:* the scout moves to about 1428 px right of the middle, past the map's edge. Selecting it, pressing Home and zooming takes three inputs, at the one moment the game is urgent.
- **Their proposal:** the wheel zooms in about the cursor and out about the middle.
  - Zooming out about the middle still answers D187's report.
  - Buttons, keys and the pinch are unchanged.
- **What it costs:**
  - The wheel's middle-fixed test splits in two.
  - The cursor's point needs the same horizon clamp as the pinch (M10).

**The jump extension (game designer, reclassified by the RTS designer).** Decided item 2's "restore the last pose" is kept. A jump from the rail then selects its subject and recenters on it (M25). This adds to item 2 without overturning it. Approved with the design.

No other role found a concrete failure in a decided item.

#### Questions for the owner

**Answered on 10 December 2026.** The owner chose the recommendation, marked ✓, on every question (D220 to D225), and deferred Q17 to SB.

- **Q1. Dissent D-1: how does the wheel zoom?**
  - ✓ In about the cursor, out about the middle.
  - Both ways about the middle, as decided.
  - *Recommended* because the scout case loses the threat on the first notch.
- **Q2. What does one press of + or −, as button or key, step?**
  - ✓ 2×, with a held press continuous.
  - 3.4×, so that three presses go from G to N.
  - *Recommended* because a 3.4× step throws a body at 40% of the half-width off the view on one press.
- **Q3. May a folded moon show as a pip on its primary's limb, carrying its selection and "YOU" (M38)?**
  - ✓ Yes.
  - No: the fold leaves only the count on the tag.
  - *Recommended* because without pips, "YOU" and a selected moon are words on Hollin's tag from 2–3 notches out.
- **Q4. Should there be a Level control (M24)?**
  - ✓ Yes, shown only when off the default, back to D203's turn and 55°.
  - Yes, back to north and 55°.
  - No.
- **Q5. Does a second Home, already on the selection, go to the active Outpost (M22)?**
  - ✓ Yes.
  - No.
- **Q6. Does Recenter follow a contact or a ship, as well as a body (M1, M12)?**
  - ✓ Yes.
  - Bodies only.
- **Q7. Tag bars and rings.** D207 makes amber mean "requires attention".
  - Tag bars: ✓ `accent`, or amber as the mockups have them.
  - Rings: ✓ `mutedText`.
- **Q8. Veil.**
  - ✓ The rust of the approved mockup and `PlanetPS.hlsl`, with a warm limb.
  - The ochre haze your brief named, which changes the palette.
- **Q9. Starfield density.**
  - ✓ The same per millimetre of screen.
  - The same per angle of sky, which makes the phone 4.7× denser and can bury Tessaly's 1.2 mm point mark.
- **Q10. When does the session end, for the pose?**
  - ✓ At process exit, or when a new run is started from the developer page.
  - At process exit only.
- **Q11. The base's zoom.**
  - Should the wheel-out count only within one wheel gesture (M32)? ✓ Yes.
  - Does the base gain a zoom range, which would give item 6's "at its widest" a meaning? ✓ Not in this work.
- **Q12. The art target.**
  - ✓ The approved mockups `D200/1.png`–`4.png`.
  - The `slice4/` captures. They are today's map.
- **Q13. Do you approve AC-1 to AC-20 as the named checklist (decided item 7)?**

Q14 to Q17 are outside the camera, but the map exposes them.

- **Q14. Marrow's card in A.**
  - ✓ Offer "Send a ship here" for survey and move, as the rules and D192 already allow. This amends D176's "inspected but not acted on".
  - Keep D176, and correct the card's wording.
- **Q15. A log of map use for G0's debrief question 4.**
  - ✓ Yes, in a file of its own, so that Visits.csv's pinned header stays.
  - No.
- **Q16. Flight time on a far place's card** ("flight at 1 g: 2 d 5 h"), amending D177's list.
  - ✓ Yes.
  - No.
- **Q17. Stage B.** Two questions wait for SB:
  - whether B opens on band N rather than the active Outpost's group;
  - whether a governed colony fades by its report's raw age (D93) or by how late its next report is.
  - ✓ Defer both to SB.
  - **Answered on 11 December 2026 (D249, D250):** B opens on band N; a governed colony fades by how late its report is.

#### Questions after PR 4

**Answered on 10 December 2026.** PRs 1 to 4 left these open, in ADR-050 to ADR-052 and in the captures put beside mockups 1 to 4. The owner chose the recommendation, marked ✓, on each (D226 to D232).

- **Q18. The nebula is heavier than the mockups'.** Its coverage was within the mockups' range; its clouds were 1.7× as bright and as saturated.
  - ✓ Tone it down to the mockups, and tighten the checklist to hold it there.
  - Keep it.
  - Judge on hardware first.
- **Q19. The stars look sparser and fainter.**
  - ✓ Compare at the same physical size first, and retune only if they still differ. They did: 1.7 stars per 100 mm² against mockup 1's 2.6, each half as bright seen at its 96 dpi, and on a lattice where the mockup's are scattered.
  - Raise the density now.
  - Keep them.
- **Q20. Tag bars.** ✓ Steel `accent`, as D223 has it, not the mockups' amber.
- **Q21. Contacts.** ✓ `warning`, with ships `accent` and traders `standing`, on both maps.
- **Q22. Marrow breaks M36 by 0.003.** ✓ Widen M37's band to 1.51. Or relax M36 to 0.26, or leave the exception.
- **Q23. One tag loses its room at full opacity in the desktop's sweep.** ✓ Fade a tag over about 0.2 s as it finds or loses room, amending M35 and M36. Or accept it for now.
- **Q24. A moon's tag fades with its weight through the fold, so for a moment it can show while the moon is counted in its primary.** ✓ Keep the fade. Or count the moon only once its tag has gone, or hide the tag at the fold.
- **Q25. Rings.** ✓ Keep their 0.42 peak and the cut that ignores depth, and judge both on hardware (AC-7, AC-8). Or lower them to 0.30, or cut a ring only behind a body.
- **Q26. A phone turned to landscape has no room for the card (ADR-050).** ✓ The card as a sheet up from the foot. Or the landscape layout, or not a supported shape.
- **Q27. The widest.** ✓ ADR-050's measured figures. Or never narrower than before.
- **Q28. The closest readout.** ✓ "20,000 km", and M48's example is corrected. Or a closer zoom, or a shorter bar.
- **Q29. The star's edge tag.** ✓ "VALEN · 8.59 AU". Or as built, with two spaces, or the mockup's "VALEN 8.6 AU".
- **Q30. Readings taken while building.** ✓ All four accepted:
  - M40's count follows M17;
  - a folded moon's fading disc takes a tap as its pip would;
  - the scale readout keeps one decimal;
  - "Live · not surveyed" assumes the seat is in the home group, until SB.
- **Q31. AC-3 and AC-11.** ✓ As measured: AC-3 on a star's brightness, AC-11 without the halo.

#### After the playtest of main

**Decided on 10 December 2026 (D236).** Playing main, the owner found that moons popped out of Hollin as the view zoomed in, and asked for a regular solar-system view. Of the ways offered, they chose to draw every moon at every zoom, where it is.

- **Drawn.** Every moon, at every zoom, where it is, at the size rule's size. No fold, no weight, no pips, no "· 3 moons".
- **What it costs.** Zoomed out, Cradle and Veil sit on Hollin's disc and cannot be told apart.
- **Picking.** A moon drawn inside its primary's 9 mm target means the primary to a tap. The primary's card lists it as a chip (M18), and the crumb names the system until no moon is inside that target (M49). Edge pointers skip a far moon inside its primary's target.
- **Tags.** A moon's tag is placed like any other. A tag that first finds its room fades in over D228's 0.2 s rather than appearing, and the fade is eased, so that at 60 Hz its first and last frames are under M36's 5%. A sphere fades to nothing rather than to a 1% cutoff, for the same reason.
- **No latch.** The huddle test has no hysteresis. A view held exactly where a moon enters its primary's target can switch the crumb and the chips from one frame to the next; nothing on the map itself changes.

## 3. The outpost's modules

**Decided (D97). There are ten kinds of module.** The conductor's first proposal, on the two goods of D45, is decided, and the owner added Defences, Dock and Habitat to it:

- **Command:** more build sites (D85), and later governors.
- **Mine:** materials.
- **Ice works:** propellant.
- **Depot:** the store's limit and its reserve.
- **Shipyard:** survey, freighter, settler and guard ships.
- **Array:** the reach of the sensors, and so how far the player sees live.
- **Lab:** research (D89).
- **Defences (now the Shield, D198):** dug-in strength for the base; today's dug-in point. They are the base's walls, levelled like a module but on no build site (D131). Level 1 needs only Command 1 and no research; the Dug-in defences research (now Hardened shield, D198) unlocks level 2 and up (D133).
- **Dock:** berths for ships, and the hub for convoys and traders. It limits how many ships a base supports.
- **Habitat:** staffing (D98).

Each module's levels and build times are provisional in 3.1, under D95's curve, and tuned on G0.

**Decided (D98). Habitat is a staffing cap, not a good.** Each level of Habitat staffs a number of modules. Population is never stockpiled, spent, shipped or lost in a raid, so D45's two goods stand.

**Set aside:** population as a third good that grows, is shipped and can be lost, which would amend D45; and dropping Habitat, so that Command alone limits growth.

**Build times** start in minutes and grow with level: D23's fast near, and D50's build queue. The curve is decided by D95: minutes at level 1, days at the top.

**The first new settlements** are on bodies light-seconds away, share the home pool (D21) and are opened by hand. A settlement further out becomes a region with a governor, seen as last reported (D81, D82). Where "further out" begins is decided by D90: another bound group, by charter.

### 3.1 Provisional levels, costs and times

**Provisional, for the owner's review; tuned on G0. None of this is a decision.** It answers Open item 1 well enough for SA.1 to start. Every figure is either chosen or measured:

- **Chosen** means picked by hand to fit a constraint named beside it. Each chosen figure is a guess until G0.
- **Measured** means printed by `Tools/OverhaulTuning/Model.py`, a deterministic model of the first 14 days, and reproducible with that command.

The tables live in `Tools/OverhaulTuning/Tables.py`. `Model.py --tables` prints them, and its README says how the model plays. Nothing here changes `Tuning.h` or the game.

**The scale is Arden's.** These units are the same as Arden's:

- A point of strength costs 20 materials and three days.
- A founding costs 40 materials and two days.
- The buy-off is 20.
- A sack takes half of what lies above the reserve.
- One dug-in point is Defences 1.

A raid, a sack and a guard therefore mean the same here as in Arden.

**The curve (D95), chosen.** Every build sits on one of eight steps. Each step is 2.6 times as long as the one before it, from 8 minutes at step 1 to four and a half days at step 8. Cost grows only 1.55 times a step, so the top levels are slow but not dear. A module's cost is the step's cost units times the module's share.

| Step | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| Build time | 8 min | 21 min | 54 min | 2 h 20 | 6 h 05 | 15 h 50 | 1 d 17 h | 4 d 11 h |
| Cost units | 1 | 1 | 1 | 1 | 1 | 2 | 3 | 5 |

**The modules (D97), chosen.** Costs are given as materials/propellant. Only Command, the Lab and the Shipyard cost propellant. That keeps propellant for ships and flight (D45), and the model starved without it (measured).

| Module | Max | Steps by level | Cost by level | What each level gives |
|---|---|---|---|---|
| Command | 5 | 4, 6, 7, 7, 8 | 3/0, 6/1, 9/2, 9/2, 15/2 | Sites on Cradle 6, 7, 8, 9, 10 (Veil has 2 fewer, and Command 4 at most). Staff 6, 7, 8, 9, 10. Queue slots 2, 3, 4, 4, 5. Crews building at once 1, 1, 2, 2, 2. Other modules may stand at most 3 levels above Command. Command 1 allows every kind of module except the Dock, which needs Command 2; Defences 1 needs only Command 1 (D133). |
| Mine | 8 | 1–8 | 2/0 at levels 1–5, then 3, 4, 8 | Materials a day 6, 8, 9, 10, 11, 12, 13, 14, by D214 for the whole game (D242); A's table read 12, 14, 16, 18 from level 5 |
| Ice works | 8 | 1–8 | as Mine | Propellant a day 2, 3, 3, 4, 4, 5, 6, 7 |
| Depot | 6 | 2–7 | 2/0 at levels 1–4, then 4, 6 | Store limit/reserve, materials: 80/40, 120/60, 170/85, 230/115, 300/150, 380/190. Propellant is about half. This adds to Command's own 150/30 and 60/15. |
| Habitat | 6 | 2–7 | 2/0 at levels 1–4, then 3, 4 | Staff housed beyond Command's 4, 8, 13, 19, 26, 34 |
| Lab | 3 | 1, 3, 6 | 2/0, 2/0, 4/1 | Lab 1 opens tier 1, Lab 2 tier 2, and Lab 3 tiers 3 and 4. Cradle only (D89). |
| Shipyard | 3 | 1, 4, 7 | 2/0, 2/0, 6/2 | Shipyard 1 builds the survey ship. Shipyard 2 builds the settler and the guard ship. Shipyard 3 builds the freighter (stage B). |
| Array | 4 | 1, 3, 5, 7 | 2/0 at levels 1–3, then 4/0 | Hard-burn, low-burn and coasting reach: 40 AU/0.3 AU/100,000 km; 40/1/200,000; 100/3/300,000; 100/10/400,000. Levels 3 and 4 need Deep array. Command's own sensor is 1 AU/0.1 AU/50,000 km, Pale Harbor's class. |
| Defences (now the Shield, D198) | 5 | 3–7 | 2/0 at levels 1–3, then 4, 6 | Dug-in points 1, 2, 3, 4, 5. Takes no site (D131). Level 1 needs only Command 1 and no research; levels 2 and up need Dug-in defences (now Hardened shield, D198) (D133). |
| Dock | 5 | 3–7 | 2/0 at levels 1–3, then 3, 4 | Berths beyond Command's 2: 2, 4, 6, 8, 10 |

**Staffing (D98), chosen.** A staffed module needs one staff at levels 1 and 2, two at levels 3 and 4, and so on. Command and Habitat need none.

**The queue, chosen.** One level of a module may be in the queue at a time. An urgent build goes ahead of what is waiting, but not ahead of what is already being built.

**Research (D108), chosen.** Costs are materials/propellant. There are 13 items; D108 says about 14.

| Branch | Tier 1 (Lab 1) | Tier 2 (Lab 2) | Tier 3 (Lab 3) | Tier 4 (Lab 3) |
|---|---|---|---|---|
| Reach | Settler ship | Freighter | Governor's charter | — |
| Sight | Deep array | Picket buoy | Survey drone | — |
| Drive | Low-thrust drive | Hard-burn drive | Running dark | — |
| Guard | Guard ship | Dug-in defences (now Hardened shield, D198) | Convoy escort | Relief standing order |

Each tier has one cost and one time, except the charter:

| Tier | Cost | Time |
|---|---|---|
| 1 | 3/2 | 12 h |
| 2 | 6/3 | 24 h |
| 3 and 4 | 10/5 | 60 h |
| The charter | 16/8 | 72 h |

The Lab researches one item at a time and queues two. A player rushing the charter needs 12 + 24 + 72 hours of Lab time. That is 4.5 days after the Lab stands, so the charter is ready on day 7 with room for one missed visit.

**Ships for stage A, chosen.**

| Ship | Shipyard | Research | Cost | Build | Strength | Thrust | Cradle→Veil |
|---|---|---|---|---|---|---|---|
| Survey ship | 1 | — | 4/1 | 20 min | 0 | 1 g | 3 h 33 |
| Settler | 2 | Settler ship | 40/10 | 6 h | 0 | 0.3 g | 6 h 29 |
| Guard ship | 2 | Guard ship | 30/0 | 12 h | 1 | 1 g | 3 h 33 |

- **The settler.** Its 40 materials and two-day founding are Arden's founding.
- **The guard ship.** It is one point of strength. It costs 30 materials and no propellant (D130), above Arden's 20 for a point, and builds in 12 hours rather than three days, because a first week cannot wait three days for its only guard. Both are guesses, and both depart from Arden.

**The layout (D107), chosen.** The layout was not fixed, so these distances are proposed:

| Leg | Distance | Flight time | Light time |
|---|---|---|---|
| Cradle–Veil | 400,000 km, Halla to Brask in Arden; with D195 the closest the two moons come, at the start, and 4.4 million km at opposition | 3 h 33 at 1 g, 11 h 13 at 0.1 g; with D195 3 h 29 to 12 h 04 at 1 g, 5 h 59 to 23 h 14 at 0.3 g, 9 h 11 to 1 d 21 h at 0.1 g over their 27-day cycle (measured) | 1.3 s; up to 14.7 s |
| Hollin–Marrow, where the survey ship goes on to | 0.6 AU | 2 d 5 h at 1 g, 7 d at 0.1 g | 5 min |
| The raider's base–Hollin | 0.5 AU, D27's raider | 2 d at 1 g | — |
| Tessaly | 34.8 AU, 4.8 light-hours, as the system-map mockup draws it | — | — |

Flight times are 2√(d/a) (MvpPlan 3.3).

Marrow and the raiders' base are distant moons of Hollin, a super-Jupiter of 8 Jupiter masses, on retrograde circles of 0.6 and 0.5 AU round it (D193). Marrow starts straight out from Valen, and the base along Hollin's orbit, ahead of it. Tessaly is on an orbit of its own round Valen, in line with Hollin at the start. Hollin is 8.6 AU from Valen. Over three weeks Hollin–Marrow stays 0.6 AU exactly, and every flight moves by minutes (2.17).

**The start (D94), chosen.** Command 1, Mine 1 and Ice works 1 on Cradle, with six sites. The stores hold 100 materials and 40 propellant, about two-thirds of Command's store of 150 and 60 (D128). Each settlement's industry uses 1 propellant a day.

**The scripted raids (D122), chosen.** Each raid launches 0.5 AU out, at 1 g. Command's own 1 AU hard-burn reach sees it at launch, so each gives two days of warning.

- **The raider scout** launches at 10:00 on day 3, with one point of strength (D134): Arden's smallest raid, and as strong as one guard ship. Points stay whole, as GameLogic holds them. One guard dug in at Cradle counts two, and so do Defences 2 alone (D135): either makes the scout refuse battle at 3:2 and go home. Against Defences 1 alone it fights: it is destroyed, the walls hold, and they lose their point and drop to Defences 0 (D136).
- **The first raid that can hurt** launches at 10:00 on day 9, with strength 2. One guard alone cannot beat it.

**Opportunities (D120), chosen.** One opportunity arrives about every 6 hours, which is about 4 a day. It comes day and night, starting from the end of the first session, and each arrival time is shifted by up to 90 minutes either way. A pinned generator with seed 120 draws both the times and the kinds, so every run sees the same stream. Each opportunity is decided in two taps, take or decline, and the model counts either as a decision. Costs and gains are materials/propellant.

| Kind | Share | Expires after | Cost | Gives |
|---|---|---|---|---|
| Survey find | 3 in 10 | 24 h | — | Knowledge: 2 hours off the research under way |
| Trader's offer, propellant | 2 in 10 | 14 h | 6/0 | 0/4 |
| Trader's offer, materials | 1 in 10 | 14 h | 0/4 | 6/0 |
| Derelict | 2 in 10 | 16 h | 0/1 | 5/0 |
| Body worth claiming | 2 in 10 | 24 h | 1/0 | Knowledge: a claimed body, kept for stage B |

- **The trader's ship.** The model swaps a trader's goods the moment the offer is taken. In the game a trader's ship calls at Cradle and the goods change hands when it docks, hours later (D125); the model's instant swap stands in for that.
- **The first arises inside the first session (D262).** It arises 7 minutes after the start, with no jitter, so that its card comes while the first builds run; the rest keep the slots above. The model still starts the stream at the end of the first session.
- **Every expiry outlasts a busy player's longest gap.** The shortest expiry is 14 hours, and the longest gap between a busy player's visits is 12 hours. So no pattern misses an opportunity (D121).
- **The gains are kept small.** Over the 14 days the stream's net gain is about 1 to 3.3 materials a day (14 to 46 over the fortnight), with a few units of propellant spent or gained (measured). That is against Mine output of 6 to 30 a day. The rate and gains were tried at one every 4 and 5 hours, and with dearer costs; those runs are in "what the model shows".
- **The greedy player's rule.** It takes an opportunity when it can pay for it above the reserve and the opportunity does it some good. A survey find counts only while research is under way. A trade counts only when the good given is the fuller of the two, against its limit.

**Upkeep (D45): not in stage A, recommended.**

- D45 already keeps upkeep out of the first playable: a fortnight cannot show a drain.
- The model was run with and without upkeep, at 0.2 propellant a day for each point of strength. The difference was 0.2 propellant a day and no module levels in any of the six runs (measured), because stage A has a single point of strength.
- Upkeep would be a rule to explain that has no visible effect, so it waits for stage B's fleets.

#### What the model shows

The model plays six runs: three visit patterns (keen, normal and busy) and two research orders (rushed and balanced). The runs include D120's opportunities and D122's answer in person. All figures below are measured, except where marked, from the start of D128 (100 materials and 40 propellant), with D129's answer, D130's guard at 30 materials, Defences on no site (D131) Defences 1 at Command 1 without research (D133), the scout at one point under GameLogic's fight (D134), the walls defending alone (D135), and a fight at the walls costing Defences levels (D136). **The day-3 scout and the week-2 raid are still held in every run. The scout now costs four runs of six their one Defences level, rebuilt 12 to 22 hours later. The week-2 raid costs each rushed run one Defences level and a balanced run nothing: real harm, but small, at 2 materials and a few hours of building, with no siege and no stores lost. The rushed charter still lands on day 8.** These are reported, not tuned (D132).

| Check | Result |
|---|---|
| D50's first session, from 19:00 | Holds. The session takes 11 decisions and about 32 taps, and ends with the standing answer set and Defences 1 ordered. It leaves something due within hours (Shipyard 2 at 22:05, Defences 1 at 22:59, the survey ship at Veil at 23:00), something due tomorrow (the settler ship researched at 07:16, the guard ship at 19:16) and something due next week (the survey ship at Marrow on day 8). |
| The day-3 scout: warning | Holds. It is seen at 10:04 on day 3 and arrives at 10:31 on day 5, which is 2 days of warning. The first visit after the sighting comes 1 d 14 h (busy) to 1 d 22 h (keen and normal) before it arrives. |
| The day-3 scout: the answer holds (D122) | **Holds in all six runs, on the walls alone (D135), at the cost of Defences 1 in four (D136).** No guard stands when it arrives; Defences 1 stands in all six. In normal and busy balanced, which had Dug-in defences, Defences 2 stood (finished at 14:50 and 22:20 on day 4) and the scout refused battle and went home: nothing lost. In the three rushed runs and keen balanced one dug-in point met it: the scout fought and was destroyed, the walls held, and they lost their point, from Defences 1 to 0. Defences 1 stood again at 22:54 on day 5 (keen, 12 h 23 after the fight) or 08:54 on day 6 (normal and busy, 22 h 23 after), at 2 materials and 54 minutes of building. Defences 1 had first finished at 22:59 on day 1 (keen and normal balanced), at 21:48 on day 2 (busy balanced), or between 07:33 on day 3 and 08:54 on day 4 (rushed). At the first visit after the sighting the guard, at 30 materials, could be paid for in no run (2 to 15 spendable). |
| The answer's cost | The scout's answer is 1 decision and 2 taps; it canceled nothing in any run, because the guard could not be funded even by canceling every build that may go, and Defences 1 already stood or waited only on staff. The week-2 answer canceled nothing in any run. Over the fortnight, D136 adds 0 to 2 decisions and 0 to 7 taps to a run (rushed 133, 131 and 125 decisions against 132, 129 and 125 under D135; balanced 129, 128 and 120 against 127, 128 and 120; keen, normal, busy): the rebuilt levels. |
| The week-2 raid | **Held in every run: no siege, nothing plundered. It separates rushed from balanced by one Defences level (D136), except in normal balanced since D195 (below).** It has strength 2, launches on day 9 and arrives on day 11, with 2 days of warning. The scout's lost level was rebuilt before it in every run. Keen and busy balanced turn it away and lose nothing: a guard and 4 dug-in points in keen balanced, the walls alone with 4 in busy balanced. *Since D195, measured:* normal balanced, whose Veil is founded about 2 hours later with the moons on their orbits, has built Defences 2, not 4, by then; it meets the raid with a guard and 2 dug-in points, and the raider loses a point and falls back while the run loses its guard. The owner accepted this as measured, with no retune (8 December 2026); G0's debrief asks about it (`MvpPlan.md` section 15, question 16). Every rushed run meets it with the walls alone: 3, 2 and 3 dug-in points (keen, normal, busy). The raider fights, loses a point and falls back, and the walls lose one: Defences 3 to 2 (keen, busy) or 2 to 1 (normal). They stood at their old level again at 11:50 on day 11 (busy, 1 h 19 after: the next level was already under way), 12:25 on day 12 (normal, 1 d 2 h) and 15:35 on day 12 (keen, 1 d 5 h). The level lost costs 2 materials and 2 h 20 (Defences 2) or 6 h 05 (Defences 3) to rebuild. There is no siege and nothing is plundered: the stores at arrival hold 34 to 51 materials. Over the fortnight the rushed runs spend 4 to 6 materials more on Defences than under D135 (36, 36 and 32 against 32, 32 and 26). A guard is first ordered between 22:00 on day 10 and 08:00 on day 11; busy rushed orders none by day 15. |
| The charter rushed, by the end of week 1 | **Not by the end of week 1, but not after day 8 (D132):** 00:00 to 02:00 on day 8 (normal, keen, busy), the same as under D135. Under D128 alone it was 06:30 on day 9 to 14:00 on day 10. |
| The charter in normal play, in week 2 | Holds: 18:30 on day 10 to 14:00 on day 11. Veil is founded on the night of day 4. |
| Normal pattern: zero-decision visits, at most about 1 in 5 (D120) | Holds. Week 1 has 1 and 2 of 25 visits with no decision (rushed, then balanced). Week 2 has 3 and 3 of 31. Before the stream, week 2 had 13 to 17 of 31. |
| Normal pattern: 1 to 3 decisions a visit | Not always. The mean is 2.1 to 2.4 in week 1 and 2.0 to 2.1 in week 2. In week 1, 4 or 5 of 25 visits have more than 3 decisions, with at most 7. |
| Any visit under about 10 minutes | Holds. The longest normal visit is about 5.0 minutes and 7 decisions. The longest busy visit is about 6.7 minutes and 10 decisions. |
| The night covered | Less often. Each run falls short of 8 hours on five to ten nights, and on several of them, from day 3 to day 11, the queue is empty at the day's last visit. |
| Week-2 zero-decision visits | Keen: 16 and 17 of 54. Normal: 3 and 3 of 31. Busy: 0 and 0 of 15. (Rushed, then balanced.) |
| Opportunities missed | None, in any pattern. A busy player sees an opportunity 5 h 09 after it arrives on average, and at most 11 h 43, against an expiry of at least 14 hours. Every pattern takes 39 to 42 of the 56 and declines the rest; the 1 to 3 still open at the end are not missed. |
| Keen ahead of busy by day 14 (D121) | Holds, narrowly. Keen has 6% (rushed) and 11% (balanced) more module levels, and the same research. Keen has 29% (rushed) and 53% (balanced) more building finished, measured in minutes of builds. At day 14 the module levels are 54, 52 and 51 rushed (55, 52 and 51 under D135) and 51, 52 and 46 balanced (48, 52 and 46), keen, normal, busy. Keen balanced gains three levels under D136 because the rebuild shifts its later builds and orders, not because a fight pays; it still ends one level short of normal balanced, with its builder idle 17 d 14 h of crew time. |
| Without upkeep | The scout, the raid, the levels lost and the charter come out the same in all six runs, and so do the module levels at day 14. |

**Taps and minutes are a guess (chosen).**

- 3 taps for a build, research, ship or standing answer.
- 2 taps for sending a ship, answering a threat, or taking or declining an opportunity.
- 1 more tap to switch to Veil.
- A visit is 60 s of reading, 30 s a decision, and 1.5 s a tap.

**The rate was chosen by trying others.** One opportunity every 4 or 5 hours, with a survey find costing 1 propellant and a claim costing 3 materials, did these things:

- It brought the normal pattern's zero-decision visits to 0 or 1 a week, but left busy visits with up to 12 decisions.
- It drained goods: the net was about −10 to −20 materials and −15 to −27 propellant over the fortnight.
- That drain put keen 9% to 11% ahead of busy on module levels, which breaks D121.

The cheaper mix at one every 6 hours is the rate that meets both D120's target and D121's.

#### What does not hold, and the guesses

- **The walls carry the defence, and the guard comes late.** At 30 materials the stores never hold a guard's price above the reserve in time, so the scout meets Defences alone in all six runs and the week-2 raid in four. The walls hold every time.
- **The week-2 raid hurts a rushed player, but only a little (D136).** It costs one Defences level, worth 2 materials and at most about 6 hours of a crew, back within 1 h 19 to 1 d 5 h; there is no siege and no plunder, and a rushed run's module levels at day 14 move by at most one. It is accepted for stage A (D137); how hard a raid hurts is retuned with scale in B (D123).
- **How the model plays D136 where the rules are silent (a guess):** the die is not thrown, as before; and a Defences build under way when the walls lose a level carries on and raises them one level from where they now stand (normal and busy rushed, at the week-2 raid).
- **How the game plays it (ADR-032):** a Defences build under way when the walls lose a level is canceled with D126's refund, so the queue's next build is always the next level of what stands. The model's figures for that case, normal and busy rushed at the week-2 raid, are off by that level's rebuild time.
- **The rushed charter lands on day 8, not in week 1.** It is no later than day 8, so D132 does not retune research costs.
- **Busy visits are long.** A busy player meets 3.8 to 4.5 decisions a visit on average, and up to 10. That is still under 10 minutes, but more than 3 decisions a visit. It is the price of a stream that outlasts the busy player's gaps (D121).
- **Keen visits are still often empty.** In week 2, 16 and 17 of 54 keen visits have no decision (rushed, balanced). That is accepted by D121: extra visits are for pleasure.
- **Materials are nearly three times Arden's.** The rate is 26 to 28 a day by day 14, against Arden Home's 10. It is not retuned now (D123).
- **The reserve is short of D45's week in week 1.**
  - Command's store holds 25 days of starting output.
  - Its reserve of 30 is only 5 days at 6 a day, and 3 days once Mine 4 stands.
  - The model builds a Depot only when the store is nearly full.
  - With Depot 6 on both moons, the reserve is about 13 days of day-14 output.
- **The guesses** (every chosen figure is a guess; these are the ones the results lean on):
  - the curve's two ratios;
  - Mine and Ice works output;
  - the 12-hour, 30-material guard ship (D130);
  - Command's crews and queue slots;
  - the three-above-Command level rule;
  - the research times;
  - the opportunities' rate, mix, expiries, costs and gains;
  - the scout's one point (D134) and the week-2 raid's two points;
  - the taps per decision and seconds per visit;
  - the layout's distances;
  - the greedy player itself, which takes every opportunity it can use and does not plan ahead.

#### Stage B's figures and what the model shows (SB.1)

**Set by the owner on 9 December 2026 on this run (D212 to D217); the rest provisional. Nothing here changes `Tuning.h` or the game.** `Model.py --stage b` plays A's six runs on to the end of day 28 (D212) with B's rules, from `Tools/OverhaulTuning/StageB.py`; stage A's output is unchanged. Its README says how the colony, the governor and the player are played, and which rules are guesses. Every figure below is measured by that command unless it is marked chosen or set.

**Set by the owner:**

| Decision | Value | On what SB.1 measured |
|---|---|---|
| D212: B's span | to the end of day 28; weeks 2 and 3 judged by D141, week 4 measured and not judged; G1B's colony founded by day 28 | Run to day 21, the founding fell between day 19 and day 21 in four runs of six and not at all in two, so the colony was governed for at most 2 days. To day 28, all six found by 09:03 on day 23. |
| D213: B's raid on the colony (D150) | strength 1, launched at 10:00 on day 24 from the raiders' base, landing at 22:38 on day 26 | Strength 1 is the only one that meets D150 as written: against nothing, siege and sack; against Defences 1 or one guard, it holds. At strength 2 a guard alone is besieged. Launched on day 24 it meets a colony at least 3 days old in every run. |
| D214: the Mine curve (D153) | flatter: 6, 8, 9, 10, 11, 12, 13, 14 materials a day for Mine 1 to 8, from B's build | A's curve gave 28 and 32 a day at home by day 28 (rushed, balanced); this gives 24 and 26; the flat option 18 and 20. Arden Home's is 10. |
| D215: a flight between groups for a hull of no strength | charged as one point: strength × delta-v ÷ 910,000 m/s, 1.1 propellant a freighter or settler to Marrow at 0.3 g, 2.1 a guard at 1 g | The game's rule (`PropellantChargeTenths`) charges a ship of no strength nothing, which D45's "no journey is free" contradicts. SB.4 builds it. |
| D216: what the supply rule keeps (D148) | days of the region's own output of each good, never under the store's reserve | A colony that uses no materials would keep none of them by its use. |
| D217: where an empty freighter waits | it returns to the region it was sent from | — |

**Chosen (each a guess):**

| Figure | Value | Why |
|---|---|---|
| Freighter | Shipyard 3 and Freighter; 20/5, 8 h; 30 units of cargo at 0.3 g | Cargo and thrust are Arden's convoy's (`CONVOY_LOAD_UNITS`, `FREIGHTER_THRUST_MILLI_G`). Cheaper than a guard ship, since it fights nothing. 4 d 1 h to Marrow. |
| The colony's start (D146) | Command 1; a cargo of 40/16 from home, paid when the settler is sent | It must clear the colony's reserve of 30/15, or the governor can build nothing: 30/16 never builds a Mine in the rushed run (measured). 40/16 founds earlier than 40/20 or 50/25, because the founding waits on propellant (below). |
| The plan | grow; project Mine 3; keep 2 days, send the rest home; the governor looks every hour | — |
| The home's rule | keep 4 days, send the rest to the colony, set once a colony and a freighter exist | — |

**What the model shows, with the owner's settings:**

| Check | Result |
|---|---|
| The founding at Marrow (D144) | **Between 23:03 on day 19 and 09:03 on day 23 in every run**, not D144's worked "around day 14 rushed, day 17 normally", which assumed the settler leaves at the charter. It leaves 2 d 8 h to 9 d 8 h after it, waiting on propellant: the settler costs 10 and its send 17.1, and home holds 1 to 15 above its reserve through week 2 (normal pattern). The rushed charter, on day 8, founds no earlier than the balanced one, on day 11: at the charter its home has Ice works 2 and 1 against 4 and 3, and makes 3 propellant a day against 5. The flight and founding are then 6 d 1 h. |
| How long the colony is governed inside B | 5 d 15 h (normal rushed) to 9 d 1 h (keen balanced), to the end of day 28. By day 28 a colony has 17 to 23 module levels and makes 10 to 12 materials and 4 to 5 propellant a day. |
| Convoys (SB.4) | **One lands inside B, in one run of six** (keen balanced, home to Marrow, landing at 19:54 on day 28). The freighter is built between 06:00 on day 16 and 16:00 on day 19, and a flight is 4 d 1 h. Home never fills a store after day 8, so the home's rule ships almost nothing; the colony's governor spends what lies above the keep as it comes, so the colony ships nothing. Convoys are built in B and barely played in it. |
| The governor's requests (D114) | 7 to 9 a run: project changes, a refused second founding, and reinforcements, asked in every run. A guard lands before the raid in the four keen and normal runs; in the two busy runs, whose visits are 12 hours apart, after it. |
| B's raid on the colony (D150, D213) | **Every colony holds.** Five refuse battle, against Defences 1 to 4 with a guard or without; busy rushed's holds on Defences 1 and loses it. The governor digs in by itself: it asks for Defences as its project on sighting the raid, and Defences levels cost 2 materials. At strength 2 the normal colonies still hold, the balanced one losing its guard; strength 3 besieges the normal balanced colony. So a played colony is never sacked: the sack D150 describes is what happens to one neither dug in nor reinforced, which the governor does not leave it. A sack would take little, about 0.6 materials and 1.3 propellant (measured with an early launch, which lands before some foundings), since a colony's stores sit near its reserve; its harm is the week without output. |
| What the colony costs at home | **The player's saving rule, strict in the model, freezes home from the charter to the send.** Home's module levels on day 14 are 23 (rushed) and 31 (balanced) on the normal pattern, against A's 52 and 52, and 55 and 63 on day 28. Busy rushed, building the settler ahead from day 5, has no walls left for the week-2 raid and is besieged on day 11. A real player would spread its spending; the figures are an upper bound on the cost. |
| Empty visits, D141's measure and D158's ceiling of 1 in 5 | **Within it.** Normal: weeks 2, 3 and 4, 3, 2 and 2 of 28 (rushed) and 5, 1 and 2 of 28 (balanced). Keen: 15 to 20 of 49 (D121 accepts these). Busy: none. |
| Decisions a visit, and the longest (D10) | Normal weeks 3 and 4: a mean of 1.5 to 2.1, at most 7. The longest visit of any run is about 5.6 minutes, 8 decisions (busy rushed, week 3): under 10. |
| Upkeep (D161) | Changes no check; only the keen balanced convoy's load moves, by a unit. D161 stands: upkeep stays out of B. |
| Tessaly beside it (D144) | The same settler, sent when the first Marrow send was, founds on day 47. Past B, as D144 said. |
| D154 as it stood, for comparison | Run to day 21 with the raid launched on day 19, normal rushed and busy balanced found nothing by day 21, and no colony is governed for more than 2 days. |

**What stays open.** The sack D150 describes does not happen to a played colony, since its governor digs in by itself; G1B shows whether players see the raid as a threat or a formality, and its logs are read for who was away between day 24 and day 26 (D267). Until G1B closes the raid stands as D150 and D213 have it. A governor that takes a request for Defences left unanswered for twelve hours is placed after G1B (D267). And B builds convoys that one run of six lands: whether the freighter, its research and the supply rules earn their place in B, rather than after it, is worth reading off G1B's logs.

## 4. Open

1. **Levels, costs and times: tuned on G0.** Provisional tables, and a model's check of them, are in 3.1. What stays open is their tuning on G0, and the findings 3.1 lists as not holding. Scale against Arden is retuned in B (D123) by lowering the Mine curve's upper levels (D153), and how hard a raid hurts by B's raid on the colony (D150, after D136 and D137); both were set on SB.1's run (D213, D214).
2. **Art direction under procedural drawing.** Decided after G0, in a pass between G0 and B, with mockups for the owner (D173).
3. **The new tutorial,** redesigned for the new interaction (D87). Parked until after G0; it comes next if SA.7's hints do not carry newcomers through the first session (D174).
4. **B's gate. Settled by D141:** returns on at least 5 of 7 days through weeks 2 and 3, and a governed colony founded by each player, by day 28 (D212); what sends B back for change is D158.
5. **Closed by D171:** whether standing orders lead stays tradable, as D80 left it.
6. **The week-2 risk.** Once Hollin's moons are settled, the game must not become waiting for timers. This is why the governor's charter can be researched by the end of week 1 (D96), and what fills a quiet visit is now partly answered: governors' requests (D114), research picks, base builds, and the stream of opportunities (D120), which brings the model's empty normal visits in week 2 down to about 1 in 10 (3.1). Whether that is enough is open until it is played; G1B plays it, through week 3 (D141).
7. **The owner's open readings. Answered by D168 to D174** (2.14). Points the building of stage A could not settle were listed in `MvpPlan.md`'s section "Paused"; none is open now.
8. **Closed by D188:** G0's debrief questions, which the owner set on 8 December 2026 (`MvpPlan.md` section 15).
