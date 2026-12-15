# Vector:Zero: the base as a station in 3D

**Status.** A proposal by the leader, written on 15 December 2026 from the owner's brief of that day. Nothing here is decided, and no number of the log covers it. Section 9 lists the decisions it needs; each becomes a row only when the owner rules.

**The owner's brief.** The home base is today a 2D planet with boxes. It becomes a station like the reference picture: a tall dark spire in space. The player arrives in a small ship, finds it dark, and switches it on. The modules of today are then built on it. Ships that are built are seen as 3D ships, waiting to be sent. The solar system and the game's logic do not change.

**The reference picture** is a screenshot of another game's station. It sets the mood: a vertical stack of sections, backlit, dark, with fine antennae. The station drawn here is our own shape. Nothing of the picture's model is copied.

## 1. What stands in the way

Four facts decide most of this plan. Each was read from the tree.

1. **The renderer cannot draw a solid.** It has no depth buffer and no triangle mesh: every pipeline draws quads, and a planet is a sphere worked out in the pixel shader (`Renderer.cpp`, ADR-041, ADR-045). The game holds no asset at all besides the glyph atlas. A station needs a new pipeline, and it is the first engineering decision.
2. **The base screen is a diagram that works.** Ten fixed sites, marks shaped by family, labels, targets of 9 mm, and a form for the phone (ADR-047, D209). A solid hides its far side and overlaps itself. The station must keep every site in sight and in reach without turning it.
3. **A station is not where the design put the base.** Cradle is an ice moon and "the colony lives under domes" (D194). A Mine and an Ice works do not sit on a spire in orbit, and D193 holds every picture to the right physics.
4. **The first sitting is what G0 measures.** An arrival and a switch come before the first build, inside the thirty minutes D50 and D184 laid out. The build for G0 is about to be cut (C-13).

## 2. The station

**Where it is.** In orbit round Cradle, about 200 km up. The model gives Cradle a radius of 1,700 km and no mass yet. At Europa's density, which is the class D194 gives it, the orbit takes about 2 h 15 min at 1.5 km/s. The station therefore passes into the moon's shadow about ten times a day. Cradle's lit limb fills the lower part of the frame, and Hollin hangs behind. Both are today's planet shader.

**Why the dark is honest.** At 8.6 AU the star gives about 18 W/m², one seventy-fourth of what Earth gets. An unlit hull out here is a silhouette against the limb, as the brief's picture is. The night side of every orbit is darker still.

**What goes where.** The Mine and the Ice works stay on the moon, as D194 has them: they are seen as two lit works on the surface below, with a lifter's track up to the station. Everything else is a section of the spire.

```
        |            the Array: mast and dishes
       [#]           the Lab
      [###]          Command            <- the core: the first lit, the ship docks here
   --[#####]--       the Dock: arms; ships wait here, nose out
      [###]          Habitat rings
      [###]          Shipyard: an open frame, the hull in build seen inside
     [#####]         Depot: tanks and holds
       [#]           the keel: the lifter's berth
        |
   . . . . . . .     the Shield: a faint lattice round the whole, once built
  ~~~~~~~~~~~~~~     Cradle: the Mine and the Ice works, lit on the ice
```

**Sites become decks.** A site of today is a place on the spire, in a fixed order from top to keel, and "never moves as the base grows", as now. A free site is an empty collar with a dashed outline and a "+". Command's level sets how many collars the spire has (six to ten, `CommandSites`), so the station grows longer as Command does. A module's level is read as today, "Mine  LV 2", and is also seen: more tanks on the Depot, another ring on the Habitat, two lights a level (ADR-047).

**The diagram is kept, as callouts.** Each deck has a mark and a label to the side of the spire, joined to it by a hairline, alternating left and right. The marks are D209's shapes. They are the tap targets, at today's sizes, and they stay in screen space whatever the camera does. So `Layout().siteMarks`, the site sheet, the hints' targets and the queue's place pills keep working as they are.

**The camera** rests on one framing a size class. Dragging turns the station; letting go eases it back after a few seconds. Turning is for pleasure and changes nothing that can be tapped. A phone in portrait suits a spire best: it stands the full height with the callouts beside it. A tablet in landscape leans it a little and keeps the stats column clear, as `TheBodyLeavesTheStatsClear` requires.

**States that are seen.** Today's states map onto light, never onto colour alone (D207):

| State (ADR-047) | On the station |
|---|---|
| Free | an empty collar, dashed |
| Planned, waiting | the collar outlined, its place pill |
| Building | a frame of struts round the deck, the progress ring on its mark |
| Operational | the deck lit, two lights a level |
| Output lost | the deck's lights out, its mark in `needs` |
| Under siege | the raiders' ships standing off; the Shield's lattice bright |
| Recovering after a sack | the lights at a fraction until output returns (D284) |

## 3. The ships

A built ship waits at the Dock's arms as a small solid of its own: the survey ship, the settler, the guard ship and the freighter each get a hull that can be told apart in silhouette. The trader's ship is seen when it calls. Tapping a ship opens the send sheet, as tapping a dart does now. A ship sent backs off the arm and leaves along its course before the map takes it over; a ship arriving does the reverse.

**Scale.** A station some 600 m tall and ships of 30 to 120 m, drawn in true proportion to each other, leave a ship small at the resting view. Opening the Ships panel glides the camera to the Dock, where they are large. The lengths are working figures.

**The seat's own ship.** The seat is docked at a body or aboard a ship on its flight (`SeatLocation`, D5). When the seat is at home, its ship is the one at Command's lock. It is the small ship of the arrival.

## 4. The arrival and the switch

**Proposed, and it changes no rule.** The run is not yet begun when the game first opens. The arrival is the client's alone: nothing of it is saved, logged or sent.

1. Black, then stars, Hollin's crescent, and Cradle's limb. The premise stands as text (D277, D288).
2. The ship closes on a shape that hides stars. The player may drag to look round; the ship flies itself. It takes about twenty seconds and can be skipped.
3. Docked at Command, one control: **Bring the station up.**
4. Light climbs from Command to the keel and the mast, the two works on the ice come on below, and the free collars show their outlines. The run begins at this moment: 19:00 on day 1, with Command, Mine 1 and Ice works 1 standing (D94). The first hint follows as today: "Your first build: a Shipyard".

A later launch opens on the lit station. A new base elsewhere comes up the same way without a switch: a settler's two days of founding are the hull going from dark to lit.

**Not proposed:** flying the ship by hand. This is a game of visits and of light that is hours old; a stick would be a second game, and a worse one on touch.

## 5. How it is drawn

Three ways were weighed.

| | A. A kit of parts in code | B. Models made in a tool | C. A solid in the pixel shader |
|---|---|---|---|
| What it is | Sections generated from profiles: prisms, turned shapes, trusses, tanks | glTF files from Blender, loaded at start | One quad; the shader marches a distance field |
| New in the renderer | A depth buffer, vertex and index buffers, one lit pipeline | The same, plus a loader, textures and an asset step in the build | Nothing but one shader |
| The preview on Linux | A small software rasterizer fed by the same generator | The same, plus the files | A numpy mirror, as today |
| Who makes the art | The code; the owner approves shapes | Someone models every part and every level | The code |
| Risk | The look is only as good as the kit | An art pipeline the project does not have | Cost on a phone-class GPU, unmeasured |

**Recommended: A.** It keeps D181's rule of no image assets, gives a station that grows by level without a model for every level, and fits the picture, which is a stack of turned and eight-sided sections. The generator is plain C++ with no Windows in it, so it is tested and previewed on Linux like the rest.

**The pipeline's cost is not known.** ADR-045's figures are estimates, and this adds a depth buffer and lit triangles on the ARM64 tablet. An ADR's figures are measured. So the first step is a spike on the device, not a design.

**Frames at rest.** Today the screen does not redraw to animate. The station keeps that: it draws when something changes or is dragged, and stops a second after it settles.

## 6. What it replaces, and what it keeps

**Kept:** the top bar, the stats, the queue and Ships panels, the Operations panel, every sheet, the hints, the rules, the save, the wire, and the system map.

**Replaced:** the body with its marks inside `BaseScreen`, the darts on their orbit, and the walls' ring.

**The handoff from the map** (ADR-050) gains one more step of detail by approach (ADR-051): the glide to Cradle goes on to the station in its orbit, at the station's true place round the moon.

**Other bases.** An outpost on Veil and the colony at Marrow use the same kit, shorter: fewer collars, and Command stops at 4 on a small body.

**Tests and previews.** `BaseViewTests` reads marks from the layout and taps their centres, so its 86 tests should hold if the layout's meaning holds. The 53 preview scenarios of the base are remade, and their phone taps at fixed pixels move.

## 7. The order of work

Each step is one pull request unless it says otherwise.

| # | Step | Done when |
|---|---|---|
| 0 | **The spike, on a branch that is not merged.** A depth buffer, one lit pipeline, one dark and one lit spire of plain sections | The owner runs it on the tablet and on x64; frame time at rest and in motion is measured; ADR drafted from the figures |
| 1 | The kit and the station's generator, in portable C++ | Deterministic; tested on Linux; the software preview draws it |
| 2 | The station in `BaseScreen` behind the same layout, with callouts | Every existing base test passes; three size classes previewed |
| 3 | The states of section 2, and the Shield | A scenario for each state |
| 4 | The four hulls at the Dock; tap to send; leaving and arriving | Send-sheet tests unchanged; a ship is told from another in silhouette |
| 5 | The arrival and the switch; the first hint after it | The run's first save is byte for byte today's; G0Report reads the first sitting as before |
| 6 | The handoff from the map, and the other bases | The map's tests; Veil and Marrow previewed |
| 7 | The art checklist, and the owner's device run | The owner's pass |

## 8. Risks

- **It lands on G0.** Anything merged before the cut changes what the newcomer sees first and what the first sitting measures. See question 1.
- **The look disappoints.** A kit can read as crates on a pole. The spike shows the lit look early, and the owner approves shapes before step 2.
- **Reach on a phone.** Ten callouts beside a spire at 70 mm are tight. If they do not fit at 9 mm, the phone keeps a list beside a smaller spire.
- **Cost on the device.** If the spike is too dear, the fallback is the station drawn once to a texture and redrawn only on change.
- **The fiction moves.** A base in orbit amends D194 and the frame of D179, and what a dark station implies is a matter for the story.

## 9. The decisions this needs

1. **When.** Before the cut, or after G1B as the answer to the art-direction pass (D173, A-10). *The leader recommends after, with the spike now.* The first sitting is G0's subject, and this is weeks of work on a pipeline not yet measured.
2. **Where the base is.** In orbit with the works on the ice, as drawn here, or a spire standing on the ice. *Recommended: orbit.* It amends D194.
3. **Whose station it was.** Left dark by the first expedition (D277), or the player's own, sent ahead. The first is the stronger opening and is a story decision (D274, D275). *Recommended: the first expedition's, decided with the story.*
4. **How it is made.** A, B or C of section 5. *Recommended: A, confirmed by the spike.*
5. **The arrival.** Self-flown with a free look, as here, or flown by hand.
6. **Which bases.** Every base, or the home alone at first.
7. **Scale.** True proportion between station and ships with a glide to the Dock, or ships drawn large.

With these, the pages to amend are `Overhaul.md` 2.4 and 2.5, `UIDesignSystem.md` 7 and 10, `Game/System-Map.md`'s handoff and `Game/Story.md`; ADR-041, ADR-047 and ADR-050 gain amendments, and the pipeline gets an ADR of its own.
