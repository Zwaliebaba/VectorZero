# ADR-071 — Send on a project request builds on the seat's plan

Status: accepted, 11 December 2026. ADR-069's open point, settled as the leader's reading of the owner's "all recommended", where the question marked no recommendation (D256).

## Context

A governor's project request carries the plan in force when the governor asked (`RequestReport::plan`, ADR-061). Its drafted order was that plan with the project and level asked for. If the seat had sent a plan since — a new dial, keep days or destination — the request card's Send undid it, because the drafted plan predated it. Alter (ADR-069) already built on the plan last sent, so the card's two buttons sent different plans for the same request.

## Decision

**`DraftedOrderFor` builds a project's plan from the seat's own plan orders** (`PlaceView::PlanOf`), and only the project and its level come from the request:
- the plan the seat last sent that has not yet landed; else
- the last plan it heard taken; else
- the governor's plan in the request, as before.

This is the same base the plan sheet opens on from Alter (`PlanSheet::OpenAnswering`), so Send and Alter now start from the same plan. The drafted order, the card's figures and the "lands" line all read from it, since all go through `DraftedOrderFor`.

## Tests

`RequestTests::AProjectIsDraftedOnTheSeatsLatestPlan`: the project request is heard, then the seat sends a plan with the other dial. The drafted order keeps that dial, its keep days and its destination, and takes the project and level from the request.

## What it forecloses

A plan the seat sent that lapsed is not built on: `PlanOf` skips lapsed orders, so Send falls back to the last plan taken, or the governor's.
