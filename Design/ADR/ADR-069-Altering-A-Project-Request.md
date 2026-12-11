# ADR-069 — Altering a project request on the colony's plan sheet

Status: accepted, 11 December 2026. SB.9, second part (D243, D110): "Alter" on a governor's project request.

## Context

SB.6 gave the seat's request card Send, Alter and Refuse (D243, ADR-062). Alter opens the seat's editor for the drafted order: the send sheet for reinforcements, the load split for a cargo. A project request had no editor, so it could only be sent as drafted or refused. SB.9's first part (ADR-068) gave a governed colony's planet screen a plan sheet. That sheet exists only on the colony's own screen, because only that screen's snapshot carries the colony's plan.

A request's rail item jumped to the screen it was tapped on, which is usually the home base's.

## Decision

**A project request opens on its colony's planet screen.** Its rail item's jump names the colony's body (`RequestReport::body`), so the system screen glides there before opening the request sheet, as it does for a site of another base. Reinforcements and goods requests still open where they are tapped: a guard is altered over its own base (ADR-062), and a cargo is split on the request sheet itself.

**Alter is offered only over the colony.** `RequestCardFor` marks a drafted `SetPlan` alterable when the screen's outpost is the order's recipient.

**Alter opens the plan sheet with the project asked for, over the plan the seat last sent.** The governor drafts its request from the plan in force when it asked (`RequestReport::plan`), which can be older than a plan the seat has sent since. The sheet's edit therefore starts from the plan last sent, or else the one in force, as it does when opened from the plan's line, and takes only the project and its level from the request. The sheet says that sending answers the request.

**Sending answers the request, as one act.** The plan goes as `SendForRequest`, which drafts the order and the answer "Sent" and submits both or neither (ADR-062). If the request was answered while the plan was being edited, the plan goes alone. Opened from the plan's line, the sheet answers nothing.

## What it forecloses

- A project request answered from the home screen with an edited plan. The request sheet over another screen offers Send and Refuse only.

## Not done here

- **The request card's own Send still sends the drafted plan,** which is built on the plan in force when the governor asked and so can undo a plan sent since. Altering avoids that. Whether Send should also build on the plan last sent is left for the owner.
- **The run on x64 and the ARM64 tablet** is the owner's.
