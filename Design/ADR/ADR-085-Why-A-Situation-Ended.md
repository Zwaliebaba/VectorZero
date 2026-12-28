# ADR-085 — Why a situation ended

Status: accepted for review, 20 December 2026. The plan's A-15, brought forward by the owner on 20 December 2026 and built by D396. Amends ADR-006 ("Extended by A-15").

## Context

A governor ended a situation by stamping a time on it, and nothing else (`Governor::End`). The seat knew that an "unknown ships inbound" situation had ended, but not whether its contact had arrived, turned away, been named by a shadow or slipped out of view. So a raid was called over as soon as its inbound situations had ended. Its card then read "No siege had been heard. Raise the alert at Cradle, by your order. It ended at 09:42 there." That is what the owner's play of 20 December showed, for a scout that had reached a guarded Cradle and gone home (D122). The card could not say whether the raid had taken place.

`Game/Stage-A.md` 2.11 had noted that a raid could be called over about half an hour before its raider docked. This was not reproduced. A Linux build of the logic with g++ 13 ran the first week minute by minute, with and without a guard at Cradle and under each of the three answers to unknown ships. Every scout and week-2 raid ended its inbound situation in the minute it docked. Cradle's word came in the same minute, and the seat heard both a minute later. The figures in this ADR come from that build, not from the shipped MSVC build. The card was wrong because it did not wait for Cradle's word, not because the situation ended early.

The situation is saved twice over: in each governor's list, and in the seats' views and in the messages in flight, as `SituationReport`. Formats 14 and 15 (C-57, ADR-084) have left the repository, and the owner plays on them. So the change must not set aside the owner's run, in either format.

## Decision

**`Situation::endedBecause`, a `SituationEnd` kept in the byte that said whether it ended.** That byte was the presence byte of `ended`, 0 or 1. It now holds 0 for an open situation, and one more than the reason for an ended one:

| Byte | Reason |
|---|---|
| 1 | `Unrecorded`: ended in a save written before the reason was kept |
| 2 | `Arrived`: at the settlement, or its word named the contact there |
| 3 | `TurnedAway`: seen moving away, or no longer within a day's reach and not on a course into the group |
| 4 | `Identified`: named an enemy by a shadow while still inbound |
| 5 | `Lost`: out of all cover, or dark on a line that no longer threatens |
| 6 | `Resolved`: any other end, such as a contact known to be no enemy, or any situation not about a contact |

This is ADR-006's second means, a byte widened past the values it held. Every earlier save reads, and a situation ended in it reads as `Unrecorded` and writes back byte 1, so a lifted or reloaded save keeps its bytes. A build from before this change refuses a save holding 2 or more, as a widened range always is. No format number changes, in 14 or 15.

**The governor judges the reason when it ends the situation,** by the same rule that stopped it standing. The `Wanted` loop of `Governor::Assess` is not touched. The ending loop asks, in order:
- whether the settlement's word names the contact (`Arrived`);
- whether the contact is known to be no enemy (`Resolved`);
- `CommonLogic::NotInboundBecause`, the reason form of `IsInbound`, which `IsInbound` is now written on;
- and, if it is still inbound, `Identified`.

A dark track whose last seen line has passed the settlement is `Lost`, not `TurnedAway`. That line says nothing of where an unseen raider went. Nothing in the simulation reads the reason, so no run's outcome changes, only the bytes that say why.

**The Briefing waits for the place's word (`FoldRaidsOver`).** Once every inbound situation of a raid has ended, it looks at the one that ended last.
- **Arrived:** the raid waits for its place's word sent at or after that end, as `PlaceView::FindSettlement` holds it. A word that names the raider with no siege keeps it waiting, and so does a word that tells of a siege not yet heard as a situation. A siege then carries the raid on, as D163 has it. A word with no raider there and no siege ends the raid, and the card keeps the word's time and whether it told of a fight.
- **Identified:** the raid follows the seat's own track of the contact with `NotInboundBecause`, until it arrives, turns away or is lost.

While a raid waits, its ended inbound cards are held back, as they are under a siege.

**The card says why** (`RaidOverBody`, `CardTitleOf`, the owner's wording of 20 December):
- reached and left: "The raiders reached Cradle at 09:42 and left; no siege was laid.", or "… and fought there; …";
- turned away: "The raiders turned away at 09:12, before Cradle.", titled "— turned away";
- lost: "The raiders were lost from view at 09:12, bound for Cradle.", titled "Raid on Cradle: lost from view".

Each is followed by the answer told as done: "Cradle raised the alert, by your order." `Unrecorded` keeps D293's "No siege had been heard" sentence.

## Tests

- **`CommonLogicTests`' `PlaceViewTests::WhyASituationEndedSurvivesASave`.** Each reason survives a save. The two encodings differ in one byte, 1 against 2. A byte past the last reason is refused, and an open situation keeps 0.
- **`InboundTests::WhyAContactNoLongerThreatens`.** Arrived, turned away (moving away, and at rest beyond reach), lost (out of cover, and bounded moving away), and none while inbound. It agrees with `IsInbound` throughout.
- **`GameLogicTests`' `BriefingTests::ARaidTurnedHomeAtCradleIsOverOnCradlesWord`.** The first week with a guard and Defences 1 at Cradle. No card five minutes before the scout docks. Six hours after, the inbound situation has ended as `Arrived`, Cradle's word holds no raider, no siege and no fight, and there is one card, over, with the word's time.
- **`GameAppTests`' `RaidRailTests::ARaidThatIsOverSaysWhyItsRaidersStopped`.** Six cases: reached and left, reached and fought, reached with no word yet (no card), turned away, lost, and not recorded.

On Linux, with g++ 13 and a stand-in for the test framework, these four tests passed, and so did the rail's other raid tests. Every test of `CommonLogicTests` and `GameLogicTests` was also run on the tree before the change and after it, with the same results. 22 of them failed on both sides, for the platform and the stand-in: clock text, the run logs' files, raid-plan files and two ledger examples. None failed only after the change. CI's MSVC build is the one that counts.

## What it forecloses

- Telling a raid over before the seat has heard how it ended at its place.
- A save of this build loading in a build from before it.

## Not done here

- **Who came and went.** Cradle's word does not name raiders that arrived and withdrew at once, because they are no longer docked when it is sent. So the card says that they left, not that they turned back for the guard. The owner set that aside on 20 December 2026; it belongs with A-08.
- **The run logs** do not carry the reason. `Events.log` and `Choices.csv` keep their columns, which `Tools/G0Report` reads.

## Amended, 28 December 2026: a contact unseen too long (D444)

A contact dark for longer than `INBOUND_UNSEEN_DAYS`, 42, is not inbound, and ends its situation as Lost. The line of a contact last seen near its own base drifts within a day's reach of a settlement again and again, so raiders that had gone home, or had been destroyed, were raised as inbound for months.

Measured on a Linux g++ build over 99 days of seven recurring raids on a home with a guard, on four streams, reading hourly: the home stood on an alert for 976 to 1,446 of 2,376 hours before, and 297 to 362 after. Every raid on its way was held in view the whole time. The contacts wrongly raised again had been unseen for 1,042 hours or more, against the limit's 1,008, except one: a raid's ships on their way home, unseen for 26 to 87 hours, still hold the home on alert for about 59 hours on three streams of four. That is open question 9 of `GameDesign.md`, and it stays open.

`COAST_LONGEST_FLIGHT_DAYS` may not exceed the limit; a `static_assert` holds it. `TrackTests::AContactUnseenLongerThanAnyFlightThreatensNothing` and `RaiderBaseTests::RaidersLongGoneRaiseNoAlert` hold the rule, and the second fails on the rule before it. The save does not change.
