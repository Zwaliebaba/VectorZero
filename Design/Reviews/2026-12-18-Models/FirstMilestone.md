# First production milestone: two benchmarks

Model review of 18 December 2026. **A proposal. Nothing here has been built and no game file was changed.**

**Revised on 18 December 2026: the renderer is open.** The owner has said the renderer may be changed, and the lead had five renderer terms prototyped before revising this page ([backlog](ProductionBacklog.md), section 0). The two benchmarks stand. The milestone gains a third prototype, R, for the look they are drawn in, and the brief's lines on light and thickness change. Changes are marked *Revised*.

The review's verdict is that no model meets the standard today and that the set lacks one finished example of what the standard is. This milestone makes two: one ship and one station assembly, carried the whole way, with the pictures that prove it. Everything after it is measured against them. The item numbers are those of the [production backlog](ProductionBacklog.md).

## 1. The two benchmarks

| | Benchmark | Why this one |
|---|---|---|
| Ship | **`SeatShip`**, with its `Exhaust` | It is the subject of the game's only film and the player's own ship. It is the weakest hull in the set (42 of 100) and the one the camera goes closest to: up to 2,744 px long, with 2,812 vertices. |
| Station | **The first station**: `CommandCore` with its lock, `CommandCap`, and one `Collar` on the spine's socket | It is the first screen of every game and the film's last image. It holds the set's best passage (Command's band), its loudest fault (the cage) and the joint every other module repeats. |

The `Keel` completes the first station and follows directly (its radiators, H1; its socket, H3). It is left out of the benchmark so that the benchmark stays small.

## 2. The art brief

One page, from the art director's style guide as amended in the challenge round by the station, material and performance seats.

**The look.** Pale, matte, painted surfaces under one hard star. Dark bands and dark working parts. Amber where people are, and brighter than anything the star lights. Value, form and light carry everything.

*Revised.* The first version said the renderer has no highlights and asked for none. With the renderer open the prototypes say the same of paint: it takes no highlight worth having on a hull of flat faces, and a full metal turns to black with only a star and the ice to reflect. What the open renderer adds to the brief is one rule: **a lit room reads as lit, and a lamp is told by its surround and its glow** (R3, R4, H5). Lit glass and windows stand at about twice their present luminance, in amber. A lamp's face is at the screen's ceiling already and cannot be made brighter without going white, so a lit lamp is an amber face in a dark housing with a halo of a few pixels if bloom is taken; a recovering one is dimmer and has no halo; an unlit one is a dark lens. The first revision asked for a lamp face at three times the sunlit wall. The lead's own draw showed that no amber on this screen can meet it. A highlight on glass and bare metal is an option to be judged in motion on a device (R5). Nothing in the brief depends on it.

**Form.** A thing is a stack of plain working vessels and frames on one axis, each with one job: pressure drum, tank, crate, lattice, dish, bell, radiator. Curves are smooth and structure is faceted, so the eye sorts vessels from frames without a material's help. One primary mass takes most of a part's outline. Command is six-sided and nothing else is.

**Detail is gathered, never spread.**

| Class | Size | Must read at | Where it is allowed |
|---|---|---|---|
| Primary | 8 m and over | the phone's full station, about 6 px | at most three to a part |
| Secondary | 1.5 to 8 m | the tablet's first screen and the Dock shot | in one band, one end or one face; half of every primary face stays quiet |
| Tertiary | 0.25 to 1.5 m | the film only | `SeatShip` all over, Command's lock face, `CommandCap`; nowhere else |

**Numbers the artist can check.**

- Round forms: sagitta times the pixels a metre of the nearest camera is at most 1 px, and at most half a pixel on a form the film holds on. On the benchmarks: bell and bell ring 64 sides, tank caps 32, the lock's rim rings 64 and its hoops 48, the cap's disc 32. *Revised:* smooth normals on these, so that a highlight, if R5 is ever taken, runs as one band and does not step from facet to facet.
- Nothing is thinner than 0.25 m. *Revised:* a member that must be seen in the base view is at least 0.7 m, on four samples a pixel (R1). 1.4 m is the fall-back if the tablet cannot hold them (B4).
- A joint is a dark reveal, a recessed strip of `panel` 0.25 to 0.4 m wide, not a bevel. A bevel stays only where it is two pixels wide in the part's nearest shot. *Revised:* the prototypes give no reason to change this. A bevel earns its vertices by catching a highlight, and paint does not catch one here.
- One real size for each tile, within 15%: windows 6.0 x 2.0 m, hatch 2.4 m, air lock 3.0 m, label plate 2.4 x 1.2 m, grille 3.0 m, seam lines 6.0 m, radiator fins 5 m.
- Plating: one 2.4 m plate module, seams on real joints, a value step of 4% at most, 16 texels a metre on the hull and 64 on the ship's aft 8 m.
- Materials, judged on the side view: three values at 100 px. `accent` on 2 to 5% of the seat's own parts. A `lamp` face only as a strip or ring 0.5 to 0.8 m wide in a `panel` housing; no lamp solid, no lamp touching `hull`.
- Every spine joint is the one socket: 12 sides, r 7.00 m, first vertex at -180 degrees, a reveal ring on the foot.

**The science stays** (D193, D302, D327): no wing or fin; a radiator shows what it is, slats on a manifold with a feed; no plume and a dark bell; the wreck whole and unlit; state told by light.

## 3. What to preserve

| On | Keep | Because |
|---|---|---|
| `SeatShip` | The 30 m length, the hull's box and centre, the belly, two tanks, two radiators aft, the single bell | The film and the lock's staging are cut to them. Whether the outline stays "a slim hull with a canopy" is the owner's decision (backlog B2); the benchmark's first step does not depend on it |
| | The bell's fixed points: throat r 0.756 m at z 12.095, exit inner r 1.686 m at z 15.0; the ventral docking collar; every named point | `MakeExhaust.py`, `Arrival.h` and the lock's staging read them; ADR-073's area ratio and the throat's size in shot 6 rest on the throat's radius |
| | The light of the flight deck: at least 400 amber pixels in shot 7 at 96 s | It is the ship's lit mark in the film and at hand-over |
| `CommandCore` | The six-sided mass; the one dark band that holds every window and the lock; the quiet pale faces above it | It is the family's reference: the review's strongest passage |
| | Its height, its `Top`, the hexagon neck and the radiators on X | The spire stacks on them and the decks' count rides on the radiators |
| `CommandCap` | The stepped roof and three masts | Shot 6 over the cap is the film's best frame |
| `Collar` | `Top` at 14 m; one accent band; that three sites can be counted | The stack's heights and the first screen's count |
| The set | Seven material names, one palette, three shared images, one draw a part | The pipeline; nothing in the milestone needs more |
| The renderer, *revised* | Every tone the star and the ice give: R3's curve leaves light unchanged up to 0.6, and no sunlit face is above 0.65 | The palette, and every measurement this review took, stay true after the renderer is opened |

## 4. The smallest prototype

Three steps, each small enough to judge in one sitting, each ending in the comparison shots of section 6. Stop and review after each. A and R run side by side: A is the artist's, R the engineer's.

**Prototype R, the look (R1, R2, R3, with B5).** *Added in the revision.* In the game, each behind a developer switch, each mirrored in `Tools/ScreenPreview/Render.py`: four samples a pixel; a depth pre-pass or the parts sorted front to back; the curve in place of the clip, with the hue held; lit glass and the window image at three times their present level; an unlit lamp as a dark lens. Measured on the tablet by device checks 2, 10 and 11 before anything is kept. R4's bloom is drawn in the same prototype, on and off, with the lamps' faces at three times when it is on, for the owner's decision. Native captures as built come first (check 14): they show the light a lamp throws on the hull beside it, which no preview here draws, and the levels are fixed after that. This is the least work that makes the station read as lit, and it proves the path every later renderer item takes: shader, mirror, switch, device figure. **The owner approves the look on native captures (check 14) before any surface work on the benchmarks**, because lamp strips, window tiles and housings are built for the light they will be seen in. Prototype A does not wait: a round bell is round under any of it.

**Prototype A, the bell (B1 steps 1 to 5).** On `SeatShip.glb` only: the bell and its ring at 64 sides with the thin lip, the chamber behind the throat, the inner wall in `panel` on a polar unwrap, the tank caps at 32 sides; `Exhaust.glb` regenerated to match, with `MakeExhaust.py` taught to find the chamber's back plate. No hull work, no plating, no thrust frame. This is the least work that removes the review's one unanimous blocker, and it proves the path the rest depends on: a hand-edited `.glb`, `MakeExhaust.py`, `Check.py`, the copied figures in `Arrival.h`, and a redrawn film frame.

**Prototype B, the lock corner (B6, and B3 step 1).** A new `Collar` to the signed design, and Command's lock drum with its collar, latches and 64-sided rims. No work on the other five faces yet. This proves the socket, the quiet site and the tertiary detail of a film face, on the first screen and in shot 8.

**Beside prototype A, no game file touched:** the two candidate hulls of backlog B2, the signed form and the lesser pass, as block-outs in the film's shots 2, 5 and 7 and at 23 px on Command's wall, for the owner's decision.

Only when both prototypes pass, and the hull's form is decided, does the rest of each benchmark follow: the ship's hull, plating and lamps (B2); the lock face's reveals and hatch row, the cap, and the metric on the other five faces (B3).

## 5. Budget

Estimates by the seats; the two loader settings are today's values and not a limit.

| | Today | After the milestone | Note |
|---|---:|---:|---|
| `SeatShip` vertices | 2,812 | 5,700 to 7,800 | Less what its buried faces return: 656 triangles never seen (548 vertices) by the stricter of two counts |
| `Exhaust` vertices | 33 | 65 | 64 sides |
| `CommandCore` vertices | 6,424 | about 8,900 | |
| `CommandCap` vertices | 1,380 | about 1,530 | |
| `Collar` vertices | 2,886 | 900 to 1,100 | |
| **The set** | **94,972** | **98,600 to 100,900** | Over today's byte setting, and at the top of the range over the vertex setting, unless buried faces go or the constants are raised |
| Draws, images, texture memory | 27 parts, 3 images, about 48 MiB | unchanged | No new image, no larger image |
| Lights | 85 in the files | +1 (the cap's beacon); +1 spot if the owner lets the hot face light the bell | |
| The first screen, vertices drawn | 20,259 | about 17,300 | Three Collars at a third of their weight |
| The arrival, vertices drawn | 27,304 | 27,000 to 29,500 | The ship and the lock grow; three Collars shrink |
| Shader, *revised* | Matte, clipped at 1.0, one sample | R3: about ten operations more in a lit pixel. R2: 30% to 45% fewer lit fragments | Counted from the shader, not measured (technical report, section 9) |
| The mesh pass's targets on the tablet's frame, *revised* | 16.7 MiB | 133.3 MiB with R1; 199.9 MiB if R4 is taken with it | Computed from the formats. Less if R2 sizes the targets to the station's region |

No frame time is promised: none has been measured on an ARM64 device. Nothing in the milestone adds a draw or a shadow map except the optional spot. *Revised:* prototype R is the first work in this review that changes what a lit pixel costs, so it is also the first that cannot be kept without a device figure.

## 6. The comparison shots

Each is drawn before and after from the same command, and kept side by side at native pixels. The before frames exist in [`Evidence/Preview/`](Evidence/Preview). Software preview unless marked; the native row is device check 9 and is what approval waits for.

| # | Shot | Frame and crop | What must change |
|---:|---|---|---|
| 1 | Into the bell | `t-arrival-05-bell-072`, crop (940, 600, 1620, 1280): figure 3 | No straight run over 40 px on the rim (122 today); the lip covers part of the face; the inner wall has a contour |
| 2 | Up the bell | `t-arrival-08-upbell-109` and `-114`, crop (950, 523, 1610, 1183): figure 5 | The face seen down a barrel, past a lip; with the owner's leave, the wall brightening with the core |
| 3 | The hero over Hollin | `t-arrival-02-hollin-020`, crop (577, 471, 1487, 1486): figure 2 | No hull face over 150 px without a reveal; a hatch and thrusters that can be pointed at |
| 4 | The lock | `t-arrival-08-upbell-109`, crop (880, 1150, 1680, 1690): figure 6 | A door collar, latches, guide lamps; no facet over a pixel |
| 5 | The first screen, tablet | `t-start`, crop (901, 379, 1673, 1406): figure 1 | Three quiet sockets that still count as three; Command carries the frame |
| 6 | The first screen, phone | `p-start`, whole frame | Each collar's edge share at most Command's (`Evidence/Agent1/EdgeDensity.py`) |
| 7 | The turn-over | `t-arrival-07-side-103`, whole frame | The ship beside Command: both benchmarks in one frame |
| 8 | The ship at home | `d-full-dock-close`, crop (960, 600, 2400, 1280): figure 4 | The seat's ship found without the draw list |
| 9 | Clay turnarounds | Blender: `Shoot3D.py --part SeatShip --view rear --mode clay --px 1200 --width 6 --target 0,0,14`; the six standard views of both parts | Form judged without colour |
| 10 | Native | The film at 33, 72, 95, 105 and 112 s and the first base screen, on the tablet | The same crops, from the game |
| 11 | The three states, *revised* | `t-start`, `t-recovering`, `t-founding-dark`, the station's region of each | Prototype R: lit glass at 1.8 times its present luminance or more, in amber; the recovering lamp faces at no more than 0.75 of the lit ones; with bloom, a halo beside a lit lamp and none beside a recovering one: figure 31 |
| 12 | The Shield's coils, *revised* | `p-full-shield`, crop (290, 250, 500, 570): figure 24 | Prototype R: at four samples each coil is an unbroken ring |

Prototype R is judged on shots 5, 6, 8, 11 and 12, and R4's bloom on shots 1, 2 and 8 with and without it. The prototype sheets of the revision are the "before" of the look: figures 22 to 31 of the [illustrated review](IllustratedReview.md).

## 7. Done means

A benchmark passes when two seats who did not build it score it by the review's rubric at 4 or more in every category and 90 or more of 100, on the comparison shots, with shot 10 in hand. Until shot 10 exists a benchmark can be finished but not approved.

*Revised.* Prototype R passes when the owner has approved the look on native captures and the tablet holds the owner's frame time with R1, R2 and R3 on, at rest, in a drag and through the arrival.
