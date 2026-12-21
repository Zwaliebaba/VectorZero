# G0's report

Reads gate G0's measures off a first week's run folder (SA.10, ADR-038):

```sh
python Tools/G0Report/Report.py "%LOCALAPPDATA%\VectorZero\FirstWeek"
python Tools/G0Report/Report.py <run folder> --week 2
```

It reads the files the game writes into the run folder:

| File | Written by | What G0 reads from it |
|---|---|---|
| `Visits.csv` | the client, as each visit's record is complete | each visit's length, its local start, by which it is dated, and the actions taken in it |
| `Visits-old.csv` | the client, when it finds a `Visits.csv` under an older header: it sets that file aside under this name, or `Visits-old-2.csv` and on, and begins a new one | the same, read by its own header, before the new file's visits |
| `Milestones.csv` | the server, with the other logs, each time the run is saved | `first-session`: when D50's first session was reached, and what was in flight; `colony-founded`: when and where the colony was founded |
| `Choices.csv` | the server, with the other logs | each request the seat answered, `request-<kind>-<sent, altered, refused or granted>` (SB.12) |
| `Orders.csv` | the server, with the other logs | each order the seat sent, a request for detail aside: its kind, and what began it: `player`, or a card's `offer`, `request`, `report` or `hint` (C-01, D280) |

It prints, for the week asked:

- each visit that counts, with the actions taken in it;
- the days returned out of 7;
- the visits on each day, with the mean of the first three days against the last three;
- the median visit length on each day, measured and not a criterion (D381);
- the mean actions a visit on each day, against D376's about 20, measured and not a criterion;
- the visits in which the seat sent no decision, the empty visits of D141 and D158;
- beside them, and not a criterion (D264): the answers to "Did you want this visit?", from `Visits.csv`, and the orders sent, the share the player began and the share a card began, from `Orders.csv`;
- the orders by kind, most first, and the station's work by name: the runs set, the looks, the works and the foot moved, the parts built and the Array pointed (C-64);
- the requests the seat answered: sent as drafted, altered, refused, and granted;
- the visit the first session fell in, and the day the colony was founded.

`--weeks` prints one line for each week through day 28 instead, the days returned, the visits, the empty ones, the mean actions a visit, the answers to "Did you want this visit?", the orders and their shares, and the requests answered, which is how G1B reads weeks 2 and 3, and the day the colony was founded (SB.12).

**A moment outside the visits, as a founding often is, is dated by the last visit begun before it**, its local time read on from that visit's start in that visit's zone. A request answered from the first visit that did not count on is left out, as that visit is.

**What began the orders is never made up.** `Orders.csv` has a row for each order `actions_taken` counts. A run folder without it prints "not logged". A week with fewer rows than its visits counted, as one logged in part before the file was written, prints how many went unlogged, and its shares are of the rows there are. An origin the report does not know is counted with the cards.

**Day 1 is the local date of the first visit that counts.** A visit is dated by the local date it began on, read from its own row's offset. So a visit past midnight counts for the day it began, and travel between time zones moves no day. A row of a run that stopped counting, after a developer control was used, is left out.

**A visit's length is no longer a criterion (D381).** D116's line of a median visit over 10 minutes on day 4 was dropped once D376 set a visit at about 15 minutes and about 20 actions. The median a day is still printed, labelled as measured; the median over days 1 to 4 is not printed. The actions a visit are `Visits.csv`'s `actions_taken`, the orders the visit sent.

`TestReport.py` runs the report on `Fixture/`, a run folder in the format the game writes, and CI runs it. It is a development tool: it never ships, and needs only Python 3.11 or later.
