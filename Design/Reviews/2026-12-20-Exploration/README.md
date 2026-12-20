# Vector:Zero — Expert game design review

20 December 2026 · Reviewed at `757bfea4` · Design assessment for the owner

**Make the player's ambitions the driving force of the game.** The next challenge is giving players stronger reasons to care about what happens in Valen while they are away.

Read the companion [exploration and discovery design](ExplorationAndDiscovery.md) for the first three records, their playable choices, screen text, delivery rules and test plan. Both documents are proposals. No change to a gate, a decision or the live plan is implied.

## 1. Verdict

The most interesting thing about *Vector:Zero* is that you can make a decision today and discover tomorrow whether you were a good ruler. That creates room for anticipation, uncertainty, regret, pride and personal stories.

The game currently gives the player more reasons to check what happened than reasons to become invested in what might happen next. Collecting finished research is routine. Finding out whether the only available guard you sent arrived in time to protect your colony is compelling.

| Area | Judgment out of 10 | Assessment |
|---|---:|---|
| Originality | 9 | Ruling through delayed information is distinctive. |
| Strategic potential | 9 | Distance, delegation and logistics could create exceptional decisions. |
| Opening | 8 | The abandoned station gives the game a compelling beginning. |
| Current strategic depth | 6 | Several systems have little influence on each other yet. |
| Exploration and discovery | 5 | The universe promises considerably more than the player can currently discover. |
| Meaningful decisions | 6 | Requests drive much of the middle game. |
| Emotional attachment | 5 | Players own infrastructure but have few personal reasons to care about it. |
| Long-term engagement | 4 | A purpose beyond the first colony has yet to be established in play. |
| Visual identity | 8 | The station and system map provide a strong foundation. |
| Overall potential | **9** | There is a distinctive game here worth developing. |

These scores express design judgment. They measure no player's satisfaction. I read the current design, plan, implementation decisions, software previews, pacing models and previous reviews, and checked selected code for requests, offers and expedition shortages. I did not play a real-time campaign. I found no completed independent newcomer run for these gates. The model plays a particular expert strategy. Its frequencies cannot tell us how many people will enjoy the game.

## 2. The first 28 days

| Visit | What the ruler wants and risks | What draws the ruler back | Predicted interest |
|---|---|---|---|
| First sitting | Restore Cradle, choose scarce building sites, launch a survey and set standing orders. Following hints can crowd out personal aims. | What is at Veil? | High |
| First return | Read the survey and decide where to commit the ship. A bare list of sites may disappoint. | What is farther out? | High |
| Days 3–7 | Prepare for the scout. Defence costs construction time or a ship. | Will the standing order work? Why is that ship using an expedition call sign? | Very high |
| Days 8–14 | Choose between charter research, domestic investment and fuel for the expedition. | Can I leave sooner? | Moderate |
| Days 15–21 | Commit cargo and a settler for a flight and founding that take days. | What will the new governor inherit? | Moderate |
| Days 22–28 | Choose a project and defend Marrow. A player who misses a request risks a sack. | Will my priorities hold up under pressure? | High potential |
| Day 29 onward | Decide what to do with two settlements. The run continues beyond the designed gate. | No reliable next ambition yet. | Low |

See [Stage A §2.5](../../Game/Stage-A.md), [Stage B §2.12](../../Game/Stage-B.md), [the model, §3.1](../../Game/Outpost-Modules.md) and [After Stage B](../../Game/After-Stage-B.md). Dates describe the scenario and model, not a prescribed schedule.

### Protect the opening

[The arrival](../../Mockups/Arrival/phone.png) makes the outpost a place with a history. Someone built it. Something happened to them. The player brings it back to life. Then the scout answers with the call sign of a ship belonging to the missing expedition. This mystery could be worth more than another dozen research items. The current gap is the player's ability to investigate it.

The [station design, §5](../../Game/Station.md) identifies the film's dark ship as the first investigation. That detail improves on the initial review's example of finding the first wreck at Veil. The companion proposal uses the wreck at Cradle and keeps the choice at Veil.

### Week two is the greatest immediate risk

In the Stage B model the rushed charter arrives on day 8 and the balanced one around day 11. Rushing fails to secure an earlier founding consistently. The settler waits **2 days 8 hours to 9 days 8 hours** after the charter, largely for propellant. Marrow is founded between days 19 and 23. In the normal pattern the rushed economy produces three propellant a day at the charter against five for the balanced one.

Sacrificing production to advance research can be an excellent strategic mistake if the player understands the bargain. Today the expedition shortage card becomes available once the settler is docked. Give the player a chance to anticipate the cost while choosing the research and construction priorities. See [the shortage calculation](../../../CommonLogic/ChamberlainHint.h) and [C-03](../../Plan.md).

## 3. Two ways to defend Marrow

Suppose the governor reports the incoming strength-one raid, Marrow lacks a shield, a guard is docked at Cradle and the colony can afford a shield. Both rulers know the report's age. Neither knows the outcome. This is a paper comparison using [Stage B, D147 and D150 as amended by D213](../../Game/Stage-B.md), [the module and ship tables](../../Game/Outpost-Modules.md), [the raid fixture](../../ADR/ADR-058-The-Raid-On-The-Colony-And-The-Retune-Of-Scale.md) and [the request cards](../../ADR/ADR-062-The-Request-Cards.md).

| | The industrialist | The interventionist |
|---|---|---|
| Order | Make Shield 1 the governor's project. | Send the docked guard. |
| Immediate price | Two materials and construction time at Marrow. | A guard unavailable at home and about 2.1 propellant for the outward flight. |
| What can go wrong | Stores, queued work or a late order delay completion. | The guard arrives after the fighting starts. |
| What to look for | Plan confirmation, then local defences and the outcome. One shield can hold at the cost of its level. | Departure, arrival and the outcome. A guard arriving in time can hold. |
| Next choice | Rebuild or resume economic growth. | Leave a garrison or send the guard back. |

The local solution is attractive. Shield 1 needs no research or site. Replacing a guard costs 30 materials. A project worth preserving or a second job for the guard would make the commitment more interesting. Report what actually became known. The current raid card cannot identify every combatant. See [D293](../../Game/Stage-A.md) and A-08/A-15.

The raid launches at 10:00 on day 24 and lands around 22:38 on day 26. Subtract roughly 53 hours of guard flight from 60 hours 38 minutes and there are **about seven and a half hours at most** to launch for a pre-emptive arrival, before detection, communication and orbital variation. A morning-and-evening visitor can miss that window. Relief after arrival is a separate possibility.

| Absence in the December model probe | Colonies sacked |
|---|---:|
| None | 0 of 6 |
| Day 24 | 1 of 6 |
| Days 24 and 25 | 5 of 6 |
| Days 24 to 26 inclusive | 6 of 6 |
| Days 24 and 25 with the proposed twelve-hour governor response | 0 of 6 |

With two days away, the guard can no longer arrive before the raid and the player has little time to finish local work on return. The [December probe](../2026-12-14/Challenge/Figures.md) measured sacks, not permanent elimination. The [governor](../../../GameLogic/Governor.cpp) drafts the new project. Asking does not itself approve it. A-01 would protect absences in this model. The next question is what judgment remains if the governor saves everyone. Try making the cost reflect the ruler's priorities, such as interrupting an industrial project to protect the colony. Keep D267 intact through G1B.

## 4. Connect the mystery to strategy

The most exciting proposal in [Story-Arc §§3–5](../../Game/Story-Arc.md) is discovering that the raiders have been measuring the empire. Imagine finding their notes on your own conduct.

> **Recovered intelligence — Cradle**  
> Local fortification completed before arrival.  
> Reinforcement from neighbouring settlement absent.  
> Payment refused.

This is illustrative copy. A personalized version would require evidence of what the enemy actually observed. It belongs much later. It could turn a choice made weeks earlier into a revelation and give a solo ruler a memorable adversary. Preserve the distinction between what the ruler can discover now and what the author knows.

## 5. Three ranked improvements

### 1. Let the player plan the expedition

**High expected impact, high confidence, low to medium effort.** Extend C-03 and D286. While choosing the charter, let the player inspect the settler, survey, cargo, reserves and flight requirements. Once the ship is ready, show the actual shortage. The ruler can then expand Ice works, buy from a trader or defer consumption. Keep uncertain dates out of the forecast. Extra information may make the first research choice harder to read. Start with an optional view.

Test the current screen first. If players can explain how to leave sooner before committing to research, spend the effort elsewhere.

### 2. Make discovery playable

**Very high potential impact, medium-high confidence, medium effort with engineering risk.** After G1B, try three linked discoveries from A-05. At Veil, compare investigating a trace from the expedition with sending the same ship onward to Marrow. Waiting or building another ship carries a real cost. Give knowledge without a permanent bonus. The danger is interrupting a working opening or teaching players to obey another checklist.

Watch whether a player chooses the detour unaided, remembers why and returns to follow the evidence. The [companion design](ExplorationAndDiscovery.md) specifies the smallest experiment and the new local ship action it needs.

### 3. Remove offers that do nothing

**Medium-high impact, high confidence, low effort for removal.** The [earlier review, F2-02](../2026-12-14/ConsolidatedReview.md) found 53 of 108 offers had no trade. C-05 separated offers from attention. A-06 remains open. Suppress research acceleration when nothing is underway. Retire ineffective claims or make useful ones into leads. Preserve trades that force economic choices. Allow quiet visits.

The [model experiment, §2](../2026-12-14/Challenge/Figures.md) increased some empty-visit counts without reducing the classified share of worthwhile visits in the normal pattern. Removing offers also changed the random draws. Try hiding the same offers on a fixed trace. Read the empty-visit count (D141, incorporating D158) alongside desired visits and self-initiated orders before concluding the change helped.

## 6. What follows day 28?

| | Raiders' base | Tessaly Reach |
|---|---|---|
| Motive | Investigation, revenge, security | Exploration and expansion |
| New play | Planning an offensive operation | Governing across a much longer journey |
| Payoff | Discover who the raiders are | Discover where they come from |
| Risk | Conventional combat | Repeating Marrow with longer waits |

My provisional preference is the base first, then Tessaly. The base lets the ruler take the initiative and pays off the opening. In [the headless Tessaly experiment, question 18](../../Playtests/Rules1-Checks.md) switching light delay on and off moved a request but changed no answer under the tested policies. The sample was thin and colony outcomes were not compared. Distance still needs to demonstrate strategic value.

Keep the choice open until G1B. Weigh the unprompted answer, changes at Marrow during the raid and week-four visits with a decision beyond an offer, as [D268](../../Game/After-Stage-B.md) asks. If the raid feels routine and players name Tessaly, follow that curiosity. If they name neither, find out what they wanted before committing to either.

## 7. Development order and first test

1. **Next work session.** Start [C-12](../../Playtests/C12-RunSheet.md) on the finished build, on x64 and the ARM64 tablet. Record the owner's checks on day 0. Fix important issues before C-13, find the newcomer and cut the build.
2. **G0 and G1B.** Keep one unchanged build and one continuous run. Apply [MvpPlan §15](../../MvpPlan.md) and [Plan §5](../../Plan.md). Preserve the unaided opening, return measures, day-four visit-length check, D141's empty-visit measure and founding by day 28.
3. **After the gates.** Reassess absence and governor behaviour first, then expedition planning, ineffective offers, the smallest chronicle and connected discoveries, the first player-directed operation and the chosen next destination. Respect the dependencies in A-02 to A-06 and S-01 to S-04.
4. **Defer** additional factions, multiple governed colonies, complex diplomacy, a larger technology tree, recurring raids and further major graphical expansion until there is evidence of an ambition they would serve.

**The central test is whether players form plans the game never assigned.** Start a newcomer at the arrival with only the game's hints. Observe what they inspect, what they leave unfinished, which reports they anticipate and whether they can explain setbacks. Compare the visit answers with the origin of orders and the record of events as the seat heard them. Keep the first debrief questions in their proper places.

- At G0 ask “What did you want to find out?”
- At G1B ask the newcomer “What will you do next week?” before naming either destination.

| What emerges | Recommended response |
|---|---|
| Players describe investigations and personal objectives. | Expand those and preserve the pace. |
| They understand the game but mostly describe waiting. | Prioritize exploration and expedition planning. |
| They return but forget why they made decisions. | Prioritize consequences, reports and the chronicle. |
| They check frequently to avoid punishment. | Resolve delegation and absence before adding threats. |
| They cannot name a next ambition. | Reconsider progression before expanding content. |

These observations add no pass criteria. The strongest case against my diagnosis is that the station, map, standing orders and new reports may already create more attachment than the older model can represent. The December review preceded completed work on flight news, survey results, siege visibility, useful research choices and the opening. A newcomer who voluntarily develops plans and recalls their consequences would change my priorities.

**The experience to aim for**

At the end of the evening the player wonders what the survey ship will find, whether the governor understood and whether sending the only guard away was wise.
