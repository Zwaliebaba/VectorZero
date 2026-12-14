# Decision ledger: D1 to D130

Made from the decision log of `Design/GameDesign.md` section 12 as it stood on 14 December 2026; Area, Gist and State are a reviewer's reading, not the owner's words.

| D | Date | Area | Gist | State | Decided at | ADRs |
|---|---|---|---|---|---|---|
| D1 | 2026-12-03 | universe-and-movement | One star system at true scale in real time, as the starting scale. | stands | GameDesign.md:128 (3.1 Scale and clock) | - |
| D2 | 2026-12-03 | universe-and-movement | Ships thrust continuously; the standard warship thrust is 1 g. | stands | GameDesign.md:153 (3.2 Ship movement) | - |
| D3 | 2026-12-03 | information-and-fog | Two kinds of fog are accepted: detection near home, delay far out. | stands | GameDesign.md:241 (4.1 Two kinds of fog) | - |
| D4 | 2026-12-03 | universe-and-movement | The setting is an invented star system, not our Solar System. | stands | GameDesign.md:194 (3.3 The system: an invented one) | - |
| D5 | 2026-12-03 | command-and-doctrine | The player has one seat of command, a settlement or a ship, and it can travel. | stands | GameDesign.md:370 (4.3 The seat of command) | - |
| D6 | 2026-12-03 | fighting-and-loss | Losing the seat leads to succession, not elimination. | stands | GameDesign.md:378 (4.3 The seat of command) | - |
| D7 | 2026-12-03 | command-and-doctrine | Distant forces act on doctrine: the player's own answers, made standing. | stands | GameDesign.md:408 (5.1 Doctrine) | - |
| D8 | 2026-12-03 | identity | Nothing in the concept is untouchable; any starting point may be traded for a better game. | stands | GameDesign.md:29 (Pillars) | - |
| D9 | 2026-12-03 | governors-and-colonies | A large empire is ruled through regions with governors; far regions report in summaries. | stands | GameDesign.md:508 (5.3 Regions and governors) | - |
| D10 | 2026-12-03 | visit-and-pacing | A normal visit takes 5 to 10 minutes, a few times a day, at any empire size. | stands | GameDesign.md:59 (2.1 The visit) | - |
| D11 | 2026-12-03 | fighting-and-loss | The frontier is at risk and home endures; every loss was a shown risk and tells its story. | stands | GameDesign.md:614 (7.1 What a player can lose) | - |
| D12 | 2026-12-03 | fighting-and-loss | Yardstick: one bad night costs at most about a week of progress. | amended by D42 | GameDesign.md:638 (7.1 What a player can lose) | - |
| D13 | 2026-12-03 | fighting-and-loss | Slow sieges: no settlement falls in less than 24 hours of assault. | stands | GameDesign.md:650 (7.2 The night) | - |
| D14 | 2026-12-03 | fighting-and-loss | Siege starting values: 24 hours for the smallest outpost, several days for a developed settlement. | provisional: until a prototype has tested them | GameDesign.md:658 (7.2 The night) | - |
| D15 | 2026-12-03 | other-empires | Words are instant, deeds obey light: players talk freely; everything in the world travels at light speed. | stands | GameDesign.md:686 (7.3 Talk outside the game, and second accounts) | - |
| D16 | 2026-12-03 | other-empires | Second accounts are forbidden by rule and made weak by design. | amended by D46 | GameDesign.md:698 (7.3 Talk outside the game, and second accounts) | - |
| D17 | 2026-12-03 | other-empires | One persistent universe that grows; newcomers arrive in groups in fresh neighbourhoods. | amended by D46 | GameDesign.md:713 (7.4 Persistence and population) | - |
| D18 | 2026-12-03 | other-empires | The universe works with a single human player; AI-run empires fill the remaining places. | stands | GameDesign.md:731 (7.4 Persistence and population) | - |
| D19 | 2026-12-03 | other-empires | AI empires play by the same rules as players, built in stages: raiders and traders first. | amended by D47 | GameDesign.md:761 (7.5 AI empires) | - |
| D20 | 2026-12-03 | other-empires | AI empires are always labelled, and an AI home can be conquered for good. | stands | GameDesign.md:769 (7.5 AI empires) | - |
| D21 | 2026-12-03 | economy-and-supply | One resource pool per region; real convoys between regions. | stands | GameDesign.md:549 (6.1 Resources) | - |
| D22 | 2026-12-03 | economy-and-supply | Speed costs propellant; 1 g is the most a warship can do. | stands | GameDesign.md:561 (6.1 Resources) | - |
| D23 | 2026-12-03 | visit-and-pacing | Fast near, slow far: nothing is sped up for newcomers; distance sets the pace. | amended by D58 | GameDesign.md:63 (2.2 The first day) | - |
| D24 | 2026-12-03 | visit-and-pacing | The digest lists optional opportunities beside the situations that need a decision. | stands | GameDesign.md:122 (2.3 The empty visit) | - |
| D25 | 2026-12-03 | progression-and-winning | Winning is ages with honours in several categories, a permanent chronicle and personal milestones. | stands | GameDesign.md:798 (7.6 Winning) | - |
| D26 | 2026-12-03 | other-empires | Inactivity: an empire is dormant after 4 weeks and an AI empire after 6 months. | stands | GameDesign.md:821 (7.7 Inactivity) | - |
| D27 | 2026-12-03 | information-and-fog | Detection by brightness: hard burn seen from far, low burn from a middle distance, coasting only up close. | stands | GameDesign.md:246 (4.1 Two kinds of fog) | - |
| D28 | 2026-12-03 | universe-and-movement | Physics left out: gravity on ships, the third dimension, relativity, bodies blocking signals, lost messages. | amended by D59 | GameDesign.md:206 (3.4 Which physics is kept and which is cut) | - |
| D29 | 2026-12-03 | plan-and-gates | Three playables in order: paper, text first, map first. | superseded by D30 | log only | - |
| D30 | 2026-12-03 | plan-and-gates | Skip the paper playtest and the text-only prototype; the first playable is an MVP. | stands | GameDesign.md:861 (9. Risks and the first playable) | - |
| D31 | 2026-12-03 | plan-and-gates | MVP choices: month-3 start, seat that moves but cannot be lost, atlas text, owner as only player, tablet touch test. | amended by D36, D86 | MvpPlan.md:101 (1. What is being built) | - |
| D32 | 2026-12-03 | plan-and-gates | The MVP is built to the implementation plan in MvpPlan.md. | stands | GameDesign.md:865 (9. Risks and the first playable) | - |
| D33 | 2026-12-04 | identity | Game described by what the player does; five statements test proposals; "artificial" alone sets no rule aside. | stands | GameDesign.md:31 (Pillars) | - |
| D34 | 2026-12-04 | other-empires | Designed for one to fifty humans, alone first; the fewest it must be fun for is one. | stands | GameDesign.md:735 (7.4 Persistence and population) | - |
| D35 | 2026-12-04 | plan-and-gates | Route to the first playable: paper, console, four list screens, then the map; each stage ends on a pre-set question. | amended by D53 | log only | - |
| D36 | 2026-12-04 | plan-and-gates | Playtest choices: others besides the owner play; scenario gains an aim, a founding, a far frontier; one adversarial raid plan. | superseded by D183 | GameDesign.md:879 (9. Risks and the first playable) | - |
| D37 | 2026-12-04 | universe-and-movement | Bound groups are rigid, with listed journey times inside one; forces fight only where they are slow. | stands? | GameDesign.md:169 (3.2 Ship movement) | - |
| D38 | 2026-12-04 | universe-and-movement | Delay scale is a tuning value measured before the system is laid out; old light shows in the first session. | stands | GameDesign.md:175 (3.2 Ship movement) | - |
| D39 | 2026-12-04 | information-and-fog | Three tiers of knowledge: the truth, what a place knows, and what the seat knows. | stands | GameDesign.md:392 (4.5 Who knows what) | - |
| D40 | 2026-12-04 | command-and-doctrine | Whatever the ruler sets in motion is an operation: an aim, a force and thrust, one end condition, dated expectations. | provisional: until the playtest (stage 7, superseded by D183) | GameDesign.md:479 (5.2 Operations) | - |
| D41 | 2026-12-04 | command-and-doctrine | A standing answer may be a function; relief is a standing answer; an order carries its premise and lapses. | stands | GameDesign.md:433 (5.1 Doctrine) | - |
| D42 | 2026-12-04 | fighting-and-loss | A response budget replaces "exposed"; D12 gets a unit; a completed siege takes half a store's holding above reserve. | stands | GameDesign.md:625 (7.1 What a player can lose) | - |
| D43 | 2026-12-04 | fighting-and-loss | Raiders sack, empires capture; a siege has a stated prize and one length lever; a capture keeps half the output. | stands | GameDesign.md:592 (6.2 Fighting) | - |
| D44 | 2026-12-04 | fighting-and-loss | Succession takes the time light needs from the place of loss to the successor. | stands | GameDesign.md:380 (4.3 The seat of command) | - |
| D45 | 2026-12-04 | economy-and-supply | Two goods, a trophy cargo, no money; flat upkeep, capped stores with a reserve; goods move only by convoy. | stands | GameDesign.md:565 (6.1 Resources) | - |
| D46 | 2026-12-04 | other-empires | One open neighbourhood takes every newcomer; the world grows on the clock too; the first public universe is a test. | stands | GameDesign.md:741 (7.4 Persistence and population) | - |
| D47 | 2026-12-04 | other-empires | Game-run opponents are built in three stages on one autopilot: raiders and traders, settlers, rulers that plan. | stands | GameDesign.md:774 (7.5 AI empires) | - |
| D48 | 2026-12-04 | progression-and-winning | Honours measure what was done within the age and grant nothing; dormancy is hidden; news coarsens with age. | stands | GameDesign.md:808 (7.6 Winning) | - |
| D49 | 2026-12-04 | screens-and-words | The mockup guides the look only; the screen is lists and two clocks, four track states, no uncomputed number. | amended by D58, D78, D79, D81 | GameDesign.md:281 (4.2 The screen) | - |
| D50 | 2026-12-04 | first-session | The first session leaves three things in flight and one standing answer; build queue, slow first situation, "next news". | provisional: until a first session is built and played | GameDesign.md:71 (2.2 The first day) | - |
| D51 | 2026-12-04 | governors-and-colonies | A rule of scale; anything with a clock is reported at once; governors' requests arrive as drafted operations; one autopilot. | stands | GameDesign.md:526 (5.3 Regions and governors) | - |
| D52 | 2026-12-04 | information-and-fog | A burning force shows its size within a band; the price of surprise is shown to both sides. | stands | GameDesign.md:264 (4.1 Two kinds of fog) | - |
| D53 | 2026-12-04 | plan-and-gates | The first playable is built directly as the MVP application, with no paper stage and no console stage. | stands | GameDesign.md:867 (9. Risks and the first playable) | - |
| D54 | 2026-12-04 | fighting-and-loss | A guard that would lose is taken inside the walls, not destroyed, and is lost only with its settlement. | provisional: until the scripted nights of MvpPlan S4.11 are run | GameDesign.md:660 (7.2 The night) | - |
| D55 | 2026-12-04 | command-and-doctrine | A conditional standing answer is a condition inside the response plus one accepted-odds value per region. | provisional: until the playtest (stage 7, superseded by D183) | GameDesign.md:445 (5.1 Doctrine) | - |
| D56 | 2026-12-04 | command-and-doctrine | Relief is offered as two answers: at once, and when the clock starts. | stands | GameDesign.md:467 (5.1 Doctrine) | - |
| D57 | 2026-12-04 | command-and-doctrine | The best answer loses least for good, counted in materials: strength point 20, propellant 3 (trader sells at 4). | stands | GameDesign.md:419 (5.1 Doctrine) | - |
| D58 | 2026-12-05 | screens-and-words | Seat screens redesigned to Interface.md: one sentence first, plain names, answers that state effect and risk, drawn clocks, a drill. | superseded by D117 | GameDesign.md:316 (4.2 The screen) | - |
| D59 | 2026-12-05 | map-and-look | The map is drawn tilted about 35°, orthographic, with a Flat option; real height comes after G1. | amended by D186, D200 | GameDesign.md:350 (4.2 The screen) | - |
| D60 | 2026-12-05 | information-and-fog | Every region's daily stores summary goes to every seat; an unheard possible siege reads "Watch: no siege heard". | stands | GameDesign.md:512 (5.3 Regions and governors) | - |
| D61 | 2026-12-05 | fighting-and-loss | The buy-off price doubles with each earlier payment to the same raider base; every buy-off is charged. | stands | log only | - |
| D62 | 2026-12-05 | fighting-and-loss | A second raid arriving inside a running 72-hour siege clock joins that siege; one sack serves both. | stands | log only | - |
| D63 | 2026-12-05 | fighting-and-loss | The buy-off's first price is a share of what the raider could sack there, with D61's rise on top. | amended by D75, D76 | log only | - |
| D64 | 2026-12-06 | map-and-look | Brighter steel-blue military dashboard, spherical planet art, and signals and moving ships visible on the map by default. | superseded by D117 | log only | ADR-025 |
| D65 | 2026-12-06 | map-and-look | Finish the native redesign: readable planets, local and system framing, route selection, consistent materials, compact Regions, category-based standing orders. | superseded by D117 | log only | ADR-026 |
| D66 | 2026-12-06 | hints-and-tutorial | A tutorial replaces the drill: about 15 minutes in four or five chapters, on a small world of its own. | amended by D87, D174 | GameDesign.md:90 (2.2 The first day) | - |
| D67 | 2026-12-06 | hints-and-tutorial | The adviser is the ruler's chamberlain aboard the court ship, sharing the ruler's delay; later the voice of hints. | stands | GameDesign.md:102 (2.2 The first day) | - |
| D68 | 2026-12-06 | plan-and-gates | The tutorial comes before G1's play half, which moves back by one stage of work. | amended by D87 | GameDesign.md:883 (9. Risks and the first playable) | - |
| D69 | 2026-12-06 | hints-and-tutorial | The tutorial is an exercise run by the chamberlain Ines Calder on its own holding: Larch, Skerry and Gall. | amended by D87 | GameDesign.md:106 (2.2 The first day) | - |
| D70 | 2026-12-06 | hints-and-tutorial | One stretch of real time per tutorial chapter: 20 seconds of a signal crossing; all other waits are labelled jumps. | amended by D87 | GameDesign.md:108 (2.2 The first day) | - |
| D71 | 2026-12-06 | hints-and-tutorial | The tutorial's staged failure is met only by choice; others get a "What if" card; the chamberlain never steers. | amended by D87 | GameDesign.md:110 (2.2 The first day) | - |
| D72 | 2026-12-06 | first-session | The real run's first step points the Home array at Vesper; until plain orders exist, a "Scout them" standing order. | amended by D87 | GameDesign.md:112 (2.2 The first day) | - |
| D73 | 2026-12-06 | hints-and-tutorial | The tutorial's first chapter is required at first launch, with "Leave the exercise" always shown; the rest is skippable. | amended by D87 | GameDesign.md:114 (2.2 The first day) | - |
| D74 | 2026-12-06 | hints-and-tutorial | The tutorial's last chapter pauses the real run at its start; the clock starts when the player takes the seat. | amended by D87 | GameDesign.md:116 (2.2 The first day) | - |
| D75 | 2026-12-06 | fighting-and-loss | The buy-off's first price is the larger of 20 materials and a 50% share of the loot. | amended by D76 | log only | - |
| D76 | 2026-12-06 | fighting-and-loss | A buy-off is paid in kind from the stores the raider would loot, never below a store's reserve. | stands | log only | - |
| D77 | 2026-12-06 | fighting-and-loss | After G1's rerun, Buy them off at 85.6% is accepted as the usual answer; the loot share stays 50%. | stands | log only | - |
| D78 | 2026-12-07 | identity | The overhaul covers the start and the interaction: the run begins as one small outpost and grows. | stands | Overhaul.md:29 (2.1 Scope and reference) | - |
| D79 | 2026-12-07 | screens-and-words | The interaction follows two 4X references: a system map with a screen per colony, and a base builder. | stands | Overhaul.md:33 (2.1 Scope and reference) | - |
| D80 | 2026-12-07 | identity | Short visits are the one commitment held hard; fact ages, standing orders leading and touch-first were open to trade. | stands | Overhaul.md:43 (2.2 What is kept) | - |
| D81 | 2026-12-07 | information-and-fog | Light delay stays a rule and is shown visually: near places live, far ones as last reported, age-stamped and fading. | stands | Overhaul.md:47 (2.2 What is kept) | - |
| D82 | 2026-12-07 | governors-and-colonies | Home base and near colonies are run by hand; a far colony goes to a governor with a build plan. | stands | Overhaul.md:65 (2.3 Growth) | - |
| D83 | 2026-12-07 | screens-and-words | Touch-first stays: Windows-on-ARM tablets first; views are designed for fingers and work with a mouse. | stands | Overhaul.md:59 (2.2 What is kept) | - |
| D84 | 2026-12-07 | progression-and-winning | Progression is module levels plus a research list of about 10 to 20 items, with one research queue. | stands | Overhaul.md:77 (2.3 Growth) | - |
| D85 | 2026-12-07 | screens-and-words | The home body has a fixed set of build sites, more unlocking as Command grows; tap a site to build. | stands | Overhaul.md:141 (2.4 The base, the map and the rail) | - |
| D86 | 2026-12-07 | plan-and-gates | A new game starts at an outpost; the Arden month-3 scenario stays for testing the rules and as reference. | stands | Overhaul.md:232 (2.7 Today's build, and the work in flight) | - |
| D87 | 2026-12-07 | plan-and-gates | The tutorial build and G1's play half are on hold; nothing new is built on today's screens. | stands | Overhaul.md:234 (2.7 Today's build, and the work in flight) | - |
| D88 | 2026-12-07 | progression-and-winning | Every research item is an unlock the player then decides with; no percentage items. | stands | Overhaul.md:81 (2.3 Growth) | - |
| D89 | 2026-12-07 | progression-and-winning | Research happens at home, in a Lab module, live, with its queue set by hand there. | stands | Overhaul.md:89 (2.3 Growth) | - |
| D90 | 2026-12-07 | governors-and-colonies | Near becomes far at the bound group: founding in another group needs a researched governor's charter, and is governed. | stands | Overhaul.md:71 (2.3 Growth) | - |
| D91 | 2026-12-07 | screens-and-words | The game opens on the home base view, and on the system map once a far colony is held. | stands | Overhaul.md:145 (2.4 The base, the map and the rail) | - |
| D92 | 2026-12-07 | screens-and-words | An event rail of cards along the open view's edge replaces the Briefing; a card jumps to its place. | amended by D208 | Overhaul.md:149 (2.4 The base, the map and the rail) | - |
| D93 | 2026-12-07 | information-and-fog | A far base is drawn as last reported, age-stamped and losing colour; unreported parts are outlines marked "not heard since". | stands | Overhaul.md:53 (2.2 What is kept) | - |
| D94 | 2026-12-07 | first-session | Run begins on a home-group moon at Command 1 with six sites, three built: Command, Mine 1, Ice works 1. | stands | Overhaul.md:177 (2.5 The first session) | - |
| D95 | 2026-12-07 | visit-and-pacing | Build times grow slowly and steeply: level 1 takes minutes, the top levels days; the queue carries more growth. | stands | Overhaul.md:183 (2.5 The first session) | - |
| D96 | 2026-12-07 | progression-and-winning | The governor's charter can be researched by the end of week 1, handing the near game to the far. | stands | Overhaul.md:189 (2.5 The first session) | - |
| D97 | 2026-12-07 | economy-and-supply | The outpost has ten module kinds: Command, Mine, Ice works, Depot, Shipyard, Array, Lab, Defences, Dock and Habitat. | stands | Overhaul.md:2226 (3. The outpost's modules) | - |
| D98 | 2026-12-07 | economy-and-supply | Habitat is a staffing cap, not a good; population is never stockpiled, spent, shipped or lost. | stands | Overhaul.md:2241 (3. The outpost's modules) | - |
| D99 | 2026-12-07 | universe-and-movement | The universe stays one star system; the system map is the strategic view, bound groups standing for a galaxy's stars. | stands | Overhaul.md:37 (2.1 Scope and reference) | - |
| D100 | 2026-12-07 | screens-and-words | Tapping a body on the system map zooms into its planet screen; back zooms out. | amended by D165, D177 | Overhaul.md:155 (2.4 The base, the map and the rail) | - |
| D101 | 2026-12-07 | governors-and-colonies | On a governed far colony's planet screen the player sets only the governor's plan and priorities, sent at light speed. | stands | Overhaul.md:161 (2.4 The base, the map and the rail) | - |
| D102 | 2026-12-07 | screens-and-words | The planet screen draws the body large, build sites round its rim and on its surface; portrait and landscape. | stands | Overhaul.md:165 (2.4 The base, the map and the rail) | - |
| D103 | 2026-12-07 | screens-and-words | The event rail is a right-edge column in landscape, and a bottom strip on a phone or portrait tablet. | stands | Overhaul.md:169 (2.4 The base, the map and the rail) | - |
| D104 | 2026-12-07 | map-and-look | The overhaul's mockups set direction for look and structure; they stay illustrative, their figures placeholders. | stands | Overhaul.md:218 (2.6 The mockups and the working names) | - |
| D105 | 2026-12-07 | information-and-fog | Contacts on the overhaul's map keep the four track states; no cone of probability. | stands | Overhaul.md:57 (2.2 What is kept) | - |
| D106 | 2026-12-07 | first-session | No research until a Lab stands; the rail's first decision is what to build on the three free sites. | amended by D182 | Overhaul.md:193 (2.5 The first session) | - |
| D107 | 2026-12-07 | screens-and-words | Working names: star Valen; home group Hollin with moons Cradle and Veil; far group Tessaly; unclaimed Marrow. | amended by D144, D185, D193, D195 | Overhaul.md:220 (2.6 The mockups and the working names) | - |
| D108 | 2026-12-07 | progression-and-winning | The research tree has four short branches, Reach, Sight, Drive and Guard, about 14 unlocks in the player's order. | stands | Overhaul.md:93 (2.3 Growth) | - |
| D109 | 2026-12-07 | progression-and-winning | Research ends: once the tree is done the Lab can be torn down; no endless research. | stands | Overhaul.md:104 (2.3 Growth) | - |
| D110 | 2026-12-07 | governors-and-colonies | The governor's plan has three parts: a dial, a supply rule and one named project. | amended by D112 | Overhaul.md:110 (2.3 Growth) | - |
| D111 | 2026-12-07 | governors-and-colonies | A governor has a temperament, cautious, steady or bold, chosen at the charter: a preset of doctrine defaults. | stands | Overhaul.md:116 (2.3 Growth) | - |
| D112 | 2026-12-07 | governors-and-colonies | The governor's dial is grow or arm; the supply rule alone says what leaves; no "ship" setting. | stands | Overhaul.md:120 (2.3 Growth) | - |
| D113 | 2026-12-07 | governors-and-colonies | A governor is replaced by sending a new one from home by ship; the old one stays until then. | stands | Overhaul.md:126 (2.3 Growth) | - |
| D114 | 2026-12-07 | governors-and-colonies | A governor may ask, as a drafted operation, for reinforcements, goods, a change of project or leave to found. | stands | Overhaul.md:130 (2.3 Growth) | - |
| D115 | 2026-12-07 | plan-and-gates | The overhaul's first playable has two gated stages: A, the first week at home; B, through the charter. | stands | Overhaul.md:238 (2.8 The first playable) | - |
| D116 | 2026-12-07 | plan-and-gates | Gate G0: players return 5 of 7 days unasked, visits hold steady, a newcomer finishes the first session on hints. | amended by D237 | Overhaul.md:247 (2.8 The first playable) | - |
| D117 | 2026-12-07 | plan-and-gates | The list screens, drill and dashboard capture stay until A's base view and rail play, then retire together. | amended by D138 | Overhaul.md:254 (2.8 The first playable) | - |
| D118 | 2026-12-07 | hints-and-tutorial | Stage A teaches through the chamberlain's first-encounter hints as rail cards: first build, research, old light, threat. | stands | Overhaul.md:258 (2.8 The first playable) | - |
| D119 | 2026-12-07 | plan-and-gates | G0 is played by the owner and at least one newcomer; the unaided first session is judged on the newcomer. | amended by D237 | Overhaul.md:262 (2.8 The first playable) | - |
| D120 | 2026-12-07 | visit-and-pacing | A stream of optional, quick, expiring opportunities fills the quiet visits: survey finds, trader's offers, derelicts, bodies to claim. | amended by D262 | Overhaul.md:272 (2.9 The tuning's findings) | - |
| D121 | 2026-12-07 | visit-and-pacing | Attendance does not pay, and that is accepted: two visits a day is enough; more are for pleasure. | stands | Overhaul.md:282 (2.9 The tuning's findings) | - |
| D122 | 2026-12-07 | fighting-and-loss | The day-3 contact is a scout weaker than one guard ship; the first raid that hurts comes in week 2. | amended by D134 | Overhaul.md:291 (2.9 The tuning's findings) | - |
| D123 | 2026-12-07 | economy-and-supply | Scale is retuned in B, not now: A's figures stand; strength's price or the Mine curve is set then. | stands | Overhaul.md:299 (2.9 The tuning's findings) | - |
| D124 | 2026-12-07 | plan-and-gates | Stage A's plan is adopted: tasks SA.1 to SA.10 of MvpPlan.md 2.1, then gate G0. | stands | Overhaul.md:311 (2.10 Stage A's plan, the trader, builds, and the stores) | - |
| D125 | 2026-12-07 | economy-and-supply | In stage A a trader's offer brings a visible trader's ship to Cradle; goods change hands when it docks. | stands | Overhaul.md:313 (2.10 Stage A's plan, the trader, builds, and the stores) | - |
| D126 | 2026-12-07 | economy-and-supply | A build is paid when ordered and can be cancelled: full refund while waiting, half once under way. | stands | Overhaul.md:322 (2.10 Stage A's plan, the trader, builds, and the stores) | - |
| D127 | 2026-12-07 | economy-and-supply | In stage A, output above a store's limit is lost, and the rail warns when a store is full. | stands | Overhaul.md:329 (2.10 Stage A's plan, the trader, builds, and the stores) | - |
| D128 | 2026-12-07 | first-session | The start's stores sit below Command's limit: 100 materials and 40 propellant against limits of 150 and 60. | stands | Overhaul.md:333 (2.10 Stage A's plan, the trader, builds, and the stores) | - |
| D129 | 2026-12-07 | tools-and-process | Fix the model first: its in-person answer cancels builds to fund defence; retune only if the scout still wins. | stands | Overhaul.md:346 (2.11 Answering the first raids) | - |
| D130 | 2026-12-07 | economy-and-supply | The guard ship costs materials only: 30 materials and no propellant. | stands | Overhaul.md:348 (2.11 Answering the first raids) | - |

## Notes

- D12 (`amended by D42`): "Restated by D42" is read as amended; so are D16 ("restated with D46") and D19 ("the stages are set by D47").
- D14 (`provisional: until a prototype has tested them`): the row gives no condition; `GameDesign.md:658` says both values "are provisional until a prototype has tested them", and the state is taken from there.
- D17 (`amended by D46`): neither row cites the other; D46's one open neighbourhood for every newcomer changes where a newcomer starts, against "in groups in fresh neighbourhoods".
- D30 (`stands`): the row says "Amended by D35, and confirmed by D53"; D53 set D35's paper and console steps aside again, so it is read as standing.
- D36 (`superseded by D183`): D183 names no decision; it supersedes the stage-7 playtest these choices were for, and its adversarial raid plan (`MvpPlan.md:790`). "Others play" lives on in D119.
- D37 (`stands?`): D195 makes flights between Cradle and Veil depend on the date, against rigid groups with listed journey times; neither row cites the other, and D195 speaks only of Valen's home group.
- D40 (`provisional: until the playtest (stage 7, superseded by D183)`): its test, the stage-7 playtest, is superseded by D183, which drops "one action in five"; nothing says what now ends the provisional state. D55 is the same.
- D54 (`provisional: until the scripted nights of MvpPlan S4.11 are run`): `MvpPlan.md:745` records the owner's decisions on the first scripted nights, 5 December, yet nothing lifts the provisional state. `MvpPlan.md:558` also calls D56 provisional; its row does not.
- D58 (`superseded by D117`): the row says provisional until the first-time test; D117 (SA.9, 8 December) retired the screens it specifies, so it is read as superseded. `Interface.md:13` keeps its rules of plain wording and sizes.
- D59 (`amended by D186, D200`): uncited. D186 removes the Flat switch, and D200's perspective camera, which tilts and turns, replaces the fixed 35° orthographic view; real height after G1 is not withdrawn.
- D64 (`superseded by D117`): uncited. D117 retired the screens the dashboard dressed; ADR-025 says its materials and colours lived on in the interface kit. D65 is the same, by ADR-026.
- D66 (`amended by D87, D174`): the vocabulary has no "on hold"; `GameDesign.md:118` files the hold of D66 to D74 as "Amended (D87)", so D66 and D68 to D74 are written that way. D67 stands: D118 uses it.
- D101 (`stands`): D255, a leader's reading, lets the seat build ships at a governed colony; it is counted as a reading, not an amendment, as are D250 on D93, D156 on D111, D168 on D116 and D121 on D10.
- D116 (`amended by D237`): uncited. D237 names only D183, but it holds G0's newcomer condition for one combined test with G1B through day 28. D119 is the same.
- D122 (`amended by D134`): uncited. D134 gives the day-3 scout one point of strength, not half, so "weaker than one guard ship" no longer holds as worded.
