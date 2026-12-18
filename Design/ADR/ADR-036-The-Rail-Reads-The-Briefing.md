# ADR-036 — The rail reads the Briefing

Status: accepted for review, 7 December 2026. SA.6's real raid cards, on the base view of the first week (ADR-030, ADR-035). The rules of what a card stands for, which it reads from the Briefing, are `UIDesignSystem.md` 6.2's, and its answer sheet is 6.7's (since 18 December 2026, D335).

## Context

The rail (D92) showed what the base model computed:
- the first decision (D106);
- the outpost's news;
- refused builds;
- the queue's builds as coming up.

The fixture's "Raider scout inbound" card was scripted. In the real first week, the seat's view hears of the scout as an "unknown contact inbound" situation about Cradle, raised by its region's governor when the sighting reaches it, with an act-by. Then, when the scout arrives, the view hears of a "settlement under assault" situation. Standing orders answer each at its act-by unless the seat answers first.

The old Briefing already turns the seat's view into cards (ADR-013), in `CommonLogic::ReadBriefing`:
- a raid card with its decide-by;
- what standing orders did;
- the orders in motion;
- the next news.

GameApp's `BriefingText` and `PlainWords` hold the owner's in-game words for all of it (UIDesignSystem.md 11.1). Until SA.8's map, the rail is the only place under the first week where the player can act on a raid.

## Decision

**The rail's threats and answers are the Briefing's.** `GameApp::RaidRailItems` reads `ReadSeatBriefing` on the seat's view and makes each card a rail item:

| Briefing card | Rail item |
|---|---|
| "Needs you" | A decision, with the card's decide-by. |
| "Yours to change", whose window is too short to wait for an answer | A decision, with the card's change-by. It reads "Change by" and says "Too soon for an answer". |
| "In motion" | In flight, due when its word is heard. |
| "Handled for you", including a raid that is over and a last transmission | News, at when the seat heard it. |

- The title is the Briefing's: "Unknown ships heading for Cradle", "Cradle under siege". It says only what the seat knows (D49): the seat does not know the contact is a raider scout.
- A raid's detail gives:
  - its strength band and burn;
  - what standing orders do and when;
  - the earliest it could reach the place, from the ledger's arrival bound.
- A decision carries the age of the light it was seen by.
- "Worth a look", the opportunities, stays off the rail until SA.4's stream and the trader come to it.

The client adds these items to the base model's. The rail orders them as before: decisions by decide-by, news newest first, then what is due.

**A decision opens the answer sheet.** `RailJump::Answer` names a situation of the seat's view. The base view opens the answer sheet where the site sheet stands; tapping a site closes it. The sheet's content is `AnswerOffer`, made by `AnswerOfferFor`:
- the facts;
- the question;
- the region's three answers, each with:
  - its one line, or the rules' "Now" line where the comparison says it would act as another;
  - "Standing order" on the one standing orders would use;
- what happens if nothing is sent;
- when an answer sent now arrives and is heard.

"Send" sends `OrderKind::Answer` to every place the card stands for, each with its own premise (D41), as the Briefing did. A situation already answered or ended has no sheet.

**Below the answers, the standing order** for that kind of situation in the region. A change is sent as `OrderKind::SetStandingAnswer` and applies to every one after it. D50's first session ends with one set. When a name does not fit its third of the row, the three answers stack.

**Every clock on the rail and the sheet reads from the run's own start.** The base view passes its `startSinceMonday` through. The rail's text is written with the new `ClockText` and `DayClockText` overloads, not by the Briefing's text, whose clocks read 07:00. Only the Briefing's titles, which carry no clock, are reused.

## What it forecloses

- The rail says nothing the Briefing model does not. A raid's arrival, its strength and its decide-by come from `ReadBriefing` and the ledger, and from nowhere else. A rule changed there changes the rail.
- A raid card answers every place one contact threatens in a region with one answer. A different answer for one place, which the old Briefing offered, is not on the sheet. In stage A there is one place.

## Not done here

- Opportunities, and the trader, on the rail: they come after claude/stage-a-hooks. *Done since: ADR-033's "Extended: the seat's view of the stream".*
- The chamberlain's first-threat hint (D118) is SA.7's. *Done since: SA.7 (ADR-042).*
- The map's view of the contact is SA.8's. *Done since: SA.8 (ADR-037).*
