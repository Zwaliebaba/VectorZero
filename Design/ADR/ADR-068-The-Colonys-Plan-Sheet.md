# ADR-068 — The far colony's plan on its planet screen

Status: accepted, 11 December 2026. SB.9 (D101, D102, D110, D112): the planet screen of a governed colony, drawn as last reported, with the plan only.

## Context

SB.5 (ADR-056) gave the governor a plan and the seat an order to set it, `OrderKind::SetPlan`, which lands after the light delay. `PlaceView::PlanOf` reads the plan as confirmed and as sent from the seat's own records. Until now no screen sent it. SB.3 refused the seat's builds at a colony (`BuildRefusal::Governed`), and the site sheet showed the refusal. A queued build's sheet still offered "Cancel build", which the server lets lapse at a colony. "+ Queue construction" still stood on the colony's planet screen.

The mockups ([Design/Mockups/Overhaul/](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/Overhaul/)) draw a standing plan panel beside the body: a dial of grow, arm and ship, the supply rule's days, and an ordered build list. D104 makes their controls placeholders. D112 left the dial at grow or arm, and D110 gives one named project, not a list.

## Decision

**The plan is a line on the screen, and a sheet when tapped.** On a governed colony's planet screen, where "+ Queue construction" stands, the plan stands in one line: "Plan: Grow · Mine 3 · keep 2 d". It ends with "· sent" while a change is on its way. A tap opens the plan sheet where the other sheets open. This is a reading of the mockups' standing panel under D104: it keeps the body and the rail as large as on any planet screen, and the plan is visible without opening it.

**The sheet (`PlanSheet`)** shows:
- the plan in force: confirmed, or "since the founding" while none the seat sent has been taken;
- the plan sent, if one is on its way;
- the dial, Grow or Arm, with a line on what each builds;
- the project, a kind stepped through with ‹ and ›, and its level with − and +;
- the supply rule's days, stepped through `SUPPLY_KEEP_DAYS_CHOICES`;
- when an order sent now lands and when its result is heard.

"Send to the governor" sends the plan whole as SB.5's order, and only when it differs from the plan last sent, or else the one in force. "Undo" takes the edit back to that plan. The edit starts from it when the sheet opens.

**Where the surplus goes is kept as it stands.** In B a colony has one other region, its home, so there is nothing to choose. Until a plan the seat sent is taken, the plan in force is the founding's default with `sendTo` the home region (`BaseFeed::Names::homeRegion`). That is what the server set at the founding (ADR-056), so a first plan does not lapse for sending the surplus nowhere.

**A project never names a kind that stands only at home.** `CommonLogic::AtHomeOnly` (the Lab, D89) is the rule `RefusalFor` already applied inline. It is now one function that both use, so the sheet cannot offer a project the governor could never build.

**The seat neither builds nor cancels at a colony.** The site sheet of a governed colony has no footer. A queued build says its governor queued it, and `BaseOrders::cancel` sends nothing there.

**The Shipyard's ships are not gated.** The server takes `BuildShip`, `CancelShip` and `SendShip` from the seat at a colony (`Governor::Carry`), and SB.6's reinforcements send a colony's guard ship. They stay ungated (D255, the leader's reading of the owner's "all recommended" of 11 December 2026, where the question marked no recommendation): D101's "builds by plan" is about modules, and the seat may still build, cancel and send ships at a governed colony.

**A plan that lapses is news:** "Your plan was not taken. The plan in force stands." `PlanOf` already drops it from the plan as sent.

## What it forecloses

- An ordered build list. The plan's one project is D110's.
- Choosing where the surplus goes, until a colony has more than one other region.
- Ships ordered at a colony stay the seat's (D255).

## Not done here

- **A project request's Alter.** SB.6's request card for a change of project has no editor (ADR-062). Opening the plan sheet from it is SB.9's second part (ADR-069). *Landed as ADR-069.*
- **The run on x64 and the ARM64 tablet** that SB.9's row asks for is the owner's.
