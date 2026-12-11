# ADR-066 — A colony fades by how late its report is, and a ship its report did not cover is an outline

Status: accepted, 11 December 2026. The second part of SB.8: D250's fade, and D93's "not heard since" for the seat's ships.

## Context

D176 draws every group but the seat's own in a far place's look: dimmer surfaces (`FAR_FADE`, `FAR_ALPHA`), no atmosphere glow, and tags at `FAR_TAG_ALPHA`. Until now that look was on or off, by group. D93 asks for a far base to lose colour as its report ages. D250 reads that for a governed colony, which reports daily (`SUMMARY_INTERVAL_HOURS`, D145): full colour while its daily report is on time, fading once the next is overdue. The age stamp on the card still gives the report's age.

D93 also asks that what the report did not cover be an outline marked "not heard since". SB.8's first part (ADR-065) carries the seat's ships along their flights from their bases' reports. A ship whose flight should be over, on a report from before it landed, is drawn where it should be, but nothing has said it got there.

## Decision

**Each group's fade is a number from 0 (live) to 1 (a far place's look), worked out each frame.** The seat's own group is 0. Every other group is 1, unless the seat holds a base there: then it is the least lateness of the bases it holds there. The surface, the point mark, the atmosphere glow and the tag colour interpolate between the live look and D176's far look by that number. The glow is drawn only at 0, as it was drawn only on the live look.

**Lateness is `GameApp::ReportLateness(newest, light, now)`.** `newest` is the newest the seat has heard of the base: its report's `asOf`, a survey or a settlement, whichever is latest (`NewestReportOf`, taken out of `ReadBodyCard`). The next report is due one summary interval after it, plus the light delay from the base to the seat. Until then the lateness is 0. After that it rises linearly to 1 over one more summary interval, and holds at 1. Nothing heard at all is 1.

**The ramp is one summary interval (24 hours).** D250 says when the fading starts and not how fast it goes; the ramp was the leader's guess, and the owner took it on 11 December 2026 (D257). The figure is a constant in one function, and a tuning pass may change it.

**The light delay is taken at the base's distance from the seat now, not when the report was sent.** Over a day the difference is minutes, against a ramp of a day.

**A fleet ship its report did not cover is an outline.** `FleetShipPlace::unheard` is set when the flight should be over (`now ≥ arrival`) and the report predates the landing (`asOf < arrival`). The mark is drawn `Hollow`, with "not heard since" and the report's clock in place of "your ship". A ship still on its way is a filled square: its flight is what the report said.

## What it forecloses

- A group with a base of the seat's fades by its timeliest base. Two bases in one far group, one late and one on time, show the group live. B holds one far colony (D143), so this case does not arise in B. Several colonies in one group would need the fade per body rather than per group.
- An outpost that reports only on changes (ADR-034), in a far group, fades once a day passes without a change. In B every far base is a governed colony and reports daily, so this does not arise. A far outpost that is not a colony would need a lateness of its own.
