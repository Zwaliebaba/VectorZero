# Vector:Zero — The Overhaul: outpost first, visual 4X

The design of the overhaul of how the player plays Vector:Zero, as far as it has been decided. `GameDesign.md` says what the game is, and its decision log carries every decision recorded here (D78 to D93); `Interface.md` says how today's screens look and read; `MvpPlan.md` says the order the build is made in. This document says what the overhaul changes.

**How to read it.** As `GameDesign.md` is read. Every statement is in one of three states, and the document keeps them apart:

- **Decided** — the owner has decided it.
- **Open** — not decided yet. A proposal that is waiting for an answer is open, and is marked **Proposed, not decided**.
- **Set aside** — considered and not chosen.

Where the owner gave a reason, it is written as **Why.** Where the owner chose without giving one, none is written; where the option chosen was the one recommended to the owner, the reason it was recommended is given as such, and it is not the owner's.

**Status.** The owner started the design session on 7 December 2026 and answered its questions the same day (D78 to D93). Most of the overhaul is still open (section 4). Until it lands, today's build, its screens (`Interface.md`) and the Arden scenario stand as they are, and the work in flight on them is on hold (D87).

## 1. What the overhaul is, and why

The owner asked on 7 December 2026 to move the game from today's mainly text- and list-driven screens to a more visual interaction on a traditional 4X setup, in which the player starts with a small outpost that grows over time.

Today's build starts in month 3 with the empire already built (D31), and is read on lists and two written clocks (D49, as amended by D58). The game the design describes begins as one small outpost (section 1 of `GameDesign.md`), whose first session D23 and D50 decided, and which the MVP did not build. The overhaul builds that start, and redesigns the interaction around it.

## 2. The decisions

### 2.1 Scope and reference

**Decided (D78). The overhaul covers both the start and the interaction.** The run begins as one small outpost and grows, as D23 and D50 already decided and as the MVP skipped by starting at Arden in month 3 (D31). The interaction is redesigned around that start. The outpost-first early game, building, surveying, founding settlements and a growing economy, is designed together with the visual interaction, not after it.

**Set aside:** an overhaul of the interface alone, on today's month-3 start; and the interface first, with the outpost later.

**Decided (D79). The visual interaction follows two traditional 4X references together.** A galaxy or system map with a screen per planet or colony, in the manner of Master of Orion and Stellaris; and a base builder with build queues and upgrade timers, in the manner of mobile 4X games.

**Set aside:** a free-layout outpost in the manner of a city builder.

### 2.2 What is kept

**Decided (D80). Short visits are the one commitment held as hard.** A visit takes 5 to 10 minutes at any empire size, and nothing urgent happens at night (D10, and the fourth test of D33). The owner was offered three other commitments to hold as hard, that every fact carries its age, that standing orders lead and that the game is touch-first, and left all three open for trade. The owner then decided two of them: the age of a fact, drawn instead of written (D81), and touch-first (D83). Whether standing orders lead stays open for trade.

**It changes how the five tests of D33 are held, and not what they say.** D33 already makes them tests and not laws (D8). For the overhaul one of them, the fourth, is held as hard through D10; the third, every fact carries its age, is kept by D81 in a drawn form; and standing orders leading (the second test, with D7) is one the overhaul may trade against, saying so when it does. D33's text stands.

**Decided (D81). Light delay stays a rule, and is shown visually.** The delay stays in the rules. A near place is live and fully drawn. A far base or planet is drawn as it was last reported, with an age stamp, and fades as the report ages, instead of being shown as text cards and two clocks.

**Recommended because** light delay is what distinguishes the game from OGame, Stellaris and mobile base builders.

**Set aside:** softening the delay to long range only; and dropping it, so that information is instant.

**Decided (D93). A far base is drawn as last reported, and fades.** It is drawn exactly as the last report showed it, with an age stamp, and it loses colour as the report ages. Anything the report did not cover is drawn as an outline marked "not heard since". This is how D81's far place is drawn.

**Set aside:** a framed, dated snapshot of the last report; and a summary card of figures with no drawn base.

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

**Proposed, not decided:** examples of items. The settler ship; low-thrust drives (D22); running dark; a long-range array; dug-in defences; convoy escorts; a governor's charter (D90).

**Decided (D89). Research happens at home, in a lab module.** It runs live at the home base, and its queue is set by hand there. It adds a Lab to the proposed modules (section 3).

**Set aside:** labs in every colony adding up, with far output arriving at light speed; and research bought with delivered goods.

### 2.4 The base, the map and the rail

**Decided (D85). The home body is drawn with a fixed set of build sites.** More sites unlock as the base's command module grows. The player taps a site to build or to upgrade.

**Set aside:** a free grid layout; and an orbital station that grows ring by ring.

**Decided (D91). The screen the game opens on follows the empire.** While the empire is one bound group, the game opens on the home base view. Once the player holds a far colony (D90), it opens on the system map. This follows D23's arc from commander to sovereign.

**Set aside:** always opening on the base, with the map one tap away; and always opening on the map.

**Decided (D92). The event rail replaces the Briefing's "what needs me, and by when?".** It is a compact strip of cards along the edge of whichever view is open: decisions first, then news, then what is due. A card jumps to the place it concerns. The base and the map stay the main thing on screen.

**Recommended because** this answer is what keeps a visit to 5–10 minutes (D10). Without it, the player hunts across planets for what changed.

**Set aside:** markers on the map and the base only, with no list; and keeping a restyled Briefing page as a tab.

### 2.5 Today's build, and the work in flight

**Decided (D86). Arden in month 3 stays, as a test scenario.** The new game starts at an outpost. The Arden month-3 scenario remains, for testing the rules (G1's sweeps) and as a reference for what an empire grows into. It changes where a new run begins, which D31 set at month 3 for the MVP.

**Decided (D87). The work in flight on today's screens is on hold.** The tutorial build (MvpPlan S4.20, `Tutorial.md`) and G1's play half stay on hold. Nothing new is built on today's screens until the new interaction is decided, and the tutorial is then redesigned for it. G1's sweeps go on, on the Arden scenario (D86).

## 3. Proposed, not decided: the outpost's modules

The conductor's first proposal of the kinds of module the outpost builds, on the two goods of D45. It is a proposal waiting for an answer, and it is open (section 4).

- **Mine:** materials.
- **Ice works:** propellant.
- **Depot:** the store's limit and its reserve.
- **Shipyard:** survey, freighter, settler and guard ships.
- **Array:** the reach of the sensors, and so how far the player sees live.
- **Command:** more build sites (D85), and later governors.
- **Lab:** research (added by D89).

**Build times** start in minutes and grow with level: D23's fast near, and D50's build queue.

**The first new settlements** are on bodies light-seconds away, share the home pool (D21) and are opened by hand. A settlement further out becomes a region with a governor, seen as last reported (D81, D82). Where "further out" begins is decided by D90: another bound group, by charter.

## 4. Open

1. **The module list.** Which kinds of module there are, what each does, and how its levels go (section 3).
2. **The research list's contents.** Which 10 to 20 items it holds (D84). That every item is an unlock is decided (D88).
3. **The planet or colony screen.** What it shows for a place run by hand and for a governed one.
4. **A governor's build plan.** What a build plan and its priorities hold (D82), and how it relates to the development policy left open in 5.3 of `GameDesign.md`.
5. **The galaxy or system map's role,** beside the tilted map of D59.
6. **Art direction under procedural drawing.**
7. **The new tutorial,** redesigned for the new interaction (D87).
8. **The new first playable and its gates in MvpPlan.**
9. **Whether standing orders lead** stays open for trade (D80).
