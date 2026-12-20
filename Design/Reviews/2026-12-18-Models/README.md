# Model review, 18 December 2026

A review of the 27 models in `GameData/Models/` at revision `34d49ca7`, against the standard of a premium commercial release. Six specialist reviewers worked independently, challenged each other's findings, and the lead art director made the final calls.

**This is a review and a proposal.** Nothing in the game was changed: no model, texture, shader, design decision or approved mock-up. Everything the review produced is in this folder.

**Revised on 18 December 2026: the renderer is open.** The first version took the renderer as fixed. The owner then said it may be changed, so the plan was revised: the material seat prototyped five renderer terms in a review copy of the software preview on six frames, the lead counted their cost from the game's shader, drew its own check on the lamps, and went through every item again. The result is section 0 of the backlog (a renderer track, R1 to R8), section 9 of the technical report, figures 22 to 31 of the illustrated review, a third step in the first milestone and decisions 12 to 14 of the executive review. No score and no verdict changed. It is still a proposal: the game's shaders are as they were. The owner has answered the fourteen decisions the review put: [`ExecutiveReview.md`](ExecutiveReview.md), section 5.

**Cut on 20 December 2026 (D371).** Of the review's 1,104 pictures, 900 were removed, 186 MB of 282 MB. The 204 that stay are those that this file or one of the six deliverables below names, by file. What went: the frames the figures and contact sheets were made from, which no document named, and the pictures that only a seat's report, a challenge, a brief or an evidence file named. The documents under [`SpecialistReviews/`](SpecialistReviews), [`Challenge/`](Challenge), [`Briefs/`](Briefs) and [`Evidence/`](Evidence) still name them, and so do `Evidence/AddedLater.txt` and the `Shots` logs; a folder that this file or a deliverable points to holds fewer pictures than it says. All 1,104 are in git at `8106cc3`, and [`Evidence/README.md`](Evidence/README.md) says how each is made again.

**No picture here is a native GPU capture.** No Windows machine or GPU was available. The evidence is the software preview of the game's own screens and Blender renders of the same files, each labeled. The device checks that would settle what is marked unverified are listed in the technical report.

## The six deliverables

| # | Deliverable | File |
|---:|---|---|
| 1 | Executive review: the verdict, the strongest and weakest assets, the five highest-impact improvements, the owner's decisions | [`ExecutiveReview.md`](ExecutiveReview.md) |
| 2 | Asset scorecard: all 27 models, reviewers, scores, verdicts, confidence, evidence | [`AssetScorecard.md`](AssetScorecard.md), [`AssetScorecard.csv`](AssetScorecard.csv) |
| 3 | Illustrated review: annotated figures, comparisons, contact sheets, source frames | [`IllustratedReview.md`](IllustratedReview.md) |
| 4 | Technical report: validation, budgets, the counted cost of a frame, pipeline limits, device checks owed | [`TechnicalReport.md`](TechnicalReport.md) |
| 5 | Production backlog: release blockers, high-impact work, optional polish; by model and by discipline | [`ProductionBacklog.md`](ProductionBacklog.md) |
| 6 | First production milestone: one ship and one station assembly as benchmarks | [`FirstMilestone.md`](FirstMilestone.md) |

## How the review was run

1. **Shared evidence first.** The lead built the inventory, ran the repository's checks, rendered 486 Blender frames and 116 software-preview frames of the game, and wrote one brief for all six seats and one for each: [`Briefs/`](Briefs), [`Evidence/README.md`](Evidence/README.md), [`Evidence/Inventory.md`](Evidence/Inventory.md).
2. **Six independent reports.** Each seat filed its findings and scores before it could read another's: [`SpecialistReviews/`](SpecialistReviews).
3. **Challenge.** Every major defect, each proposed rebuild and each disputed approval was tested by a second seat with its own measurements: [`Challenge/`](Challenge). What was settled, what stayed open and the lead's calls are in [`Challenge/Reconciliation.md`](Challenge/Reconciliation.md).
4. **Verdict.** The lead set one score for each category of each model and wrote the six deliverables.
5. **Revision.** After the owner opened the renderer, seat 5 was resumed for one round of prototypes: [`Evidence/Agent5/Renderer/`](Evidence/Agent5/Renderer). They were not challenged by a second seat. The lead drew one check of its own, on the lamps: [`Evidence/Lead/Renderer`](Evidence/Lead/Renderer). The lead's reading is in the backlog, section 0, and in [`Challenge/Reconciliation.md`](Challenge/Reconciliation.md), section 9.

| Seat | Role | Report |
|---:|---|---|
| 1 | Art director and industrial designer | [`Agent-1-ArtDirector.md`](SpecialistReviews/Agent-1-ArtDirector.md) |
| 2 | Spacecraft artist | [`Agent-2-SpacecraftArtist.md`](SpecialistReviews/Agent-2-SpacecraftArtist.md) |
| 3 | Station artist | [`Agent-3-StationArtist.md`](SpecialistReviews/Agent-3-StationArtist.md) |
| 4 | Hard-surface and technical artist | [`Agent-4-TechnicalArtist.md`](SpecialistReviews/Agent-4-TechnicalArtist.md) |
| 5 | Material, lighting and rendering | [`Agent-5-MaterialLighting.md`](SpecialistReviews/Agent-5-MaterialLighting.md) |
| 6 | Cinematic, gameplay readability and performance | [`Agent-6-CinematicGameplayPerformance.md`](SpecialistReviews/Agent-6-CinematicGameplayPerformance.md) |

## What is in the folder

| Folder | Holds |
|---|---|
| [`Briefs/`](Briefs) | What every reviewer was told |
| [`SpecialistReviews/`](SpecialistReviews) | The six independent reports, as filed |
| [`Challenge/`](Challenge) | The eight exchanges and the reconciliation |
| [`Illustrated/`](Illustrated) | The lead's annotated figures |
| [`Evidence/`](Evidence) | The capture log, inventory, measurements, check output, Blender frames and sheets, lineups, game frames, each seat's own crops and scripts, and the review's tools |

The reviewers are AI models. The blind recognition panel is three more of them, not players. No playtest was run and none is claimed.
