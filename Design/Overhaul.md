# Vector:Zero — The Overhaul: outpost first, visual 4X

The design of the overhaul of how the player plays Vector:Zero, as far as it has been decided. `GameDesign.md` says what the game is, and its decision log carries every decision recorded here (D78 to D119); `Interface.md` says how today's screens look and read; `MvpPlan.md` says the order the build is made in. This document says what the overhaul changes.

**How to read it.** As `GameDesign.md` is read. Every statement is in one of three states, and the document keeps them apart:

- **Decided** — the owner has decided it.
- **Open** — not decided yet. A proposal that is waiting for an answer is open, and is marked **Proposed, not decided**.
- **Set aside** — considered and not chosen.

Where the owner gave a reason, it is written as **Why.** Where the owner chose without giving one, none is written; where the option chosen was the one recommended to the owner, the reason it was recommended is given as such, and it is not the owner's.

**Status.** The owner started the design session on 7 December 2026 and answered its questions the same day (D78 to D119). Most of the overhaul is still open (section 4). Until it lands, today's build, its screens (`Interface.md`) and the Arden scenario stand as they are, and the work in flight on them is on hold (D87).

**Mockups.** Static mockups of the overhaul are in `Design/Mockups/Overhaul/`. They set the direction (D104), and they are illustrative and not a specification, as D49 said of the console mockup: where they differ from this document, this document is right.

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

Research costs Lab time and goods, and a higher level of the Lab opens a branch's later items. The charter is third in Reach, so a player who rushes it reaches it by the end of week 1 (D96), at the price of Sight and Guard. The Lab's levels, and each item's cost and time, stay open under D95's curve.

**Set aside:** one list in a fixed order, which gives no choice of order; and five or six smaller branches.

**Decided (D109). Research ends.** Once the tree is done, the Lab's work is over, and it can be torn down to free its site. By then the decisions have moved up a level, to regions, propellant and campaigns (D51's rule of scale).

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

**Decided (D100). Tapping a body on the system map zooms into its planet screen.** The planet screen is D85's base view for that body. Back zooms out.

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

**Set aside:** starting with a Lab already built, four of six sites; and slow research at Command before a Lab.

**Proposed, not decided: the first session, step by step.** On D94's outpost at Cradle, against D50's contract:

- At the start, queue Mine 2 (5 minutes) and Shipyard 1 (20 minutes).
- Build a survey ship (40 minutes) and send it to Veil, the near moon, due in about 3 hours: the thing due within hours.
- Build Array 1, which shows the first old light: a drive plume stamped hours old.
- Build a Lab on a free site (D106) and research the settler ship, due tomorrow.
- Set a standing answer for unknown ships, and see "next news" on the rail (D92).
- On day 3, a raider scout is sighted two days out.

The times are illustrative, and are to be retuned to D95's curve.

### 2.6 The mockups and the working names

**Decided (D104). The mockups set the direction.** The look and the structure of the mockups in `Design/Mockups/Overhaul/` are the direction: the base with its sites around the body, the site sheet, the tilted system map with the bright, live home group against greyed far places, the far colony's planet screen with the governor's plan, and the rail. They remain illustrative and not a specification: D49's rule stands, and where they differ from the documents, the documents are right. Their figures, costs, queue slots, Habitat caps and the controls of the governor's plan are placeholders, not decisions.

**Decided (D107). Working names.** The star is Valen. The home group is Hollin, a gas giant, with Cradle as the moon the run starts on and Veil as the near moon. The far group is Tessaly, with the colony Tessaly Reach. Marrow is an unclaimed group. They are working names, used in the design from now on, and can change later. Arden's names are unchanged: Arden stays the test scenario (D86).

### 2.7 Today's build, and the work in flight

**Decided (D86). Arden in month 3 stays, as a test scenario.** The new game starts at an outpost. The Arden month-3 scenario remains, for testing the rules (G1's sweeps) and as a reference for what an empire grows into. It changes where a new run begins, which D31 set at month 3 for the MVP.

**Decided (D87). The work in flight on today's screens is on hold.** The tutorial build (MvpPlan S4.20, `Tutorial.md`) and G1's play half stay on hold. Nothing new is built on today's screens until the new interaction is decided, and the tutorial is then redesigned for it. G1's sweeps go on, on the Arden scenario (D86).

### 2.8 The first playable

**Decided (D115). Two stages, A then B, each with its own gate.**

- **A, "the first week".** Played in real time for 7 days. In: the home group only (Cradle and Veil, D107); the modules a first week needs; the build queue; the Lab and the first items of research; a survey ship, and a settler founding on Veil; the rail; and a scripted raider scout on day 3, with at least a day of warning (D50). Out: governors and far colonies.
- **B, "through the charter".** A, plus the charter, one far colony with a governor (D110 to D114), freighters and convoys between groups, and the system map with its faded far places. Played for 2 to 3 weeks; it tests the week-2 risk. B's gate is open (section 4).

**What it costs.** A good first week says nothing about week 3, so A answers only whether people come back.

**Set aside:** going straight to B as one stage, with one gate and later first feedback; and A alone, planning B after A's results.

**Decided (D116). Gate G0, "the first week", for A.**

- **Pass:** each player returns on at least 5 of the 7 days without being asked, and the visits a day hold steady from the first three days to the last three. And a newcomer finishes the first session, D50's three things in flight and one standing answer, with only the hints in the game.
- **Change course:** if the median visit is longer than 10 minutes by day 4, the build queue and the rail are revisited before B. Visit length is measured, but it is not a pass criterion.

**Set aside:** visit length as a pass criterion; and "every visit ends with something in motion and a next-news time" as a criterion, which the owner did not choose.

**Decided (D117). The list screens are retired when A's screens replace them.** What goes: the Briefing, the order composer, the regions, what's coming, the drill, and the capture of the native dashboard. They stay until A's base view and rail are playable, and then go in one change, with the application smoke test in CI moved onto the new screens. Arden's G1 sweeps run headless and are unaffected (D86).

**Set aside:** retiring them now, which leaves no playable build until A lands; and keeping them for players as a list mode.

**Decided (D118). A teaches through the chamberlain's hints on the rail.** D67's chamberlain gives short first-encounter hints as cards on the rail: the first build, the first research, the first old light, the first threat. The real tutorial reuses them later.

**Set aside:** no teaching, with testers told in person; and designing the tutorial first.

**Decided (D119). G0 is played by the owner and at least one newcomer** who has not read the design. "Finishes the first session with only the hints" is judged on the newcomer.

**Set aside:** two or more newcomers; and the owner alone.

The proposed tasks for A are in `MvpPlan.md` 2.1.

## 3. The outpost's modules

**Decided (D97). There are ten kinds of module.** The conductor's first proposal, on the two goods of D45, is decided, and the owner added Defences, Dock and Habitat to it:

- **Command:** more build sites (D85), and later governors.
- **Mine:** materials.
- **Ice works:** propellant.
- **Depot:** the store's limit and its reserve.
- **Shipyard:** survey, freighter, settler and guard ships.
- **Array:** the reach of the sensors, and so how far the player sees live.
- **Lab:** research (D89).
- **Defences:** dug-in strength for the base; today's dug-in point.
- **Dock:** berths for ships, and the hub for convoys and traders. It limits how many ships a base supports.
- **Habitat:** staffing (D98).

Each module's levels and build times stay open, under D95's curve.

**Decided (D98). Habitat is a staffing cap, not a good.** Each level of Habitat staffs a number of modules. Population is never stockpiled, spent, shipped or lost in a raid, so D45's two goods stand.

**Set aside:** population as a third good that grows, is shipped and can be lost, which would amend D45; and dropping Habitat, so that Command alone limits growth.

**Build times** start in minutes and grow with level: D23's fast near, and D50's build queue. The curve is decided by D95: minutes at level 1, days at the top.

**The first new settlements** are on bodies light-seconds away, share the home pool (D21) and are opened by hand. A settlement further out becomes a region with a governor, seen as last reported (D81, D82). Where "further out" begins is decided by D90: another bound group, by charter.

## 4. Open

1. **Levels, costs and times,** under D95's curve: each module's levels and build times, the Lab's levels, and each research item's cost and time. The kinds of module (D97) and the research tree (D108) are decided.
2. **Art direction under procedural drawing.**
3. **The new tutorial,** redesigned for the new interaction (D87).
4. **B's gate.** What counts as a pass for stage B, which is played for 2 to 3 weeks and tests the week-2 risk (D115).
5. **Whether standing orders lead** stays open for trade (D80).
6. **The week-2 risk.** Once Hollin's moons are settled, the game must not become waiting for timers. This is why the governor's charter can be researched by the end of week 1 (D96), and what fills a quiet visit is now partly answered: governors' requests (D114), research picks and base builds. Whether that is enough is open until it is played.
