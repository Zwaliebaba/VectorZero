# Vector:Zero design review — UX/UI and Human Factors Designer

Reviewer: Agent 07 — UX/UI and Human Factors Designer. Reviewed commit abe29a5 (main). Phase 1 independent review, written without sight of any other specialist's findings.

**Basis.** Both mockups were opened at full size and in enlarged crops: the current `Mockups/VECTOR_ZERO Command Console.webp` and the removed first one, cited as history only. Both are 1672 × 941 pixels. Positions are measured in mockup pixels; counts are mine and may be off by a few. Each finding is labelled **confirmed problem**, **hypothesis** or **preference**. No playtest data exists and none is implied.

## 1. Verdict in brief

The interface has the right primitives and the wrong picture. The primitives are in the documents: provenance on every report, an order that states its earliest confirmation before it is sent, a map of beliefs with a bound that cannot lie, and a build rule that keeps the truth out of the client (MvpPlan 2.5, 2.9). The picture is a desk-sized console that contradicts those documents in eleven places, fails the plan's own 9 mm rule on ten of twelve kinds of control on the stated target device, gets its own earliest-confirmation arithmetic wrong, and still shows the one case in which the delay does not matter. The second mockup answered two and a half of the six review points in GameDesign 4.2, and it did so by addition: the numbers on screen went from 43 to 81. Nothing drawn or specified shows the game's signature moment: a report hours old, an answer already given by doctrine, and news still in flight. Two structural risks follow from the screens themselves. The interface is an inbox by construction (H1), and the player's own absence, about 3.3 hours on average, hides every light delay shorter than that (H2). My main recommendation is to build a smaller interface first: four list-based screens organised by what the player can still do, with two clocks ("there" and "here") as the game's visual signature, and the free-zoom map and the graphical timeline after the loop has been played.

## 2. Strongest aspects

1. **Provenance on every report** (GameDesign 4.2; MvpPlan 2.9). Observed, received and source are the right three facts. They need a better presentation, not replacement.
2. **The cost in time is known before the order is sent.** `Draft` returns arrival, completion and earliest confirmation (MvpPlan S3.3). GameDesign 4.2 point 3 is right that this last figure is the one unique to this game. It is also the design's best device for anticipation (H6).
3. **The truth/belief boundary is enforced by the build** (MvpPlan 2.5, S3.5), and the player's own ships are beliefs too. A dishonest screen becomes impossible, not merely discouraged.
4. **The circle of possibility** (MvpPlan 2.5) is exact, cheap and explainable in a sentence. As far as I know it is the same idea as the furthest-on circle that naval search practice draws round a last known position.
5. **Responses and standing answers are one system** (D7, 4.4). One widget serves the decision panel and the doctrine cell.
6. **A fixed catalogue of three answers needs no text entry.** A hand-built kit with no caret, selection, input method or on-screen keyboard is a large saving. It deserves to be stated as a principle before a naming or chat feature erodes it.
7. **"Exposed" before, the last transmission after** (D11). Risk shown beforehand and the story told afterwards is the contract that makes an unseen loss fair.
8. **One pointer path, sizes in millimetres, the tablet from stage 2** (MvpPlan 2.8, 2.9, 14), and the plan's own admission that the interface is the largest piece.

## 3. Significant weaknesses

What is on the main screen, by my count:

| Measure | First mockup | Current mockup |
|---|---|---|
| Numeric values | 43 | 81 |
| Of these, percentages or probabilities | 4 | 12 |
| Digest cards, and lines of text in each | 3 cards of 2 lines, one opened below | 5 cards of 5–6 lines, all open |
| Words | not counted | about 465 |
| Glyphs | not counted | about 2,700 |
| Labelled elements | not counted | about 165 |
| Ways of writing a time | not counted | at least 8 |
| Hues that carry meaning | not counted | 6, plus white and grey |

**UX-1 — The only interface artefact contradicts the documents in eleven places. Confirmed problem.** (GameDesign 4.2; MvpPlan 2.2, 2.5, 2.9, 2.10; D9, D21, D22, D27, D28.)

| The mockup shows | The documents say |
|---|---|
| A fictional date with seconds, "2137-04-17 09:12:36" | Local clock time and weekday (MvpPlan 2.2) |
| One resource bar, no region, no age, a third resource "Transport Cap." | One pool per region, shown with its age; materials and propellant only (D21; MvpPlan 2.9, 9) |
| "Hostile Contact"; the first mockup "Military (prob. 0.72)" | A sighting does not say whose it is (D27); the situation is "Unknown contact" (MvpPlan 10) |
| A cone, "Uncertainty Corridor ≈ 65%", "Conf. 45–65%" | A kinematic circle of radius ½·a_max·age² (MvpPlan 2.5) |
| Tabs for Settlements, Fleets and Diplomacy | Rule through regions (D9); a `RegionPanel`; chat is out of the MVP |
| Free-form answers priced in tonnes | A fixed catalogue of five situations with three answers each, priced in the scenario's own units (MvpPlan 10) |
| A "Contingency" tab and a "(conditional)" answer | No such concept is decided (5.1 leaves thresholds open) |
| No time by which to act | An act-by moment for every situation (MvpPlan 2.10) |
| A scale bar in AU on a tilted, elliptical view | AU and light-time (MvpPlan 2.9); a flat world (D28) |
| A draft order with no thrust | Target, thrust and cost (MvpPlan 2.9; D22) |
| A 16-day timeline on a bent axis | The coming two weeks (MvpPlan 2.9) |

GameDesign 4.2 still describes and links to the deleted first image: its working title, its Solar System setting and its "Normal Time". The image in the tree is described nowhere and has no stated status. **Consequence:** whoever builds S4.7 has two sources that disagree, and the player gets whichever was open.

**UX-2 — The second mockup answered two and a half of the six review points, by adding. Confirmed problem.** (GameDesign 4.2.)

| Point | Answered? | Evidence |
|---|---|---|
| 1. It shows the easy case | No | Still 19 minutes against a threat 14 days away. The decision shown is also dominated: the convoy and its escort reach Kestrel at +6 d 17 h anyway, about a week before the predicted encounter at +14 d ± 2 d, so "do nothing" dominates the answer the mockup has selected, and it is not offered. |
| 2. No time controls | Mostly | "Normal Time" is gone. How the clock is shown is now answered twice, differently (UX-1). |
| 3. Earliest confirmation missing | Yes, wrongly | Present three times; the arithmetic does not hold (UX-3). |
| 4. One stockpile, known instantly | No | Unchanged. |
| 5. The seat is not on the map | Half | The seat is marked. The scale is still in AU only. |
| 6. Density | No, worse | Three cards became five, each fully open; the two-level digest of the first mockup, the only progressive disclosure either image had, is gone. |

**Consequence:** if each review round is answered on the same screen, the screen doubles each round.

**UX-3 — The mockup's earliest-confirmation arithmetic does not hold. Confirmed problem.** (GameDesign 4.2 point 3; MvpPlan 2.9, S3.3.)

| The mockup says | Check |
|---|---|
| Now 09:12, 17 April; delay 19 min; duration 1 d 4 h | inputs |
| "Execution ~10:36, Apr 18 (in 1d 4h)" | 09:12 + 1 d 4 h is 13:12. 10:36 is +1 d 1 h 24 m. |
| Timeline marker "Execute (+1d 4h)" | Drawn at about +17 h, to the left of the +1d line. |
| "Earliest confirmation ~19:55, Apr 19 (in 2d 10h)" | 19:55 is +2 d 10 h 43 m. The marker is drawn at about +1 d 7 h, left of the +2d line. |
| Execution to confirmation | 1 d 9 h. The light needs about 19 to 29 minutes. |
| A chain that follows from the inputs | Sent 09:12; lands 09:31; acknowledged 09:50; done 13:31 on the 18th; result known about 14:00 on the 18th, which is +1 d 4 h 48 m. |

The words are undefined too. "Execution" can mean receipt, the start or the end; "confirmation" can mean the acknowledgement or the outcome. MvpPlan 2.9 names three times and S3.3 adds the acknowledgement, so there are four, and they need four words used the same way on every screen. **Consequence:** the number unique to this game becomes the one the player trusts least.

**UX-4 — The timeline's axis is neither linear nor monotonic. Confirmed problem.** (MvpPlan 2.9.) Between its ticks the axis runs at 168, 196, 191, 65, 28 and 91 pixels a day. A window of ± 2 days round +14 d is 56 pixels before the mark and 182 after it. The convoy's "+6d 17h" sits exactly on the +6d line; the "siege window ≈ +13d → +16d" fades in from about +4.4 d. The first mockup's axis was linear, at about 47 pixels a day. It bent for a reason the plan shares: a linear strip of 14 days on a 274 mm tablet gives 19.6 mm a day and 0.8 mm an hour, so today's beats (an order lands, the acknowledgement returns) fall on top of each other. **Consequence:** lengths cannot be compared, which is the one job of a timeline.

**UX-5 — The circle of possibility is honest at every age and useful in a narrow band. The arithmetic is confirmed; the usefulness is a hypothesis.** (MvpPlan 2.5, S3.4, S3.6.) With a_max = 9.81 m/s²:

| Age of the sighting | Radius | For comparison |
|---|---|---|
| 3 s (Home) | 44 m | invisible |
| 20 min (Vesper) | 7,100 km | 7% of Vesper Works' coasting reach |
| 1 hour | 63,600 km | a sixth of the smallest gap between Oro's moons |
| 5 hours (the Pale) | 1.59 million km, 5.3 light-seconds | wider than any gap between Oro's moons; 32 times Pale Harbor's coasting reach |
| 10 hours (an order lands at the Pale) | 6.4 million km | 42% of Pale Harbor's low-burn reach |
| 1 day | 36.6 million km, 0.245 AU | a tenth of Home to Vesper |
| 5 days | 6.1 AU, 51 light-minutes | two and a half times Home to Vesper |
| 14 days | 48 AU, 6.65 light-hours | more than the distance to the Pale (36 AU) |

What that means for the map, on a 13-inch tablet whose short side is 183 mm:

| Framing | The circle is 3 mm in radius at age | It fills the screen at age |
|---|---|---|
| Home's moons, 2 million km across | 43 min | 4.0 hours |
| Home and Vesper, 3 AU across | 10.8 hours | 2.5 days |
| The whole system, 72 AU across | 2.2 days | 12.1 days |

So the circle is invisible at Home, small at Vesper, and at the Pale every track arrives already 3.2 million km wide. A raider that goes dark for the three weeks of D27's own example has an honest circle that covers the entire map well before it arrives. Two details. The predicted marker `p + v·age` ignores the thrust the sighting itself reports: a ship seen burning at 1 g that simply keeps burning is on the rim of the circle, not at its centre, so the marker is drawn where the ship is least likely to be. And if faster classes arrive (3.2, open), the bound must assume the fastest, because a sighting does not show the class. **Consequence:** an honest drawing that is either a dot or a wall teaches the player to ignore it.

**UX-6 — The game cannot compute the percentages the mockup shows. Confirmed problem.** (D27; MvpPlan 2.5, 10.) The rules contain two sources of chance: one die in a fight, and the unspecified "bad luck" that finds a dark convoy. Nothing models an opponent's intent. A "65% corridor" needs a probability distribution over another ruler's choices; "Confidence 45–65%" is a range of a probability with no stated event; "+18% interdiction risk" has no rule behind it; "Confidence 98%" on a trade offer means nothing. The cones are not consistent with any model either: in the first mockup the cone narrows towards the target, so uncertainty shrinks with time; in the second it fans away from the track drawn to Kestrel, and the "+14d" position lies nowhere near Kestrel although the timeline predicts the encounter there. **Consequence:** invented odds are read as real odds. When a "98%" fails, the player blames the game, which is the outcome D7 was chosen to avoid. To the question put to this seat: the circle is honest; the cone only looks useful; the game can compute neither the 65% nor the confidences. Section 9A says what is both honest and useful.

**UX-7 — The mockup cannot be worked by touch on the stated device; one breakpoint is not enough; one kit rule conflicts with the 9 mm rule. Confirmed by arithmetic.** (MvpPlan 2.8, 2.9; D31.)

| Device, mockup fitted to its width | One mockup pixel | A line of the mockup's body text | 9 mm in mockup pixels |
|---|---|---|---|
| 24-inch desktop | 0.32 mm | 4.4 mm | 28 |
| 14-inch laptop | 0.18 mm | 2.5 mm | 50 |
| 13-inch 3:2 tablet, 274 × 183 mm | 0.16 mm | 2.3 mm, about 5.5 pt | 55 |
| 8-inch handheld, 172 × 108 mm | 0.10 mm | 1.4 mm | 87 |

On the tablet, ten of twelve kinds of control are under 9 mm: navigation tabs 6.6 mm, filter tabs 4.3, zoom buttons 4.9, the Send button 7.2, timeline rows 5.1, the view selector 3.6, settings and help 3.9, radio buttons 2.6, the edit icon 2.6 and map markers 2.6. Only the digest cards and the answer cards pass. At a readable 10 pt the tablet holds about a third of what the mockup shows. The mockup is a 24-inch desktop screen.

The plan's single breakpoint, "narrower than about 120 mm" (2.9), classes a 7-inch handheld in landscape (155 mm) and a half-width window on a 14-inch laptop (151 mm) as wide. A readable column needs 85 to 90 mm, so three columns need about 290 mm and two need about 180 mm. "Hit testing uses the same geometry that is drawn" (2.9) cannot hold for map markers: a 3 mm diamond must either be drawn as a 9 mm blob or stay untappable. The plan sets a minimum target and no minimum text size.

**UX-8 — The interface is an inbox by construction, and the field a commander needs first is missing. Confirmed for the interface; whether the game is an inbox is H1.** (MvpPlan 2.9, 2.10; GameDesign 9, risk 1.) The visual grammar is a mail client's: a count badge, unread dots, category filters, a reading pane, a Send button. Five of the seven screens present or answer what arrived. `OrderComposer` has no stated way in, and in both mockups a draft order is the child of a report. MvpPlan 2.10 computes act-by, but `DigestScreen` is specified to show observed, received and source, and neither mockup shows a time by which the player must send. Intelligence staffs, as far as I know, call that figure the latest time information is of value; here it is the latest time an order is of value, and nobody derives it. Finally, no mockup and no specification shows a doctrine-applied report, a last transmission or a daily summary, the three reports that are this game's own. **Consequence:** the player's first question, "what needs me, and by when?", is answered by subtraction in the head.

**UX-9 — Absence hides the delay. The arithmetic is confirmed; the effect on feel is a hypothesis.** (D10, D23; MvpPlan 9, 12 question 4.) With visits at 07:00, 12:30, 19:00 and 22:30, the rhythm the removed paper playtest used for "a few times a day", the gaps are 5.5, 6.5, 3.5 and 8.5 hours. A report arriving at a random moment then waits (5.5² + 6.5² + 3.5² + 8.5²) ÷ 48 = 3.3 hours to be read. That gives three bands:

- **Round trip shorter than a visit** (one way under about 2.5 light-minutes): the answer comes back while the player watches. Home.
- **Round trip longer than a visit and shorter than the gap between visits:** the delay is invisible. The result is simply there at the next visit, exactly as it would be with no delay at all. Vesper, at 40 minutes there and back.
- **Round trip longer than the gap** (one way above about 2.5 to 4 hours): the delay costs whole visits. The Pale.

The prediction for the playtest's question 4 is that Vesper will feel like Home and only the Pale will feel different. The mockup's "Δ 29m" compounds this: it is the time in transit, not the age. What the player needs is the age now, which keeps growing while the report sits unread.

**UX-10 — "Doctrine will apply at 07:42" has one tense and no clock; the far frontier needs three tenses and two clocks. Confirmed gap.** (MvpPlan 2.10, 2.5; GameDesign 4.2 point 1.) A distant situation is in one of three states: doctrine will apply and no order can reach it; doctrine has applied and the news is in flight; doctrine applied and the player has heard. The plan words only the first, and at the Pale "07:42" is ambiguous by five hours until it says whose clock. The player's own forces need the same care: "presumed" after an order should have landed, "confirmed" after the acknowledgement. No screen has a state for news in flight.

**UX-11 — The map as planned is the costliest screen and the least suited to touch at true scale. The arithmetic is confirmed; the priority is a judgement.** (D1, D28; MvpPlan 2.9, S2.5.) Zooming from 10⁵ m to 10¹³ m is eight decades: between 13 and 27 pinches at four-fold to two-fold a pinch. At a framing that shows the Pale's orbit on a 274 mm screen, the whole Home neighbourhood is 0.05 mm wide. The mockup tilts the system into ellipses and then draws one scale bar, which in a tilted view is true along one axis only. The map takes 31% of the mockup's area and carries 8 of its 81 numbers. What a ruler needs from a strategic map is the delay and the flight time to each region, and that is one-dimensional.

**UX-12 — The doctrine grid fits three regions by five situations and little else. Confirmed for narrow screens; a hypothesis for the full game.** (MvpPlan 2.9; GameDesign 5.1, open.) At 120 mm, four columns of 30 mm cannot hold "Evacuate and scuttle" at 10 pt. Cells grow as regions times situations and the visit does not (D10). A cell has up to three truths (what I ordered, what is in force there, what has been confirmed to me), and the plan says only "shows changes still in flight". "Make standing" is one tap inside a decision; at the Pale a mistake takes 5 hours to land and 10 to confirm undone.

**UX-13 — There is no interface for the first ten minutes. Confirmed gap.** (D23; open question 13; MvpPlan 1, "Out".) At 19:00 on day one the mockup's digest, decision panel, draft order and timeline are all empty; only the map and the resource bar have anything to show. Founding, building and surveying are in none of the seven screens, and the MVP begins in month 3. Delays of 1 to 3 seconds also sit where a response reads as a slow program and not as physics. Common response-time guidance puts "instant" at about 0.1 s and unbroken flow at about 1 s.

**UX-14 — The interface's cost is understated by its own inventory. Hypothesis, from the plan's lists.** (MvpPlan 2.8, 2.9, 14; AGENTS R14.)

- The kit lists panel, label, button, toggle, list and tabs. The seven screens also need a grid, a single-choice group, a target picker, a scrolling container for content that is not a list, rows whose height depends on wrapped text, and two custom widgets, the map and the timeline.
- The mockup's main screen is about 2,700 glyphs; the S2.2 benchmark is 2,000.
- An immediate-mode screen redrawn every frame runs the GPU for hours on a battery device while nothing changes. A clock with seconds forces one redraw a second at least.
- A hand-drawn interface has no screen reader, no system text scaling and no high-contrast mode unless each is written.
- The map is built twice (S2.5, S3.6) before the loop can be played (S4.7), although the note under D30 says the loop comes before a polished map.

**UX-15 — Colour and symbol each carry too many meanings. Preference, with two confirmed slips.** Six hues is disciplined. But amber means warning, trade-off, unread and "now"; teal means own forces, selection, the primary action, confirmation and a report category; red means hostile and top priority. The bracket glyph marks the seat in teal and a threatened outpost in red. The legend says a predicted position is a white diamond and the map draws it red. There is no symbol for *unknown*, although by D27 every track starts unknown. Military symbology as I know it (APP-6) uses shape for affiliation and a dashed outline for what is anticipated and not present. The idea is worth taking; the standard is not.

## 4. Unvalidated assumptions

1. That a desk layout "collapses" into a sequence (4.2 point 6; MvpPlan 2.9). It does not reflow; the narrow layout is a different design and should be the first one.
2. That players will subtract "observed" from "now" themselves, on every card.
3. That the circle is readable at the ages the game actually produces (UX-5).
4. That a strip of two weeks is the right horizon when the rhythm of play is hours (UX-4).
5. That one person can judge the readability of a screen he designed and built (D31; GameDesign 9, risk 4). The author cannot fail to understand his own interface.
6. That delays under three seconds will read as physics (UX-13).
7. That six widgets are enough (UX-14).
8. That a 13-inch tablet is held. At that size it mostly stands or lies flat. If it is held in two hands, the thumbs reach only the lower corners, which is where the primary actions should be.
9. That the reading load fits D10. The mockup's first screen alone is about two minutes of reading.

## 5. Unintended consequences

1. Invented percentages become the thing players optimise against and then stop believing (UX-6).
2. A count badge, unread dots and closing windows are appointment mechanics. Together they pull against the second design goal even where the rules do not.
3. An honest circle that is a dot or a wall trains the player to ignore the map; in the Pale the map becomes overlapping discs.
4. A bent time axis trains wrong intuitions about how long things take, in a game about how long things take.
5. Free zoom across eight decades leaves the player in black space with nothing in view. True scale is mostly emptiness.
6. One-tap "make standing" under pressure produces doctrine nobody chose on reflection, which fires weeks later.
7. Answering review points by addition doubles the screen each round (UX-2).
8. If the newest far report is always "5 h old" and the near ones "live", the age badge becomes a constant and stops being read. Age has to change the card's form, not only a label.

## 6. Hypotheses H1–H9

**H1, the game becomes an inbox — partly confirmed: confirmed for the interface as drawn.** Evidence: UX-8, and scenario 3 below, where the reactive items use the whole visit. The seven screens hold no object that stands for the player's own intent. From this seat the interface needs a home for intent before the rules need more verbs, because the plain orders already exist (move, build, point the array, move the seat). To settle it: add one column to `Choices.csv` recording whether each action began from a report or from the player. If fewer than about one action in five is self-initiated over the fortnight, it is an inbox.

**H2, the defining mechanic arrives too late — confirmed from the documents.** D23's own timeline puts the first taste of delay in week 2, at 40 minutes. UX-9 shows that 40 minutes is far inside the 3.3 hours a report waits for the player anyway, so even that taste will not be distinguishable from having been away. In week 1 every delay is under 3 seconds, the circle is 44 m wide and "observed" equals "received": the belief machinery has nothing to show. The interface can help in four ways: show the signal travelling out and the acknowledgement returning, even at 1.3 seconds; show age as one live figure, split into "in transit" and "waiting for you" in the detail; show the regions on a ladder of light-time whose empty rungs are a visible horizon; and put old light on screen on day one through a D24 opportunity, a look through the array at something 40 light-minutes away. To settle it: the prediction about Vesper in UX-9, and a first-session test with someone who has not read the design.

**H6, waiting is not gameplay — partly confirmed; it cannot be settled from the documents.** Scenario 4 below has ten visits between sending an order and reading its outcome, and two or three of them bring a beat. Anticipation needs an unknown with a known time of reveal. Earliest confirmation is exactly that, so the design has the right device and the mockup draws it wrongly (UX-3, UX-4). The measure is cheap: the number of expected beats that land per visit, logged in `Visits.csv`. If it is under one per visit with the scenario's forces, the wait is empty and no timeline fixes it.

**Comments on others.** **H3:** a "Handled" group with a one-tap "keep or change" review is where agency returns when doctrine has acted. **H4:** a send-by time is an appointment. At Home a hard burn between Oro's moons takes 3.5 to 5.5 hours and act-by is 2 hours before arrival, so the window is 1.5 to 3.5 hours against daytime gaps of 3.5 to 6.5: checking every two hours is rewarded. The interface can stop amplifying this; it cannot remove it. **H7:** risk 4, readability, is tested by the screen's author. **H8:** true scale is a property of the simulation. The map need not be drawn to scale, which removes part of the conflict without touching D1. **H9, further inconsistencies:** the mockup against the plan (UX-1); "hit testing uses the drawn geometry" against 9 mm; the 120 mm breakpoint against handheld widths; the note under D30 against the build order (UX-14).

## 7. Scenario stress tests

### Scenario 1 — the first ten minutes (D23)

| Clock | What happens | What the screen can show |
|---|---|---|
| 19:00 | Outpost founded; sensors live, delays under 3 s | Digest, decision panel and timeline are empty; the map holds one mark |
| 19:02 | First build order | At 1.3 s nothing distinguishes it from any builder |
| 19:10 | Mine working; the survey ship leaves, due 22:45 | The first expected event |
| 19:20 | The trader's offer arrives and is accepted | The first report |

- **Knows:** everything nearby, live. **Decides:** build, survey, trade. **Risks:** nothing.
- **Enjoyable:** a busy first session with quick answers. **Frustrating:** nothing on screen says what kind of game this is; an unexplained 1.3 s pause reads as lag.
- **Supported?** D23 is decided. What there is to do at the outpost is open (question 13). A first-session interface is missing, and the MVP does not test it.
- **Change:** R8; give every screen a first-run state; land the first session on the place and later sessions on the desk.

### Scenario 3 — thirty settlements in three regions (D9's morning)

| Clock | Item | Cost |
|---|---|---|
| 07:00 | Read the desk: about ten two-line cards | 1 min |
| 07:01 | Three live Home situations, three answers each; results return in seconds | about 80 s each |
| 07:05 | One situation 20 light-minutes away; the order lands 07:25 and is acknowledged 07:45, after the visit | 90 s |
| 07:06:30 | Far summary and the governor's request; the answer lands 12:06 and is acknowledged 17:06 | 90 s |
| 07:08 | Done | 8 min |

- **Knows:** Home live; the middle region 20 minutes old; the far region as a summary 5 hours old. **Decides:** four answers and one request. **Risks:** doctrine wrong for the items never opened.
- **Enjoyable:** the empire fits on one screen. **Frustrating:** in the mockup's card format the same items are about 740 words, over three minutes of reading alone, and the visit is spent with no minute left for anything self-initiated. The "three live situations" are also the lucky case: by the windows given under H4, most Home situations close while the player is away.
- **Supported?** D9 and D10 are decided. Where summaries begin is open. The mockup's Settlements and Fleets tabs imply flat lists of thirty rows, which is the management D9 removed.
- **Change:** R2 and R5: three region rows with exceptions, handled items folded to one line per region.

### Scenario 4 — commanding a force five light-hours away

| Clock | Where | Event |
|---|---|---|
| Mon 04:00 | the Pale | Pale Harbor sights a hard burn at 1 AU, its limit. From rest at 1 g that is up to 68.6 h away; say arrival Wed 22:00. |
| Mon 09:00 | Halla | The sighting arrives. |
| Mon 12:31 | Halla | Visit. The newest sighting is 5 h old; circle 1.59 million km. Act-by Wed 20:00 there, so send by Wed 15:00. |
| Mon 12:35 | Halla | The player orders Sortie. |
| Mon 17:35 | the Pale | The order lands. The picture it was based on is 10 h old; circle 6.4 million km. |
| Mon 22:35 | Halla | The acknowledgement arrives, five minutes after the 22:30 visit; read Tue 07:00. |
| Wed, about 18:00 | the Pale | The guard meets the contact (assumed). |
| Wed 23:00 | Halla | The result arrives; read Thu 07:00. |

- **Knows:** a picture 5 hours old, and that by the time the order lands the commander's picture differs from the player's by up to 6.4 million km. **Decides:** an intent, not a position. An order that names a point in space is aimed at a blur; the catalogue's answers are the right shape and "move to a point" is not. **Risks:** the Pale Guard, strength 2.
- **Enjoyable:** a decision with weight, and a reveal with a known earliest time. **Frustrating:** ten visits pass between sending and outcome, and two or three carry any news of it.
- **Supported?** Yes in the rules (S3.3; 2.10). Missing: presumed against confirmed states, two clocks, and a preview of the delays before the seat is moved (D5).
- **Change:** R3, and the "Sent" step of wireframe 1.

### Scenario 12 — intelligence that arrives after the moment has passed

Farpoint, exposed, 5 light-hours out. The Pale's standing answers are the governor's defaults.

| There | Here | Event | State at 07:02 |
|---|---|---|---|
| Tue 02:00 | 07:00 | Contacts at 20,000 km, drives off. Closer than 2 hours, so act-by is at once: Stand to. | known |
| from 02:47 | from 07:47 | At 1 g, braking, they can have arrived. With no guard the 24-hour clock starts. | not yet heard |
| from 03:47 | from 08:47 | Act-by for an assault, one hour in: Hold. | not yet heard |
| Tue 12:05 | sent 07:05 | An order sent now lands 9 h 18 m into the siege. | the player's to send |
| | 17:05 | Earliest its result can be known. | |
| Wed 02:47 | Wed 07:47 | Earliest Farpoint can fall, and be heard to have fallen. | |

To be in time for the first answers, an order would have had to leave Halla by Monday 22:47, which is 3 h 13 m before anything was seen.

- **Knows:** one fact, five hours old, and what can be deduced from the player's own doctrine. **Decides:** not the first answer; a follow-up that lands with 14 h 42 m left (evacuate, buy them off, or leave Hold); and whether the standing answer was right. **Risks:** Farpoint, the rich one.
- **Enjoyable:** reading the past and working out the present is the game's own drama. **Frustrating:** buttons that cannot matter; not knowing whether it is already over; a card that says "Observed 02:00, Received 07:00" and leaves the rest to the player.
- **Supported?** D7 and D11 are decided, and "an order sent later replaces what was done" (2.10). The follow-up window is real: 24 h − 2 × delay is 14 h at the Pale, 6 h if the report waited through a night, and nothing beyond 12 light-hours. Missing: the three tenses of UX-10, and an offer that expired in transit.
- **Change:** wireframe 2, which is the second mockup GameDesign 4.2 point 1 asks for. Had the standing answer been "Evacuate and scuttle", the lower panel would be gone and the screen would end in the last transmission: the pure case, with nothing to decide but the doctrine.

## 8. Recommendations

Cost is S, M or L for one developer.

1. **Give the mockup a status and reconcile it.** State in 4.2 that the image is visual direction only, describe the image that is in the tree, and settle the eleven rows of UX-1. *Benefit:* one interface, not two. *Cost:* S. *Depends on:* the owner. *Validate:* S4.7 can be built from one page. *Confidence:* high.
2. **Organise the desk by what the player can still do.** Three groups: **Decide**, sorted by send-by; **Handled by doctrine**, folded to one line per region; **Optional**. Cards of two lines: what and where, then age and state. Observed, received and source move one level down. End every visit with one line: "Nothing known needs you before 19:40." No count badge. *Benefit:* the first question is answered at a glance, and the player is told when not to look. *Cost:* S; it is a sort, a grouping and a minimum over known deadlines. *Depends on:* 2.10. *Validate:* experiment 4. *Confidence:* high.
3. **One vocabulary and one component for the order chain; two clocks wherever the delay exceeds a minute.** Four words (lands, acknowledged, done, result known), one reusable strip, "there" and "here" columns, three tenses for doctrine, "presumed" until confirmed. *Benefit:* the delay becomes the thing the player reads, not a footnote. *Cost:* S to M; text and arithmetic. *Depends on:* S3.3. *Validate:* experiment 1. *Confidence:* high.
4. **Show uncertainty without invented numbers.** Keep the circle and draw it only between about 3 mm and half the view. Add a course line ("if it holds course") that uses the observed thrust, and the times derived from the bound: the earliest it can reach each settlement. Draw what was observed solid and what is predicted or presumed dashed, the player's own ships included. Call a contact Unknown until identified, and give Unknown its own symbol. Show a percentage only where the rule engine holds that number. *Benefit:* everything on the map is true and most of it is a time, which is what a decision needs. *Cost:* S to remove, M to add. *Depends on:* S3.4. *Validate:* experiment 3. *Confidence:* high on removal, medium on the band.
5. **Make the strategic view a ladder of regions by light-time; draw the map from above, with fixed framings before free zoom.** Framings: Home, Vesper, the Pale, the whole system. Give map marks a 9 mm hit area whatever their drawn size, with a chooser list when two overlap. *Benefit:* delay is always on screen; nobody is lost in empty space. *Cost:* M, and it defers the L of S2.5. *Depends on:* regions (D9). *Validate:* count taps from "the Pale" to "Halla" (target: two). *Confidence:* medium.
6. **Build narrow first and set three size classes.** One column under about 180 mm, two panes up to about 290 mm, three above. Add a minimum body text size beside the 9 mm rule; I would start at a 3.5 mm em. *Benefit:* the shipping device gets a designed layout. *Cost:* S if decided before S2.4, L afterwards. *Validate:* experiment 2. *Confidence:* high.
7. **Play the loop on four list screens before building the map and the strip** (8.2). *Benefit:* risk 1 is answered weeks sooner on the same engine and kit. This does not reopen D30: it reorders S2.5 and S3.6 behind S4.7. *Cost:* negative now; risk 4 is tested second. *Depends on:* the owner accepting that order. *Validate:* experiment 6. *Confidence:* medium.
8. **Make the delay visible in the first minute.** A pulse leaves the seat at light speed, the target answers when it lands, the acknowledgement returns. "Live" replaces a pair of identical times. The ladder shows its empty rungs. *Benefit:* the game's idea is on screen at 19:02, not in week 2. *Cost:* S to M. *Depends on:* S2.1. *Validate:* experiment 5. *Confidence:* medium; the pulse may itself read as lag.
9. **Doctrine as region columns with three truths per cell** (wireframe 3): your choice against the governor's default, a change in flight with "in force there" and "confirmed here", and a link from the cell to the last report in which it fired. Reuse the answer widget. *Benefit:* the review of doctrine, where the play of a distant ruler lives, has a place. *Cost:* M; the grid is a new widget. *Depends on:* S4.4. *Confidence:* medium.
10. **Settle five cheap things now.** Redraw on input and on events, not every frame. Keys on the desktop (arrows, 1–3, Enter, Esc). Never colour alone. A text-size setting. No text entry anywhere. *Benefit:* battery, speed for the owner's own fortnight, legibility. *Cost:* S each at the start; the first is L to retrofit. *Confidence:* high.
11. **Test wireframes on three people who have not read the design, before S4.7.** *Benefit:* the only readability evidence that does not come from the author. *Cost:* S, about an hour. *Confidence:* high.

### 8.1 Wireframes

**Wireframe 1 — one column: desk, report, answer, sent.** It is drawn 38 characters wide and at most 16 lines high, which is the tightest case: a phone's width and a landscape handheld's height. A handheld in landscape shows two steps side by side.

```
1. DESK                                      2. REPORT
+----------------------------------------+   +----------------------------------------+
| Mon 12:31              Seat: Halla     |   | < Desk    Unknown contact              |
+----------------------------------------+   |           Pale Harbor, the Pale        |
| DECIDE (2)                             |   +----------------------------------------+
| ! Unknown contact, Pale Harbor         |   | First seen Mon 04:00 there.            |
|   5 h old        send by Wed 15:00 >   |   | Latest sighting is 5 h old.            |
| ! Unknown contact, Brask               |   | Source: Pale Harbor sensor.            |
|   live           send by 14:10     >   |   |                                        |
| HANDLED BY DOCTRINE (2)                |   | One contact, burning hard, 1 AU        |
|   Vesper: V-7 went dark            >   |   | out, closing. Not identified.          |
|   Home: 1 more                     >   |   |                                        |
| OPTIONAL (1)                           |   | If it holds course:                    |
|   Lantern Line: propellant offer   >   |   |   reaches Pale Harbor   Wed 22:00      |
+----------------------------------------+   |   commander acts        Wed 20:00      |
| First deadline 14:10 (Brask)           |   |   your order must leave Wed 15:00      |
+----------------------------------------+   +----------------------------------------+
| [Desk] [Regions] [Expected] [Map]      |   | [ See on map ]  [ Choose answer ]      |
+----------------------------------------+   +----------------------------------------+

3. ANSWER                                    4. SENT
+----------------------------------------+   +----------------------------------------+
| < Report  Answer for the Pale Guard    |   | Sortie ordered        [ Cancel 5 s ]   |
+----------------------------------------+   +----------------------------------------+
| ( ) Shadow    1 point goes out to      |   | 12:35      sent                        |
|               identify; it is at risk  |   | 17:35      reaches the Pale            |
| ( ) Stand to  guard in, freighters     |   |            (presumed, no news yet)     |
|     standing  dock; output -1/4        |   | 22:35      acknowledgement here        |
| (o) Sortie    meet it away; no dug-in  |   | Wed        guard meets the contact     |
|               bonus; 2 propellant      |   | Wed 23:00  earliest result here        |
+----------------------------------------+   |                                        |
| [ ] Also make standing for the Pale    |   | Until 17:35 the Pale acts on its       |
+----------------------------------------+   | standing answer: Stand to.             |
| Sent 12:35 > there 17:35 > ack 22:35   |   +----------------------------------------+
| Result here: not before Wed 23:00      |   | Nothing known needs you now.           |
+----------------------------------------+   | Next news due 22:35.                   |
| [            Send order            ]   |   +----------------------------------------+
+----------------------------------------+   | [          Back to desk            ]   |
                                             +----------------------------------------+
```

Removed or deferred, and why:

- **The resource bar** is gone from the desk. A pool belongs to a region and has an age (D21), so it lives on the region's row.
- **Observed and received clock times, and the source,** are one level down. The card carries the two things a decision needs: how old, and by when.
- **Every percentage** is gone (UX-6).
- **The map** is one tap away, not a permanent third of the screen. Most answers do not need geometry.
- **The timeline** is replaced by one line on the desk and the "Expected" list.
- **Category filters** (Military, Logistics, Intel) are replaced by the three action groups; six tabs become four.
- **"Cancel 5 s"** is a guard against a mis-tap. It is a nicety: by 2.10 a correction sent a minute later replaces the order when it lands.

**Wireframe 2 — the far frontier: the report is five hours old and the first answers were out of reach.** This is the second mockup that GameDesign 4.2 point 1 asks for, with scenario 12's numbers.

```
+--------------------------------------------------------------------+
| < Desk   Farpoint: unknown contacts        The Pale, 5 h away      |
+--------------------------------------------------------------------+
| You are reading 02:00 there. It is 07:02 here.                     |
| Farpoint is EXPOSED: no guard, sensor sees 20,000 km.              |
+--------------------------------------------------------------------+
| THERE        HERE                                                  |
| Tue 02:00    07:00   contacts at 20,000 km, drives off   KNOWN     |
| Tue 02:00    07:00   doctrine answered: Stand to         KNOWN     |
| from 02:47   07:47   they can have reached Farpoint      UNHEARD   |
| from 03:47   08:47   doctrine answers the assault: Hold  UNHEARD   |
| - - - - - - - - - - - -  now, 07:02 here  - - - - - - - - - -      |
| Tue 12:05    07:05   an order sent now lands                       |
|              17:05   earliest you can know its result              |
| Wed 02:47    07:47   earliest Farpoint can fall / be heard         |
+--------------------------------------------------------------------+
| TOO LATE for the first answers. An order would have had to         |
| leave Halla by Mon 22:47, 3 h 13 m before anything was seen.       |
+--------------------------------------------------------------------+
| STILL IN REACH: lands 12:05, 14 h 42 m before it can fall          |
| (o) Leave Hold           ( ) Evacuate and scuttle                  |
| ( ) Buy them off, 20 materials                                     |
| [ Send ]            [ Review the Pale's standing answers ]         |
+--------------------------------------------------------------------+
```

Removed or deferred, and why:

- **The map.** At this age the honest circle is 3.2 million km wide round a contact last seen 20,000 km from the outpost. The geometry says nothing that "they can have reached Farpoint from 02:47" does not say better.
- **The three first answers.** They are not offered, because they cannot arrive. The screen says so and says by how much.
- **Any guess at what happened.** Lines the seat has not heard are marked UNHEARD and state only what the player's own doctrine and the physics make certain.
- **The two-column ledger is the proposal.** It is a list, it is pure arithmetic, and it is the delay made visible. Where the delay is under a minute the THERE column is left out.

**Wireframe 3 — doctrine.** Wide, then narrow. Capitals stand for bold.

```
+----------------------------------------------------------------------------------------+
| DOCTRINE             Home             Vesper            The Pale                       |
| changes arrive in    seconds          20 min            5 h                            |
+----------------------------------------------------------------------------------------+
| Unknown contact      Stand to         SHADOW            Stand to                       |
| Under assault        Hold             Hold              Hold > EVACUATE                |
|                                                           in force there 12:05         |
|                                                           confirmed here 17:05         |
| Convoy threatened    Press on         GO DARK           Press on                       |
| Supply low           BUY              Ration            Ration                         |
| Outnumbered          Withdraw         Withdraw          DELAY                          |
+----------------------------------------------------------------------------------------+
| CAPITALS: your choice.   Plain: the governor's default.   Tap a cell: its 3 answers.   |
| Last used: Tue 02:00, the Pale, Stand to at Farpoint          [ Read the report ]      |
+----------------------------------------------------------------------------------------+

+----------------------------------------+
| DOCTRINE  [Home] [Vesper] [The Pale]   |
| Changes take 5 h to arrive.            |
+----------------------------------------+
| Unknown contact     Stand to       >   |
| Under assault       Hold           >   |
|   changing to EVACUATE                 |
|   in force there 12:05                 |
| Convoy threatened   Press on       >   |
| Supply low          Ration         >   |
| Outnumbered         DELAY          >   |
+----------------------------------------+
```

Removed or deferred, and why:

- **Costs and trade-offs** are not in the cells. They appear when a cell is opened, in the same answer widget as the decision panel.
- **Thresholds and scope** beyond the region are left out because 5.1 leaves them open. An empire-wide default column would cut the cells to set from regions × situations to situations plus exceptions; that is a design question, noted and not assumed.
- **On a narrow screen the comparison across regions is lost.** That is the price of a readable column.

**Wireframe 4 — tablet, 13-inch landscape, two panes.**

```
+------------------------------------+--------------------------------------------------------------+
| Tue 07:02           Seat: Halla    | Farpoint: unknown contacts            The Pale, 5 h away     |
+------------------------------------+--------------------------------------------------------------+
| DECIDE (1)                         | [ Report ]    Map    Region                                  |
| ! Farpoint: unknown contacts       |                                                              |
|   5 h old    send by Tue 21:47 >   | You are reading 02:00 there. It is 07:02 here.               |
| HANDLED BY DOCTRINE (2)            |                                                              |
|   Vesper: contact shadowed     >   | THERE        HERE                                            |
|   Home: contact off Brask      >   | Tue 02:00    07:00   contacts seen; Stand to     KNOWN       |
| OPTIONAL (1)                       | from 02:47   07:47   can have arrived            UNHEARD     |
|   Point the array at the Pale  >   | from 03:47   08:47   assault answered: Hold      UNHEARD     |
+------------------------------------+ Tue 12:05    07:05   an order sent now lands                 |
| REGIONS      light     news        |                                                              |
| Home         3 s       live        | TOO LATE for the first answers.                              |
| Vesper       20 min    20 min old  | STILL IN REACH:  (o) Leave Hold   ( ) Evacuate               |
| The Pale     5 h       5 h old   ! |                  ( ) Buy off      [ Send ]                   |
+------------------------------------+--------------------------------------------------------------+
| EXPECTED   07:47 news from Farpoint   08:47 news from Farpoint   Wed: V-7 due at Halla            |
| Nothing known needs you before Tue 21:47.                                [ All expected ]         |
+---------------------------------------------------------------------------------------------------+
```

Removed or deferred, and why:

- **The third column.** At 274 mm, three readable columns do not fit (UX-7). The map is a tab of the right pane. On a desktop wider than about 290 mm it can stand as a third pane, which is the only place the mockup's arrangement belongs.
- **The graphical timeline** is two lines of text.
- **The top bar** shrinks to the time and the seat. Send-by for Farpoint is 21:47 because a follow-up must land before the earliest fall at Wed 02:47.

**Wireframe 5 — the regions ladder, the proposed strategic view.**

```
+--------------------------------------------------------------------+
| REGIONS, by light from the seat (Halla)                            |
|            1 s     1 min     20 min     1 h      5 h      1 d      |
| Home       #                                                       |
|            live.  Materials 120, propellant 60 (15 days).          |
|            1 to decide.                                            |
| Vesper                         #                                   |
|            20 min old.  Materials 40, propellant 90.               |
|            2 handled.                                              |
| The Pale                                         #                 |
|            5 h old; daily summary 06:10.  Materials 30,            |
|            propellant 50.  Farpoint EXPOSED.  1 to decide.         |
| By ship at 1 g:   Vesper 4.4 days      the Pale 17 days            |
+--------------------------------------------------------------------+
```

Deferred: bearings and geometry, which matter inside a neighbourhood and are one tap away on the map. The ladder needs no camera and no zoom, re-sorts itself when the seat moves, and merges `RegionPanel` with the overview.

### 8.2 Which screens carry the game

| Screen (MvpPlan 2.9) | Cost by hand | First playable | Reason |
|---|---|---|---|
| `DigestScreen` | M | Keep, as the desk | It is the loop. |
| `DecisionPanel` | S | Merge into an opened desk entry | Same answer widget as a doctrine cell. |
| `OrderComposer` | M | Keep, minimal | Target from a list, three thrust buttons (1 g, 0.3 g, 0.1 g, each with arrival, propellant and how far it is seen), and the chain. |
| `DoctrineScreen` | M | Keep, as columns of the regions screen | The second verb. |
| `RegionPanel` | S–M | Merge into the ladder | Pool, age, exposed marks, per region. |
| `TimelineStrip` | M–L | Replace with the "Expected" list | A list is in the kit; a scalable strip is a custom widget. |
| `MapScreen` | L | Defer until the loop has been played | It serves risk 4, not risk 1. The removed paper playtest ran the loop on text alone. |

Seven screens become four: desk, composer, regions with doctrine, and expected. The map is the fifth, built once and for beliefs from the start. The underlying cost that cannot be cut is the text pipeline and a list whose rows wrap, which every one of these needs.

### 8.3 Three form factors

- **Desktop**, 24 inches and up: the only place three panes and a standing map fit. Mouse and keys; no hover-only information, since touch has no hover.
- **Windows tablet**, the shipping target: two panes in landscape, one column in portrait. Primary actions low and at the edges. Windows owns the edge swipes, so nothing should rely on a drag from an edge, and long-press should never be the only way to reach anything.
- **A phone**, hypothetical: about 7 by 15 cells of 9 mm. It would force one column, navigation at the bottom, a vertical agenda in place of any strip, the map as a glance, and system notifications as the way in, because visits would be one or two minutes. It would also force a second `Engine`: Direct3D 12, DirectWrite and `WM_POINTER` do not exist there, although `Simulation` moves unchanged. Wireframe 1 is already that layout, so designing narrow first keeps the door open at no cost.

## 9. Alternative solutions

**A. Showing where a contact may be** (UX-5, UX-6).

| Option | Honest? | Useful? | Cost |
|---|---|---|---|
| A1. The circle alone, at every age (the plan) | Yes | In a band of ages only | S |
| A2. A cone with percentages (the mockup) | No: no rule produces the numbers | It looks so | M, plus a model that does not exist |
| A3. The circle in its band, a course line from the observed thrust, and the earliest time it can reach each settlement | Yes | Yes: it turns space into the times a decision needs | M |
| A4. As A3, tightened by silence: a track inside a sensor's reach that has not been seen burning cannot have burned at a level that sensor would see | Yes | Much tighter for dark tracks | M–L; interacts with every sensor |

I would choose **A3** for the MVP and hold A4 as the first refinement, because "what you did not see is also information" follows from D27 and is a rule a player can be told in a sentence. A2 should not be built unless the rules first gain a real probability to show.

**B. What the player lands on** (UX-8, H1).

| Option | For | Against |
|---|---|---|
| B1. A digest by priority (the plan, the mockup) | Simple; answers "what is new?" | An inbox; the empire's shape is invisible |
| B2. A desk by action state above a ladder of regions | Answers "what needs me, by when, and where?"; the delay is always on screen | One more grouping to explain |
| B3. The map first | Looks like a strategy game; D29 once listed "map first" as a later playable | Empty at true scale; least suited to touch; the costliest |

I would choose **B2**, with B1's list as its inside.

**C. Showing what is coming** (UX-4, H6).

| Option | For | Against |
|---|---|---|
| C1. One strip on a bent axis (the mockup) | Fits today and next fortnight in one row | Lengths lie |
| C2. Two linear strips, the next 24 hours and the next 14 days | Honest; at 24 hours a 5-hour delay is 57 mm long on the tablet, so the delay is visible as a length | A custom widget; M–L |
| C3. An "Expected" list grouped Today, Tomorrow, This week, Later, and the one line on the desk | Free with the kit; works on any width | No picture of duration |

I would choose **C3** for the first playable and **C2** once the loop has earned it. C1 should not be built.

## 10. Validation experiments

1. **Three readers, wireframe 2, one hour.** Ask: "Can you still do anything for Farpoint? By when? When will you know?" *Changes my mind:* if two of three misread the two columns, the ledger is too clever and a single "you hear at" clock is better.
2. **Print the mockup at 274 mm wide; lay a 9 mm washer on each control; read it at 40 cm.** Fifteen minutes. *Changes my mind:* if the owner reads it comfortably and hits the targets, UX-7 is a preference and not a problem.
3. **A table from the raid plan,** made by whoever wrote it: for each track and each visit time, the track's age and its radius on each framing. A scratch script outside the repository, about two hours. *Changes my mind:* if tracks spend most of their on-screen life inside the useful band, the circle alone (A1) is enough.
4. **A stopwatch on D9's morning,** six items, once as mockup cards and once as two-line cards. *Changes my mind:* if the difference is under a minute, density is a matter of taste.
5. **A half-day spike after S2.1:** an order answered at once, against the same order with a pulse out and back at 1.3 s. Three people; ask which feels broken. *Changes my mind:* if the pulse reads as lag, drop R8's first part and rely on the ladder and the array.
6. **Three real days on the four list screens before the map is built.** *Changes my mind:* if the owner cannot follow the Pale without a map, the map moves forward again.
7. **Two columns in the logs** (S5.4): whether each action began from a report or from the player, and how many expected beats landed in each visit. These settle H1 and H6 with data the playtest already collects.

## 11. Scorecard

| Dimension | Score | Rationale | Confidence |
|---|---|---|---|
| User experience | 2 | The right primitives are specified; the only picture contradicts them, fails its target device and miscalculates its signature number; the far-frontier and doctrine-applied states are not designed. | High |
| Onboarding | 2 | D23 gives a principle and a timeline. No screen, no content and no test exist for the first session, and absence masks the first delays. | Medium |
| Respect for player time | 3 | D10, D13 and D24 point the right way and long delays protect sleep. Send-by windows near home reward frequent checking, and nothing yet tells the player when not to look. | Medium |
| Single-developer feasibility | 2 | The plan itself calls the interface its largest piece, and the inventory understates it. Reordering and merging screens makes it tractable. | Medium |
| Game identity | 4 | Two clocks, the order chain and a map of beliefs are unlike anything else, and they are coherent. | Medium |
| Core gameplay loop | 3 | Promising and unplayed. As drawn it is reactive. | Low |
| MVP effectiveness | 2 | It tests readability on the author and skips the first session entirely. | Medium |

## 12. Disagreements I expect

1. **"The map must come early."** The strongest form: S2.5 retires a real engine risk, precision and jitter across eight decades; a strategy game with no map is a spreadsheet; and D30 set aside the text-first prototype. My answer is that this is an ordering inside the same build, not a separate prototype, but the engine risk is real and a fair reason to keep S2.5 where it is and move only S3.6.
2. **"Uncertainty should be probabilistic."** The strongest form: identification in D27 is a process with degrees, players enjoy odds, and a bound that covers the map is no information. I agree about degrees. I disagree about numbers the rules do not hold; if the rules gain a real probability, the screen should show it.
3. **"Density is the fantasy."** The strongest form: the audience for a light-lag 4X chooses it for the command console, as players of EVE Online and Aurora 4X choose theirs, and the desktop is where it is developed. That holds for a desktop. The stated shipping device is a tablet, and the arithmetic of UX-7 does not bend.
4. **"A digest is the right home; a board of regions adds a tap."** The strongest form: D10's visit is about news, and "what is new" is the first question. My desk keeps the list on top; the disagreement is only about how it is sorted.
5. **"Do not teach the delay with theatre; change the rules so that it matters in week 1."** The strongest form: a pulse at 1.3 seconds is decoration, and H2 is a problem of design, not of presentation. This may be right. The interface can make a real delay visible; it cannot make a trivial one matter.
6. **"A game played in short visits needs badges and notifications to bring players back."** The strongest form: retention in asynchronous games is driven by exactly those. I would rather the game said when it does not need the player; that is the promise in its first paragraph.
