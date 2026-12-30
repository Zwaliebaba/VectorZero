# Vector:Zero: Stage A

**Status.** Sections 1, 2.1 to 2.11, 2.14 and 2.16 of `Overhaul.md`, moved here whole on 18 December 2026 and kept under their numbers (D335), so that a section of `Overhaul.md` cited in the log, an ADR or a review and the same number here name the same text. `Overhaul.md` is archived as [Archive/Overhaul.md](../Archive/Overhaul.md), with a table of where each of its sections went, and no rule is read there. Where this text cites a section on another page, it names the page.

**How to read it.** Every statement is in one of the states of `Design/README.md` section 3. Where the owner gave a reason, it is written as **Why.** Where the owner chose without giving one, none is written; where the option chosen was the one recommended to the owner, the reason it was recommended is given as such, and it is not the owner's.

**History: paused, 7 December 2026.** The owner paused development with stage A short of its gate G0; `MvpPlan.md`'s section "Paused" is the record of where the tree stood. The owner's readings it listed are answered by D168, D169, D170, D171, D172, D173 and D174 (2.14). Stage A is on main, and `Plan.md` says what comes next.

**Mockups.** Static mockups of the overhaul were in [Design/Mockups/Overhaul/](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/Overhaul/); they were superseded by D200, D201 and the UI review, and removed on 10 December 2026 (in git at `78e941f`, see [Design/Mockups/README.md](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/README.md)). They set the direction (D104), and they are illustrative and not a specification, as D49 said of the console mockup: where they differ from the overhaul's pages, the pages are right.

## 1. What the overhaul is, and why

The owner asked on 7 December 2026 to move the game from today's mainly text- and list-driven screens to a more visual interaction on a traditional 4X setup, in which the player starts with a small outpost that grows over time.

Before the overhaul, the build started in month 3 with the empire already built (D31), and was read on lists and two written clocks (D49). The game the design describes begins as one small outpost (section 1 of `GameDesign.md`), whose first session D23 and D50 decided, and which the MVP had not built. The overhaul builds that start, and redesigns the interaction around it.

## 2. The decisions

### 2.1 Scope and reference

**Decided (D78). The overhaul covers both the start and the interaction.** The run begins as one small outpost and grows, as D23 and D50 already decided and as the MVP skipped by starting at Arden in month 3 (D31). The interaction is redesigned around that start. The outpost-first early game, building, surveying, founding settlements and a growing economy, is designed together with the visual interaction, not after it.

**Set aside:** an overhaul of the interface alone, on today's month-3 start; and the interface first, with the outpost later.

**Decided (D79). The visual interaction follows two traditional 4X references together.** A galaxy or system map with a screen per planet or colony, in the manner of Master of Orion and Stellaris; and a base builder with build queues and upgrade timers, in the manner of mobile 4X games.

**Set aside:** a free-layout outpost in the manner of a city builder.

**Decided (D99). The universe stays one star system.** The strategic view is the system map, D59's tilted map, and the bound groups play the part a 4X galaxy gives to stars. D79's "galaxy or system map" is read this way.

**Set aside:** a small cluster of star systems, which would need a compressed clock or another fiction for crossing between them, and would reopen 3.1 of `GameDesign.md`.

### 2.2 What is kept

**Decided (D80). Short visits are the one commitment held as hard.** A visit takes 5 to 10 minutes at any empire size, and nothing urgent happens at night (D10, and the fourth test of D33). *Amended on 20 December 2026: a visit is about 15 minutes, twice a day (D376), and an untended home station makes less (D375), which trades against the fourth test where this held it as hard. The night stays held: the shortest run is half a day (D378; `Game/Station-Work.md`, section 1).* The owner was offered three other commitments to hold as hard, that every fact carries its age, that standing orders lead and that the game is touch-first, and left all three open for trade. The owner then decided two of them: the age of a fact, drawn instead of written (D81), and touch-first (D83). Whether standing orders lead stays open for trade.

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

**Decided (D84). Progression is module levels plus a small research list.** A short list of about 10 to 20 items unlocks modules, ship types and better thrust, with one research queue beside the build queue. Its contents are D108's, below; its levels, costs and times are provisional (`Outpost-Modules.md` 3.1).

**Set aside:** module levels only, which was the recommendation, for the cost of content and the length of a visit; and a full branching tree.

**Decided (D88). Every item of research is an unlock.** Each item unlocks something the player then decides with: a kind of module, a type of ship, an option of thrust, a governor's charter. No item adds a percentage, such as "+10% output".

**Recommended because** of the fifth test of D33: a percentage adds balancing and changes no decision.

**Set aside:** mostly unlocks, plus a few upgrades that can be explained; and a mixed classic tree.

**Decided (D89). Research happens at home, in a lab module.** It runs live at the home base, and its queue is set by hand there. It adds a Lab to the modules (`Outpost-Modules.md` section 3).

**Set aside:** labs in every colony adding up, with far output arriving at light speed; and research bought with delivered goods.

**Decided (D108). The research tree has four short branches, about 14 unlocks, and the player chooses the order.**

- **Reach:** Settler ship, then Freighter, then Governor's charter. It decides where to found a settlement, what to ship between groups, and when to step outside the home group.
- **Sight:** Deep array, then Picket buoy, then Survey drone. It decides how far out the player sees live, where to put sensor cover, and what to look at.
- **Drive:** Low-thrust drive, then Hard-burn drive, then Running dark. It decides fast and expensive against slow and cheap (D22), and whether to be seen.
- **Guard:** Guard ship, then Dug-in defences, then Convoy escort, then the Relief standing order. It decides what to defend, and with what.

Research costs Lab time and goods, and a higher level of the Lab opens a branch's later items. The Lab lists an item only once its rule exists, so the seven items without one are hidden from the build G0 is played on, and each returns to the Lab with its rule (D266). Low-thrust drive and Hard-burn drive returned with D425, Picket buoy and Survey drone with D432, and Convoy escort and the Relief standing order with D433, and Running dark with D434, so the Lab lists all thirteen. The charter is third in Reach, so a player who rushes it reaches it in the first hours of day 8 (D96, measured), at the price of Sight and Guard. The Lab's levels, and each item's cost and time, are provisional in `Outpost-Modules.md` 3.1 and tuned on G0.

**Decided (D425). A drive opens a thrust.** Every ship can be sent at its own thrust: 1 g, or 0.3 g for a settler and a freighter. Low-thrust drive opens every thrust below a ship's own, 0.3 g and 0.1 g; Hard-burn drive opens 1 g for the ships built for 0.3 g. 1 g stays the most any ship does (D22). The choice is the same three thrusts on the send sheet and the strike sheet. Before a drive is researched neither sheet shows a choice, and a slower strike is refused as a slower ship is.

**Why.** D22 makes each journey a choice between fast and expensive or slow and cheap, and D108 makes that choice what the Drive branch sells. This is the leader's reading of Q-19, in the order of features the owner approved on 22 December 2026.

**Set aside:** a free "land by" control, which gives the branch away; a thrust above 1 g, against D22; and showing the locked thrusts, which adds a row that does nothing.

**Decided (D432). Sight sells a watch and a second count.** Both are ships the Shipyard builds once their item is researched, and each is sent on the survey ship's errand to a body outside the home group, where it finds what a survey ship finds. Their figures are in `Outpost-Modules.md` 3.1.

- **A picket buoy** flies slowly, at 0.3 g. It surveys where it lands and watches there for 14 days. It looks once an hour and reports only when what it sees has changed. While it watches it holds no berth, and raiders do not find it. After its days it is spent.
- **A survey drone** flies at 1 g, counts once, sends its report and is spent. It is never a loss, so its report never says one.
- **Both may go back to where raiders fly from.** A survey ship surveys a body once (D233), so the guard it found there only grows older. The card of the raiders' base has **Send a drone to count** or **Send a buoy to watch** while one is docked. While a buoy watches, the card says "Guard 4 · your buoy is watching", its age is the light's delay, and the strike sheet no longer warns of an old count.

**Why.** The branch decides how far the player sees, where to put sensor cover and what to look at (D108). The guard at the raiders' base moves as raids leave and come home (D419), so its strength on the day of a strike is what the player most wants to know. The drone answers it for one strike and the buoy keeps answering it. This is the leader's reading, in the order of features the owner approved on 22 December 2026.

**Set aside:** a buoy that raiders can find and destroy, which takes away what was paid for by a throw the player cannot see; a sensor at the buoy, since the Array already sees any raid at 1 g; a drone that looks as it flies by and does not land, which needs a second law of flight; and a buoy that watches for good, after which nothing is left to buy.

**Decided (D433). Guard sells two orders that home's guard ships carry out by themselves.** Both are given on one sheet, **Guard orders**, under the supply rule in home's ships panel. The sheet shows a half once its item is researched and the player holds a colony.

- **Relief.** When a colony asks for reinforcements (D150), home sends one guard for each raider the colony counts, as soon as it hears the request. The player says how many guards stay at home, from none to three. Home sends all that are needed or none: if it cannot spare them, pay for them, or land them before the raid could take the place, the request is the player's as before. The guards stay at the colony until they are sent on, and the news says "Home sent 2 guard ships to Marrow". An answer the player gave first stands.
- **Escort.** Up to two of the guards docked with a freighter fly with it each time it leaves loaded, at its own 0.3 g. They land just before it, fight raiders that wait there, and come home by themselves. One the stores cannot pay for stays docked.

**Why.** The branch decides what to defend, and with what (D108). Both orders answer the same question for a player who is away: which guards may leave home. The number kept is the choice, since a guard sent to a colony is not at home when the next raid comes. This is the leader's reading, in the order of features the owner approved on 22 December 2026.

**Set aside:** sending fewer guards than the raid, which loses them one by one; counting the colony's own guard, which home knows only by an old report; an escort only while raiders are near, which a freighter that leaves by itself cannot wait for; and guards that come home from a relieved colony by themselves.

**Decided (D434). Running dark sells surprise.** A strike of guard ships has a fourth choice beside its three thrusts: **Dark**. The ships burn at 1 g for 6 hours, coast with their drives off, and brake for 6 hours at the other end. Raiders at their base who never saw them coming are caught cold, and the strike fights as one ship more. It lands after four and a half days instead of two, for a quarter of the propellant. A strike whose drive the raiders see fights as it always did.

**Why.** The branch decides whether to be seen (D108), and that matters only if someone acts on seeing. Three ships against a guard of three lose when they are seen and win five times in six when they are not, so the slow way opens a strike a player could not yet make. The price is time: home is without its guards for eight and a half days instead of four. This is the leader's reading, in the order of features the owner approved on 22 December 2026.

**Set aside:** raiders made stronger against a strike they see, which takes away from every player what one item gives back; raiders who leave when they see a drive, which leaves nothing to fight; and a dark survey ship or freighter, which nothing yet looks for.


**Set aside** (D108)**:** one list in a fixed order, which gives no choice of order; and five or six smaller branches.

**Decided (D109). Research ends.** Once the tree is done, the Lab's work is over, and it can be torn down to free its site. By then the decisions have moved up a level, to regions, propellant and campaigns (D51's rule of scale). The Lab lists only the items whose rule exists (D266), so for the player the tree is done once those are researched. The Lab then says "Every item is researched.", while the core's own count of the whole tree is unchanged (D287).

**What it costs.** A Lab with nothing to do, and a universe with no endless research.

**Set aside:** turning the Lab to surveying the unclaimed groups; and repeatable late items, which would amend D88.

**Decided (D110). The governor's plan has three parts.** A dial: grow or arm (D112; it was first grow, arm or ship). A supply rule, such as "keep 10 days, send the rest home". And one named project the governor works towards, such as Shipyard 2. This settles, for the overhaul, the development policy proposed in 5.3 of `GameDesign.md`, and adds the project.

**Recommended because** the one project is what lets a player say a colony did what they told it, while the rest is not management by hand through a delay (D82, D101).

**Set aside:** the dial and the supply rule only, with the governor choosing every build; and an ordered list of builds, which means more taps, with every change delayed.

**Decided (D111). A governor has a temperament, chosen when the settler is sent, and again for each replacement.** Cautious, steady or bold: a preset of the doctrine defaults the colony starts with, such as its accepted odds and what the governor asks for. It reuses doctrine, so it is cheap, and it gives each colony a character. Cautious fights only when it is not outnumbered and turns a threatened convoy back; steady is the governor's default, at three to two with no standing answer; bold fights when outnumbered by up to two to one and relieves a threatened settlement at once (D247, D445).

**Set aside:** identical governors; and named characters with traits and loyalty, a richer story but much more content.

**Decided (D112). The dial is grow or arm, and the supply rule alone ships.** It refines D110. The dial says what the governor builds, economy or defence. The supply rule alone says what leaves the colony. There is no "ship" setting.

**Recommended because** the "ship" setting overlapped the supply rule: without it there is no overlap, and one setting fewer.

**Set aside:** keeping grow, arm or ship, with "ship" meaning freighters, the Dock and pushed exports.

**Decided (D113). A governor is replaced by sending a new one.** The new governor travels from home by ship, and until they arrive the old one keeps the colony. Changing one's mind costs real time.

**Set aside:** replacing a governor by an order at light speed; and no replacing, with the temperament fixed for the colony's life.

**Decided (D114). What a governor may ask for.** Each request arrives in the Operations panel as a drafted operation (D51), to send, alter or refuse. A governor may ask for any of four things:

- **Reinforcements:** guard ships from home, when a threat exceeds what the colony can meet.
- **Goods:** a convoy of materials or propellant, when its stores fall below the reserve.
- **A change of project:** a different named project, such as Defences when raiders are sighted.
- **Permission to found** a new settlement inside its own group.

The temperament (D111) shapes how readily a governor asks. What fills a quiet visit in week 2 is these requests, with the research picks and the base builds.

**Decided (D431). A governor who gets no answer acts.** A request for Defences against a sighted raid, left unanswered for twelve hours after the player could read it, is taken by the governor that sent it. It makes the Shield its project, keeps the rest of the player's plan, starts to build, and reports what it did by light: "ordered by your governor". The player keeps it by doing nothing, or changes the plan. An answer, or another project sent in time, always comes first. If the raid could land before the twelve hours are over, the request waits as it did.

**Why.** An order given beforehand works while the player sleeps (D41), and at the home base a standing answer already covered this. The trade is named: a player who only was away no longer loses a colony to the raid. One who refuses still can.

**Set aside:**

- A wait set by the governor's temperament. One rule can be learned; three cannot.
- The other requests taken too. Goods and guards leave the home base, and a settlement cannot be undone, so those stay the player's.

### 2.4 The base, the map and the rail

**Decided (D85). The home body is drawn with a fixed set of build sites.** More sites unlock as the base's command module grows. The player taps a site to build or to upgrade.

**Set aside:** a free grid layout; and an orbital station that grows ring by ring.

**Decided (D91). The screen the game opens on follows the empire.** While the empire is one bound group, the game opens on the home base view. Once the player holds a far colony (D90), it opens on the system map. This follows D23's arc from commander to sovereign.

**Amended (D298).** A run's first launch opens on the arrival at the dark station, and the base view follows the switch (`Game/Station.md`).

**Set aside:** always opening on the base, with the map one tap away; and always opening on the map.

**Decided (D92). The event rail replaces the Briefing's "what needs me, and by when?".** *It is the Operations panel since D208 (`UIDesignSystem.md` 6.2), and that is its name in these pages.* It is a compact strip of cards along the edge of whichever view is open: decisions first, then news, then what is due. A card jumps to the place it concerns. The base and the map stay the main thing on screen.

**Recommended because** this answer is what keeps a visit to 5–10 minutes (D10; about 15 minutes since D376). Without it, the player hunts across planets for what changed.

**Set aside:** markers on the map and the base only, with no list; and keeping a restyled Briefing page as a tab.

**Decided (D177). Tapping a body on the system map selects it and shows its card; "View base" zooms into its planet screen.** The planet screen is D85's base view for that body. Back zooms out. The rule is on `System-Map-Look.md` 2.15.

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

**Decided (D94). The starting outpost.** The run begins on a moon inside the home bound group (Cradle, D107). The base starts at Command level 1 with six build sites (D85), three of them built: Command, Mine 1 and Ice works 1. So Command, Mine and Ice works exist; the full list of modules is D97's (`Outpost-Modules.md` section 3).

**Recommended because** it fills the first session with choices about the other three sites.

**Set aside:** an emptier start, with only Command built; and starting on a planet with 8 to 10 sites.

**Decided (D95). Build times grow slowly and steeply.** Level 1 takes minutes, so D23's fast near and D50's first session hold. The top levels take days.

**What it costs.** A slower game, in which the build queue (D50) carries more of the growth, and in which a visit has to find enough to decide while builds run.

**Set aside:** the recommended curve, which ran from minutes to hours to about a day at the top; and a faster curve that stays within a few hours.

**Decided (D96). The governor's charter (D90) can be researched by the end of week 1.** Measured on the rerun, a rushed charter lands in the first hours of day 8, no later, so research costs were not retuned for it. The near game hands over to the governed far game before the near moons run out of things to do.

**Set aside:** weeks 2 to 3; and the first days.

**Decided (D106). There is no research until a Lab stands.** The first decision in the Operations panel is what to build on the three free sites (D94), with the Lab among them. The first choice of research appears once a Lab is built.

**Amended (D182).** The choice of what to build on the free sites is shown in the Operations panel as a hint, not a decision: it has no clock, and it is not counted with the decisions.

**Set aside:** starting with a Lab already built, four of six sites; and slow research at Command before a Lab.

**Decided (D184, 8 December 2026). The first session, step by step.** On D94's outpost at Cradle, against D50's contract. The times are D95's curve as `Outpost-Modules.md` 3.1's tables give it:

- At the start, queue Mine 2 (21 minutes: the Mine's level 2 is step 2) and Shipyard 1 (8 minutes: step 1). Command 1 has one crew, so the two build one after the other (`Outpost-Modules.md` 3.1, the modules).
- Build a survey ship (20 minutes, `Outpost-Modules.md` 3.1's ships) and send it to Veil, the near moon. It flies 3 h 33 at 1 g (`Outpost-Modules.md` 3.1's ships and layout): the thing due within hours. *Amended by D195: with Cradle and Veil real moons, in conjunction at the start, it flies 3 h 29 on day 1 (measured).*
- Build Array 1 (8 minutes: step 1), which shows the first old light: a drive plume stamped hours old.
- Build a Lab on a free site (8 minutes: step 1, D106) and research the settler ship, due tomorrow: a tier 1 item takes 12 hours (`Outpost-Modules.md` 3.1, research).
- Set a standing answer for unknown ships, and see "next news" in the Operations panel (D92).
- On day 3, a raider scout is sighted two days out: it launches at 10:00 on day 3, 0.5 AU out at 1 g, and arrives on day 5 (`Outpost-Modules.md` 3.1, the scripted raids).

The owner gave no reason, so none is written. `Outpost-Modules.md` 3.1's figures are provisional until G0, and these times move with them.

**Amended (D190).** The research step queues a second item: the settler ship, then the guard ship, so the standing-answer step finds three things in flight (`Playtest-8-December.md` 2.17).

**Amended (D192).** After the survey at Veil, a step sends the survey ship on to Marrow (`Playtest-8-December.md` 2.17).

**Amended (D262, 12 December 2026).** The builds are reordered so that the first sitting has no long wait: a Shipyard and Array 1 at the start, the Lab once the Shipyard stands, and Mine 2 last, once the Array stands. The first opportunity arises 7 minutes in, inside the first session. A newcomer on the hints is done with these steps 29 minutes in, and never waits more than 8 minutes (measured; ADR-042). The times above are unchanged.

### 2.6 The mockups and the working names

**Decided (D104). The mockups set the direction.** The look and the structure of the mockups in [Design/Mockups/Overhaul/](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/Overhaul/) are the direction: the base with its sites around the body, the site sheet, the tilted system map with the bright, live home group against greyed far places, the far colony's planet screen with the governor's plan, and the rail. They remain illustrative and not a specification: D49's rule stands, and where they differ from the documents, the documents are right. Their figures, costs, queue slots, Habitat caps and the controls of the governor's plan are placeholders, not decisions.

**Decided (D107). Working names.** The star is Valen. The home group is Hollin, a gas giant, with Cradle as the moon the run starts on and Veil as the near moon. The far group is Tessaly, with the colony Tessaly Reach. Marrow is an unclaimed group. They are working names, used in the design from now on, and can change later. Arden's names are unchanged: Arden stays the test scenario (D86).

**Amended (D144).** B founds its governed colony at Marrow, not at Tessaly Reach as D107 and the mockups name it; Tessaly stays the further group for later. D107's text and the mockups are not rewritten.

**Amended (D185).** Marrow has a circular orbit of its own, 0.6 AU outside Hollin's and in line with it at the start of the run, where it shared Hollin's orbit, 0.6 AU behind it (`Playtest-8-December.md` 2.17).

**Amended (D193).** Hollin is a super-Jupiter of 8 Jupiter masses, and Marrow is its distant moon, 0.6 AU from it on a retrograde orbit (`Playtest-8-December.md` 2.17).

**Amended (D195).** Cradle and Veil are real moons of Hollin, on prograde circles of 2.0 and 2.4 million km round it (`Playtest-8-December.md` 2.17).

### 2.7 Today's build, and the work in flight

**Decided (D86). Arden in month 3 stays, as a test scenario.** The new game starts at an outpost. The Arden month-3 scenario remains, for testing the rules (G1's sweeps) and as a reference for what an empire grows into. It changes where a new run begins, which D31 set at month 3 for the MVP.

**Decided (D87). The tutorial designed for the retired screens is retired with them.** The tutorial build (MvpPlan S4.20, `Archive/Tutorial.md`) and G1's play half were put on hold on 7 December 2026, with nothing new built on the old screens; SA.9 then retired those screens. A new tutorial is parked until after G0 (D174, 2.14). G1's sweeps go on, on the Arden scenario (D86).

### 2.8 The first playable

**Decided (D115). Two stages, A then B, each with its own gate.**

- **A, "the first week".** Played in real time for 7 days. In: the home group only (Cradle and Veil, D107); the modules a first week needs; the build queue; the Lab and the first items of research; a survey ship, and a settler founding on Veil; the rail; and a scripted raider scout on day 3, with at least a day of warning (D50). Out: governors and far colonies.
- **B, "through the charter".** A, plus the charter, one far colony with a governor (D110 to D114), freighters and convoys between groups, and the system map with its faded far places. Played for 2 to 3 weeks; it tests the week-2 risk. B's gate is D141's, its start D142's and its scope D143's (`Stage-B.md` 2.12).

**What it costs.** A good first week says nothing about week 3, so A answers only whether people come back.

**Set aside:** going straight to B as one stage, with one gate and later first feedback; and A alone, planning B after A's results.

**Decided (D116). Gate G0, "the first week", for A.**

- **Pass:** each player returns on at least 5 of the 7 days without being asked, and the visits a day hold steady from the first three days to the last three. The second condition, that a newcomer finishes the first session with only the hints in the game, was dropped when the owner chose to play the gates alone (D372).
- **Change course:** none on a visit's length. Until 20 December 2026 a median visit longer than 10 minutes on day 4 sent the build queue and the rail back before B. **Decided (D381). G0's line for a visit's length is dropped.** By the owner's choice of 20 December 2026, since D376 sets a visit at about 15 minutes. A visit's length is still measured, printed by day, and read at the debrief; no change of course hangs on it. **Set aside:** over 20 minutes as the fault, with under 8 reported, which the leader recommended; and over 20 alone.

**Set aside:** visit length as a pass criterion; and "every visit ends with something in motion and a next-news time" as a criterion, which the owner did not choose.

**Done (D117). The list screens were retired when A's screens replaced them.** SA.9 retired them in one change on 8 December 2026: the Briefing, the order composer, the regions, what's coming, the drill, and the capture of the native dashboard, with the application smoke test in CI moved onto the new screens. Arden's G1 sweeps run headless and are unaffected (D86).

**Set aside:** retiring them now, which leaves no playable build until A lands; and keeping them for players as a list mode.

**Decided (D118). A teaches through the chamberlain's hints in the Operations panel.** D67's chamberlain gives short first-encounter hints as cards in the Operations panel: the first build, the first research, the first old light, the first threat. The real tutorial reuses them later.

**Set aside:** no teaching, with testers told in person; and designing the tutorial first.

**Decided (D372). G0 and G1B are played by the owner alone,** by the owner's choice of 20 December 2026. No newcomer is found, and the build is cut once day 0's fixes are in (`Plan.md`, section 5). What only someone who has not read the design can answer is dropped, and is not held for a later player:

- G0's second pass condition, the first session finished on the hints alone (D116);
- questions 12 and 13 of G0's debrief, on the hints and on old light (`MvpPlan.md`, section 15);
- "What will you do next week?" at G1B's debrief, so that the aim after B is chosen on two answers (`Game/After-Stage-B.md`, section 3).

The scripted newcomer of SA.7 (ADR-042) is then the only evidence that the hints carry a first session.

**Amended (D469).** One person who does not know the story plays the first week before the cut, by the owner's choice of 30 December 2026 (C-81 of `Plan.md`). It is outside the gates, and what follows here still holds of them.

**What it gives up.** No part of the run tests whether someone who has not read the design understands the game. The one player's return on 5 days of 7 is the developer's return to their own build. D174's condition for the tutorial is not tested at G0, and neither is the story's premise on a reader (`Game/Story.md`, section 7).

**A reading.** D50's first session stays provisional on the owner's first sitting at G0, which is the test of it that still exists (D271; `GameDesign.md`, 2.2).

**Set aside:** a newcomer found before the cut, as D119 and D339 had it; the newcomer's items held open for a player who starts at day 1 on the same build, as D159 allows; and two or more newcomers.

The tasks for A are in `MvpPlan.md` 2.1 (D124), and those proposed for B in 2.2.

### 2.9 The tuning's findings

The owner decided these on 7 December 2026, after the model of `Outpost-Modules.md` 3.1 had been run against the first tables.

**Decided (D120). A stream of opportunities fills the quiet visits.** This gives D24's optional opportunities a supply. They arrive steadily from the world: a survey find, a trader's offer, a derelict, a body worth claiming. Each one is optional, quick to decide, and expires. The provisional rate and mix are in `Outpost-Modules.md` 3.1. **Amended (D470).** Claims, and survey finds met when no research is under way, do nothing for the player; before the cut they leave the stream or become leads to a discovery, where D287 had them leave after G1B.

**Why.** The model showed that the quiet visits come from the content ceiling, not the pace. Cradle has nothing left to build from about day 12.

**Set aside:**

- "Week 2 belongs to B" on its own.
- More to build at home, which means more content to write and balance.
- Recurring raider pressure. *Amended by D435:* from day 38 the raiders' base raids the home until it falls (`Game/After-Stage-B.md`, section 2).

**Decided (D121, D375). Attendance does not pay beyond keeping the home station tended.**

- An untended home station makes less until the player returns (D375; `Game/Station-Work.md`). Until 20 December 2026 this read "Attendance does not pay, and that is accepted", and followed pillar 4; D375 trades against that pillar.
- The shortest run of a Mine or an Ice works is half a day (D378), so two visits a day is still enough, and extra visits are for pleasure, not advantage.
- D10's rhythm is twice a day (D376).
- An opportunity expires later than the longest gap between a busy player's visits.

**Set aside:** tuning so that three or four visits a day beat two by a small margin.

**Decided (D122). The day-3 contact is a scout, beatable with warning.**

- It has one point of strength, whole, as GameLogic holds points: one guard ship dug in at Cradle makes it refuse battle at 3:2 and go home.
- A player who answers it in person, with the day of warning, always holds.
- The first raid that can really hurt comes later, in week 2.

**Set aside:** a real test decided by the order of research; and a scout that only watches.

**Decided (D214). Scale was retuned in B, not in A.**

- A's figures stand, because A has no war beyond the scout.
- The retune is D214's flatter Mine curve, for the whole game: Mine 1 to 8 make 6, 8, 9, 10, 11, 12, 13 and 14 materials a day, and a point of strength stays at Arden's 20 materials (`Outpost-Modules.md` 3.1).
- The model measured about 32 materials a day by day 14, against Arden Home's 10.

**Set aside:** lowering Mine output now; and raising the price of strength.

### 2.10 Stage A's plan, the trader, builds, and the stores

The owner decided these on 7 December 2026.

**Done (D124). Stage A was built to its plan:** the tasks of `MvpPlan.md` 2.1, SA.1 to SA.10 (D115). Every one is on main, and gate G0 is `Plan.md`'s G-01.

**Decided (D125). A trader's offer in stage A works by a trader's ship calling.** Accepting an offer (D120) brings a trader's ship to Cradle, and the goods change hands when it docks, hours later. The ship is visible on the map.

**Why.** It keeps D45: nothing changes hands except by convoy, a trader's goods included.

**Set aside:**

- An instant swap, in stage A only.
- No traders in stage A.

**Decided (D126). A build is paid when it is ordered, and can be cancelled.** Its goods are taken when it is queued, so the queue never stalls overnight for want of goods. A build that is still waiting can be cancelled for a full refund; a build under way can be cancelled for half its cost, rounded down to whole tenths of each good. Cancelling frees the build's site, its staff and its queue slot.

**Set aside:**

- Paying when it is ordered, with no way to cancel.
- Paying when a crew starts the build, so that the queue can stall.

**Decided (D127). In stage A, output above a store's limit is lost.** The Operations panel warns when a store is full. D45's policy of spending or shipping what lies above the limit comes with convoys, in stage B.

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

**Decided (D96). The charter's timing (D108) stands on the rerun.** A rushed charter lands in the first hours of day 8, no later, so research costs were not retuned.

**Decided (D133). Defences 1 needs no research, and only Command 1.** Every base can build its first level of Defences at any time, from the start; the Dug-in defences research unlocks level 2 and up, which also need whatever Command level the tables set. The Dock keeps its own rule, Command 2.

**Why.** With the guard at 30 materials, no run could pay for one by the scout, and Dug-in defences was not researched in time. A first dug-in point that needs no research and no Command 2 held the scout while it was half a point (`Outpost-Modules.md` 3.1).

**Decided (D134). The day-3 scout has one point of strength, not half.** Points stay whole, as GameLogic holds them. The model's fight follows GameLogic's: a guard at its own settlement counts its dug-in points, a settlement with no guard has no defender and is besieged, and one guard ship dug in at Cradle makes the scout refuse battle at 3:2 and go home.

**Decided (D135). A base's Defences defend it with their dug-in points even when no ship stands there.** With no guard, the walls are the defender, dug in and there first; the raider decides first, at 3:2, whether to fight them. With a guard, the guard's points and the dug-in points add up. Dug-in points come only from Defences' levels, none at level 0. This applies to bases only, not to Arden's settlements.

**Decided (D136). A fight at the walls costs the base Defences levels.** Each dug-in point the walls lose in a fight takes the Defences level down, so that the level's dug-in points equal what is left. The lost levels are rebuilt at their normal cost and time. Losses follow `CommonLogic::Fight`: at double strength or better the stronger side wins outright and loses half the loser's strength; otherwise each side loses half the other's points, and at least 1. With a guard and the walls together, the losses fall on the ships first, then on the walls. So a 1-point scout against Defences 1 is destroyed, the walls hold, and Defences drop to 0.

**Decided (D443). The walls fight on when their last guard is lost.** They hold or lose the base with what is left of them, as they do with no guard at all, and they deal losses beside the guard as they do alone: half of what the ships and the walls count together. So a guard more never makes a raid likelier to besiege a base, and what a governor foresees of a raid is what the fight gives.

**Why.** The walls stopped counting with the last ship, whole as they were. A guard and Defences 2 against the week-2 raid's 2 points ended in a siege on five throws of six, where Defences 2 alone always held, and where the pacing model that D137 and D195's figures rest on has the raid driven off.

**Why.** Under D135 the walls lost nothing, so a fight at them cost the base nothing and the week-2 raid no longer hurt a rushed player (`Outpost-Modules.md` 3.1).

**Decided (D137). One lost Defences level is enough harm for stage A.** Under D136 the week-2 raid costs a rushed player one Defences level, and a balanced player nothing (`Outpost-Modules.md` 3.1). That is accepted for A, and nothing is retuned now.

**Why.** Stage A tests whether the player digs in. How hard a raid hurts belongs to B's retune of scale (D123).

**Decided (D138). The first week is the default launch.** A plain launch of VectorZero.exe starts, or restores, the first week in `%LOCALAPPDATA%\VectorZero\FirstWeek`, on the base view and its Operations panel. `--base` is still accepted, and changes nothing. The Ruler's Desk, which this decision first kept behind `--desk`, was retired with its screens and the drill by SA.9 on 8 December 2026 (D117); a launch runs the first week only.

**Why.** The owner wanted to play the new game by default at once, ahead of the retirement of the old screens.

**Decided (D139). The trader's ship starts near Hollin, in the home group.** A trader's offer, taken, sends a trader's ship from the home bound group, so that it docks at Cradle within hours, as D125 says: from Veil, 3 h 33 at 1 g. The offer still arises at Marrow. *Amended by D195: with Cradle and Veil real moons the leg depends on the date, 3 h 38 to 11 h 58 at 1 g over the first three weeks (measured): still hours.*

**Why.** From Marrow, where the offer arises, the ship took more than two days to dock, which is not D125's "hours later".

**Decided (D140). The trader's ship becomes visible on the map with SA.8's map work, not before.** SA.8 has landed: the ship is a contact, flying with a force of a neutral trader empire (ADR-037, "The trader's ship as a contact").

**Why.** Making the ship a contact touches the sensors, the tracks and the Governor's threats, which is more than the hooks of stage A should carry; SA.8 builds the map it is seen on.

**Decided (D163). A raid is one story.** When raiders arrive and lay siege, the card for the inbound ships gives way to the siege's card, which belongs to the same raid. "Raid on Cradle: over" appears only when the siege ends, whether the raiders are beaten off, sack the base or are paid off. It never appears at their arrival. Until then, the raid's arrival is not news on its own. A raid that lays no siege, because the walls or a guard turned it back or it went home, is over when it arrives, as before.

**What it means at Cradle.** A home is never taken, and its siege clock is 7 days, not an outpost's 24 hours. An undefended Cradle that never answers is besieged by the day-5 scout from day 5 until a sack on day 12, and the week-2 raid arrives into that siege on day 11. D167 settles what follows the sack.

**A raid that arrives into a standing siege is carried on by it,** whether it laid the siege or joined it. Two raids carried by one siege end together, as one card.

**Decided (D284). The siege and its recovery are told for their whole length.** These are the owner's choices of 14 December 2026, for C-06.
- **The siege's card.** Once the siege is heard, its card stands in Next news until the sack, at the sack's hour. It is not counted as a decision. "Cradle under siege: Raiders take the stores at Day 12 09:42. Help that beats them, or paying them off (50 materials), ends it." The price is the answer sheet's own Buy them off, read when the card is drawn.
- **The recovery's card.** After a sack, "Cradle recovering" stands in Next news until output returns, at that hour: "Output returns at Day 19 09:42. The raiders took the stores above the reserve."
- **Each hour is stated once,** in the game's clock, and not counted down.
- **On the map (D399),** a raided contact is named UNKNOWN SHIPS until a shadow's or an operation's sighting names it, or it lays a siege, and RAIDERS from then on. The first raid's contact, the day-3 scout, answers with the call sign of Errand and is ERRAND throughout, named or not (D414). Its line reads "inbound for Cradle · Day 4 09:42" while it is inbound, with the same hour as its decision's card, and then "besieging Cradle". Once its raid is over, its course and corridor are no longer drawn, and its line says what the sensor sees it do against the place it raided (D413): "at Cradle", "holding 32,543 km off Cradle" when it is still or has braked to rest, or "leaving Cradle" while the gap opens. Closing on the place again, or out of sight, it keeps the contact's own words: "could reach Cradle …", or "dark 3 h". The home base's line reads "under siege since …", then "recovering until …", then "live".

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

**Decided (D293, D396). The card of a raid that is over says how it ended, why its raiders stopped and who answered, and claims no more than the seat has heard.** These are the owner's choices of 14 and 20 December 2026. The title is "Raid on Cradle: over", with " — sacked" (D167), " — Veil lost", " — bought off" or " — turned away" when it ended so. Raiders lost from view make it "Raid on Cradle: lost from view", which is not called over. Ships nobody has named, by a sighting or a siege, are unknown ships, not raiders (D399): the title is "Unknown ships at Cradle: over", " — turned away" or ": lost from view", and the sentence says "The unknown ships" where it says "The raiders". The first raid's ships go by their call sign throughout (D414): "Errand at Cradle: over", and "Errand reached Cradle …", "Errand was lost from view …". The sentence, by case:
- **Reached and left (D396):** "The raiders reached Cradle at 09:42 and left; no siege was laid. Cradle raised the alert, by your order." Where Cradle's word tells of a fight: "… and fought there; no siege was laid."
- **Turned away (D396):** "The raiders turned away at 09:12, before Cradle.", then the answer.
- **Lost from view (D396):** "The raiders were lost from view at 09:12, bound for Cradle.", then the answer.
- **A siege lifted, with help sent:** "The siege of Cradle was lifted; help went, by your order. It ended at …"
- **A siege lifted, without:** "The siege of Cradle was lifted. Hold out at Cradle, by standing orders. It ended at …"
- **Bought off:** "Bought off at Cradle, by standing orders. It ended at …", with no amount, since the price paid is set when the word lands.
- **A sack at home:** D167's sentence, then "Hold out at Cradle, by standing orders."
- **A settlement fallen or scuttled:** "Veil fell at 14:10 there." or "Veil was scuttled at …", then the answer. Its last transmission is told on this card, not a card of its own, as D167's sack is.
- **No reason recorded:** a raid whose situations ended in a save from before D396 keeps "No siege had been heard. Raise the alert at Cradle, by standing orders. It ended at 09:42 there."

The answer is the one at the place struck, the siege's where there was one. "By your order" is said when the seat's order chose it, "by standing orders" when doctrine did. In D396's three cases the answer to unknown ships is told as done: "Cradle raised the alert", "Cradle sent a ship to scout them", "Cradle sent its guard out to meet them". A fight is told only where Cradle's word says one was fought; what fought there is told by the news of the fight itself (D427).

**When a raid is over (D396).** A governor says why each situation ended: its contact arrived, turned away, was named by a shadow or was lost from view. A raid whose raiders arrived is over only when the place's word from after the arrival is heard. A word that tells of a siege carries the raid on (D163); a word with no raider there and no siege ends it. A raid whose raiders a shadow named waits on the seat's own track of them, until they arrive, turn away or are lost. Until then nothing of the raid's end is news, and its ended arrivals wait, as they do under a siege. Three points are the leader's readings, confirmed by the owner on 20 December 2026: that wait itself; a dark contact whose last seen line no longer threatens is lost from view, not turned away; and a contact known to be no enemy is no raid.

**Why.** Every raid's card read "Standing orders met it", even when the player's own order had answered, and said nothing of how the raid ended. Then, in the owner's play of 20 December 2026, a scout reached a guarded Cradle and went home (D122), and its card read "No siege had been heard. Raise the alert at Cradle, by your order." It did not say whether the raid had taken place. The scout's situation ends in the minute it docks, and Cradle's word comes in the same minute; the card did not wait for that word (ADR-085).

**Set aside (D396):** Cradle's word naming the raiders that came and went, so that the card could say they turned back for the guard. It needs more bytes in the save and in the report, and it is A-08's. D427 adds what fought, and not who they were.

**Decided (D427). A raid is seen: raiders on their way stand in the Outpost's sky, and a fight at home is told with what each side had and lost.**
- **On their way.** A contact its governor counts as inbound is a star high beside the station, in a ring of the warning colour, with its name as the map has it and the hour it could be there: "ERRAND, here from 09:42". It closes on the station as that hour nears, and glows while its drive is seen lit. Two are drawn at most, the first to arrive on the right; the rail tells of the rest. A tap shows it on the map. Where a phone has no room beside the station, one line stands above it.
- **The place in the sky is the time left,** not a bearing. In true scale the raider would stand still until its last hour.
- **The fight.** The settlement's report says how its own fight went: the guard's ships, the Shield and the raiders, before and after, and who held. It is news, above the offers for its first day: "Raid on Cradle beaten off. 1 of 1 raiders destroyed, the Shield down 1 level." The other three are "Raiders turned back at", "Raiders won the fight at" and "The guard at Cradle refused battle", the last two in the colour of a threat. Where nobody fired, the raiders are "about" as many as were counted.
- **It comes by light,** and the chronicle keeps it (D426). A later report that tells of no fight leaves the last one known.

**Why.** Raids are the week's drama and were words on a card: the raiders were drawn at the station only once they besieged it, and a guard's or a Shield's fight left no figure behind it (P-06, P-08). It answers Q-17.

**Set aside (D427):** a true bearing and size; a mark that is only an alarm, without the hour; the fight replayed as a film, since it is over before its light is seen anywhere but at home.

**Decided (D428). The hour raiders could arrive from is reckoned to where the settlement will be then.** The rail, the briefing, the map and the station's sky say the same hour.

**Why.** The bound took the settlement as standing still. Cradle came to meet the first week's scout along its orbit, so the rail said 10:35 and the scout was there at 09:42. A bound that is passed is a broken promise.

**Set aside (D428):** the same for the governors, whose act-by and forecasts keep the old bound. Moved there it takes the player's window to answer away from a raid that starts three hours out.

### 2.14 The readings left by stage A

The owner answered these on 7 December 2026, while development was paused short of G0. They are the points the building of stage A could not settle, each recorded where it arose and listed in `MvpPlan.md`'s section "Paused". The Whys of D164 to D166 in `System-Map-Look.md` 2.13 were confirmed with them. The logs' run clock was found not to be a design question, and is a fix among the next steps there. Each **Why** in this section is the Why, as adopted by the owner from the conductor's draft.

**Decided (D168). D116's "the median visit is longer than 10 minutes by day 4" means the median of the visits on day 4 itself.** `Tools/G0Report` prints it as day 4 on its line of medians a day, and says that is the criterion. *The line is dropped by D381, and the report follows with the plan's C-64.*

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

**Decided (D290, D325). How the offers' group looks.** These are the owner's choices of 14 December 2026, for C-05.
- **The group** is headed "OFFERS", below Requires attention and above ordinary hints. When the panel is all clear, a ready survey leads the offers as the suggested action. The soonest to expire comes first, and the heading carries no count.
- **Its mark** is an outlined diamond in the accent colour. The expiry reads "Expires Day 3 01:14" in muted text, and the card's tag is "Offer".
- **Folded,** the panel counts the offers after Attention, under the same mark. A new offer does not open a folded panel: only what requires attention does.
- **With nothing that needs the player,** a muted line under "ALL CLEAR" reads "2 offers are open." or "1 offer is open."; with no offers, ALL CLEAR stands alone. On the phone's bar, " · 2 OFFERS" follows ALL CLEAR only when the whole line fits, and the next news never gives way to it (the leader's reading, confirmed by the owner as D294).

**Why.** D265 put the offers in a group of their own and out of the count; the owner chose how that group is seen.

**Decided (D426). The chronicle keeps what the seat has heard, and one card says what came while the player was away.**
- **What it holds.** Levels finished, ships built, research done, surveys, settlements founded and lost, raids traced and arrived, sieges, strikes, and the story's records. Orders refused, offers and flights are the Log's alone.
- **The page** opens over the map from the last card of the Log. It lists the entries by the day their word came, the newest first. An entry says when it was seen, too, where that reads otherwise. A tap goes to its place, and a record of the story opens whole.
- **After an absence** a card stands above the offers: "Since Day 12 19:20", and up to three things that came, the worst first. It goes once the page was opened, and its entries carry a ring on the page.
- **Nothing is told early.** An entry about a place that is not on the map yet waits for it.

**Why.** The news was made in memory, so a player back after two days read what stands and not what had happened (P-05). D48 and D274 both count on a chronicle.

**Set aside:** a file of the client's own beside the save, since the client sees a catch-up as one step and could not date what lies within it; a mark of read on each entry; milestones, which wait for the honours of D48.

**Decided (D171). "Standing orders lead" stays tradable,** as D80 left it. Section 4's item 5 is closed.

**Why.** A builds standing orders to lead by default, and D80 already lets the overhaul trade that away, saying so when it does. No stage or test could have closed it.

**Set aside:**

- Holding it as hard.
- Judging it at G1B.

**Decided (D172). The length of a home's 7-day siege is tuned from G0's data, with no change before G0.** G0's logs show whether besieged players stop returning.

**Why.** Whether a week under siege is too long is a question of whether players come back through it, and G0 measures that.

**Set aside:** shortening it before G0.

**Superseded (D173). The art direction was to be decided after G0,** in a pass between G0 and stage B. The owner pulled that pass ahead of G0 on 9 December 2026 (D206), and closed what was left of it on 15 December (D301): the art direction is the design system of 9 December and the station in 3D.

**Decided (D174). The new tutorial stays parked until after G0.** If SA.7's hints do not carry newcomers through the first session (D50), the tutorial comes next, shaped by what G0 showed. Section 4's item 3 has that stage. With no newcomer at G0 (D372) that condition is not tested there, and whether the tutorial comes next is the owner's to say at G0's debrief.

**Why.** G0 judges the first session with only the hints (D116), so G0 is what shows whether a tutorial is needed, and what it has to teach.

**Set aside:**

- Building it before G0.
- Dropping it.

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

## 4. Open

Item 3 of the overhaul's open list, `Archive/Overhaul.md` section 4, moved here under its number.

3. **The new tutorial,** redesigned for the new interaction (D87). Parked until after G0; it comes next if SA.7's hints do not carry newcomers through the first session (D174), which G0 no longer tests (D372).
