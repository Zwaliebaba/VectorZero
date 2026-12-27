# Vector:Zero: the base as a station in 3D, and the arrival

**Status.** D397 updates the opening in section 5. Sections 2 to 7 and 9 of the plan for the station, `Archive/3DPlan.md`, moved here whole on 18 December 2026 and kept under their numbers (D335), so that the plan's section 5 and section 5 here name the same text. The plan's brief, its section 1 and its order of work, section 8, are a record in `Archive/3DPlan.md`, which says where each section went.

The owner ruled on the plan on 15 December 2026, and four decisions stand from that day: D296, D297, D298 and D299, in section 2. D302 approves the shapes' direction and the ships' scale, in sections 4 and 9; D303 places a module by its family, in section 3; D330 makes the arrival a film of about two minutes, D333 and D334 settle its warm-up and its wreck, D338 confirms how it is looked round and how its wreck is lit, D351 confirms its polish, D352 gives it the owner's words for who sent the ruler and why the station is brought up, and D353 breaks the second of its lines at its comma, in section 5. The rest is the leader's design, which the owner approves from renders and on the device. Section 9 holds what is still open.

## 2. The decisions

**Decided (D296). A base is a station in orbit round its body, drawn in 3D.** The Mine and the Ice works stand on the surface below it, and every other module is a section of the station. This holds for every base: the home, an outpost and a colony. The frame round it stands: the top bar, the stats, the panels and the sheets (D179). It amends D179's "planet large with diamond sites" and "its body alone", and D194's "the colony lives under domes".

**Set aside:** a spire standing on the ice; every module in orbit, which D193 does not allow a mine; the home alone as a station.

**Decided (D297). The station and the ships are models.** They are files the owner edits and the game reads (D316, below); Blender scripts in the repository built each part first. The bodies stay procedural. It amends D181's "no image assets". The leader recommended a kit of parts generated in the game's own code, and the owner chose models.

**Set aside:** the kit in code; a solid marched in the pixel shader; models made by hand or bought. Hand work has since taken over from the scripts: the files are the owner's (D316).

**Decided (D316). The models are files the owner edits, and the game reads them.** Each part is a file in `GameData/Models/`, a glTF 2.0 binary since D317. The owner edits a part by hand in Blender and exports it over its file, and the game reads the files from beside the executable at every launch (ADR-076). A file that cannot be read stops the launch with its name and line, as a station that cannot be read did before (D308). The scripts wrote the files once, on 16 December 2026, the same geometry byte for byte, and are kept under `Tools/StationModels/Seed/` as a record; run again, they would overwrite the owner's edits. An edit changes a part's shape and not the assembly: the module heights, the Dock's berths and Command's lock stay numbers in the code. **Set aside:** OBJ files baked into the executable as before; `.blend` files baked by Blender; keeping the scripts as the source beside the files. *Amended by D317.*

**Decided (D317). The files are glTF 2.0, and the surfaces' colours are theirs.** Each part is one `.glb`, exported from Blender, in place of the OBJ files of D316. The six surfaces take their colours from the files: hull, panel, glass, truss and accent from a material's base colour, and the lamp from its emission. A material's colour is the same in every part that uses it, so the station keeps one palette, and a file that disagrees stops the launch with both names. The Shield's glow keeps the colour of the [O III] line in the code (D193); its material in a file only marks the part as glow. The colours no longer follow the interface's theme. The places ships dock or stand at, such as the Dock's berths and Command's lock, are named empties in the files. **Set aside:** OBJ with colours read from one shared material file, which Blender's exporter does not write; the glow's colour from the files, which would let it leave the physics.

**Decided (D318). The stack comes from the files.** Every part that stacks carries an empty named `Top`, the height it takes on the spire, and every fixed spot inside a module, such as the Lab's booms or the Shipyard's ends, is a named empty on its part. A taller part pushes the parts above it up, and a module's height is what its parts give. The rules stay in the code: which parts make a module at each level, and how many. **Set aside:** the Tops alone, which leaves the spots inside a module fixed; heights kept in the code.

**Decided (D298). The station is the first expedition's, and it is dark when the player arrives.** The player comes in a small ship that flies itself, looks round freely, docks, and brings the station up with one control. The run begins at that moment. It amends D275's "text only" by this one thing, and D91: a run's first launch opens on the arrival.

**Set aside:** the player's own station, sent ahead; leaving it unsaid; flying the ship by hand; opening already docked.

**Decided (D299). The station is built before G0's build is cut.** The cut waits for it. C-12's runs are made once, on the build with the station, at G0's day 0 and before the cut (D339). The leader recommended building it after the cut, as the art pass's answer, because the first sitting is G0's subject and the pipeline was not yet measured. The owner chose to cut with it.

## 3. The station

**Where it is.** In orbit round Cradle, about 200 km up. The model gives Cradle a radius of 1,700 km and no mass yet. At Europa's density, which is the class D194 gives it, the orbit takes about 2 h 15 min at 1.5 km/s. The station therefore passes into the moon's shadow about ten times a day. Cradle's lit limb fills the lower part of the frame, and Hollin stands in the sky where it truly is. Both are today's planet shader.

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
   ( . . . . . )     the Shield: a field's faint glow round the whole, once built
  ~~~~~~~~~~~~~~     Cradle: the Mine and the Ice works, lit on the ice
```

**Decided (D303). A module takes its family's place.** The station keeps the order of section 3's elevation, from the mast to the keel, whichever site a module was built on: the site the player tapped is not a fixed place on the spire, and the save's sites do not change. A Mine or an Ice works stands on the ice below. A free site is an empty collar with a dashed outline and a "+", and the free collars stand together above the keel, where the station grows.

**Set aside:** each site a fixed deck, which would order the spire by the player's choices and lose the approved order. Command's level sets how many collars the spire has (six to ten, `CommandSites`), so the station grows longer as Command does. A module's level is read as today, "Mine  LV 2", and is also seen: more tanks on the Depot, another ring on the Habitat, two lights a level (ADR-047).

**The diagram is kept, as callouts.** Each deck has a mark and a label to the side of the spire, joined to it by a hairline, alternating left and right. The marks are D209's shapes. They are the tap targets, at today's sizes, and they stay in screen space whatever the camera does. So `Layout().siteMarks`, the site sheet, the hints' targets and the queue's place pills keep working as they are.

**Decided (D304, D324). On a tablet, marks without labels.** A tablet takes the phone's rule: each site's mark with its level badge and no label beside it, so the station is drawn larger between them, and a mark's label shows when that mark is selected. The desktop keeps its columns of labels. A tablet is known by its screen, not by how it is held: one with its keyboard on keeps the tablet's marks, since a desktop's columns of labels would leave its station a third as wide and its limb off the screen (D324). **Set aside:** the labels kept on a tablet, which leave a Command 1 station small until it grows; and labels drawn close beside the silhouette, which would not line up and would move as the station grows.

**Decided (D311, D440). On a tablet, and wherever the middle is short of room, an open sheet covers the Operations rail.** A site's sheet, or any sheet opened over the base screen, takes the rail's place at the right, so the station keeps the middle of the screen at the size it has with no sheet open. The rail comes back when the sheet closes. A 13-inch laptop has a tablet's width and the desktop's three panes, and a sheet beside its rail left the station a strip, with its marks under the panels at the left; so on three panes too the sheet covers the rail where the station would keep less than 120 mm beside it (D440). **Set aside:** the sheet between the stats and the rail, which leaves the station a sliver; and the sheet over the whole screen, which hides the station the sheet is about.

**The camera** rests on one framing a size class. Dragging turns the station; letting go eases it back after a few seconds. Turning is for pleasure and changes nothing that can be tapped. A phone in portrait suits a spire best: it stands the full height with the callouts beside it. A tablet in landscape leans it a little and keeps the stats column clear, as `TheBodyLeavesTheStatsClear` requires.

**States that are seen.** Today's states map onto light, never onto colour alone (D207):

| State (ADR-047) | On the station |
|---|---|
| Free | an empty collar, dashed |
| Planned, waiting | the collar outlined, its place pill |
| Building | a frame of struts round the deck, the progress ring on its mark |
| Operational | the deck lit, two lights a level |
| Output lost | the deck's lights out, its mark in `warning` (UIDesignSystem.md) |
| Under siege | the raiders' ships standing off; the Shield's glow brighter where it is struck |
| Recovering after a sack | the lights at a fraction until output returns (D284) |

**Decided (D305). The Shield is a magnetic field, seen by the plasma it holds.** The field itself cannot be seen. What is seen is the faint glow of the thin plasma it holds, an aurora in small: almost invisible at rest, a pale glow that drifts slowly along the field's lines, and brighter where fire or debris strikes it. It is a rounded capsule that hugs the spire, some 280 m across on a full station and narrower on a short one, and it replaces the lattice; inside it stand the coils that make the field, one a level, which count the Shield's level as D302 counts others. It is drawn as light added over the station, never as a solid surface. The game's name and the Shield's dome sign stay (D198, D201). **Set aside:** an energy bubble, which has no physics (D193); and a sphere some 680 m across, which would draw the station at less than half its size when the Shield is up.

**Decided (D310). The Shield's look.** From C-21's pictures, the owner kept the glow as faint as it is and asked for its drifting filaments to stand out a little more against the even haze, so that the drift reads on a tablet. The coils are drawn thinner and in the hull's dark metal, so that they read as the structure behind the glow and not as the Shield itself. **Set aside:** the glow left as it was; a brighter glow overall, which would make the Shield a solid presence over the station; and one coil whatever the level, which would leave the level to the callout alone.

## 4. The ships

A built ship waits at the Dock's arms as a small solid of its own: the survey ship, the settler, the guard ship and the freighter each get a hull that can be told apart in silhouette. The trader's ship is seen when it calls. Tapping a ship opens the send sheet, as tapping a dart does now. A ship sent backs off the arm and leaves along its course before the map takes it over; a ship arriving does the reverse.

**Decided (D302). Scale.** A station some 600 m tall and ships of 30 to 120 m are drawn in true proportion to each other, which leaves a ship small at the resting view. Opening the Ships panel glides the camera to the Dock, where they are large. No hull is enlarged.

**Set aside:** ships drawn two to three times larger at the Dock.

**Decided (D358). A siege's raiders stand near enough to be read.** By the owner's choice of 18 December 2026, on the models review of that day (`Reviews/2026-12-18-Models`). They hold 700 to 800 m beyond the station, where they held 3 km and were flecks of 22 pixels on the phone. They carry no light of their own, as the wreck carries none, and three pale faces, the fronts of the two engines and of the pod, are what the eye finds on a dark hull. They stay at their true scale (D302). ADR-047 carries it as built: 750 m.

**Decided (D359). Where a ship berths is the view's to say.** By the owner's choice of 18 December 2026. Which berth a ship takes at the Dock is no rule of the game and nothing saved, so the view places ships so that no hull passes through another: a ship takes the first free berth at which it clears the ships two arms above and below it, and the Settler and the Trader do not take Command's berths while there is a Dock. ADR-047 carries the rule as built.

**A reading, in D359.** The visiting Trader takes a free arm that clears, and the line beyond the arms when none does. The review had it on the line.

**The seat's own ship.** The seat is docked at a body or aboard a ship on its flight (`SeatLocation`, D5). When the seat is at home, its ship is the one at Command's lock. It is the small ship of the arrival.

## 5. The arrival and the switch

**It changes no rule.** The run is not yet begun when the game first opens. The arrival is the client's alone: nothing of it is saved, logged or sent.

1. Black, then stars and Cradle's limb, with the station ahead, dark against the star behind it. Hollin is full and behind the player, opposite the star, and the free look finds it: at the run's start Cradle stands on Hollin's sunward side, so a crescent would break D193 (ADR-073). The premise stands as text (D277, D309), and the station is one more thing the first expedition left.
2. The ship closes on a shape that hides stars. The player may drag to look round; the ship flies itself. It takes about two minutes, told in cuts (D330, below), and can be skipped at any moment.
3. Docked at Command, one control: **Bring the station up.** Over it stands the order it carries out: "Your charter: restore the outpost." (D352).
4. Command's own lamps strike first, where the ship is docked; then light climbs from Command to the keel and the mast, the two works on the ice come on below, and the free collars show their outlines (D351). The run begins at the press: 19:00 on day 1, with Command, Mine 1 and Ice works 1 standing (D94). The first hint follows as today: "Your first build: a Shipyard".

A later launch opens on the lit station while the empire is one bound group, and on the system map once a far colony is held (D91, D249). A new base elsewhere comes up the same way without a switch: a settler's two days of founding are the hull going from dark to lit.

**Decided (D315). A run a developer begins opens on its arrival too.** The developer page's new run plays the arrival, as a new run's first launch does, so that the arrival can be seen again without emptying a run folder. The run begins when the station is brought up, as any new run does; the page closes so that the arrival is seen. A player still sees the arrival once, at a run's first launch. **Set aside:** a launch option that replays the arrival over a restored run, which would show a start that run never had.
**Decided (D330). The arrival is a film of about two minutes.** By the owner's choices of 17 December 2026, on the leader's review of the arrival as a film. It was about twenty seconds in one camera move, which had to establish the place, show the burn and cover the docking at once.

- **It is told in cuts.** Each shot's camera is operated (D354, below), with a long lens or a wide one as the shot needs; no move has to carry the camera from one job to the next. The lens is the camera's, so D193 holds.
- **One true course, in real time.** The ship coasts in at the speed its burn begins at, then brakes, turns over and docks as D327 has it. No cut skips time.
- **The premise has three lines (D397).** The first stands over the stars. The next two share the crossing, with a pause between them.
- **The shots, in order:**
  1. Black, then the stars, which the camera pans slowly across, and the first line.
  2. Hollin, full, over the ship's nose, which points back the way it came since it flies tail first; the camera closes on the ship and tilts down to Cradle's limb.
  3. A ship of the first expedition crosses Hollin's face with no light of its own, while the lens closes a little on the two, and the second and third lines play in turn.
  4. The station ahead, a shape that hides stars, seen past the ship from a camera that flies behind it and falls back: the lit ship closes on the dark station (D351).
  5. From 51 to 64 s the camera moves past the dark windows of Command to face the empty docking collar. The collar leads the eye to the engine throat at the cut.
  6. Close on the bell, from ahead of the ship and riding with it, pushing in and going a little round the throat: the core warms to white in the star's light, which falls into the bell: grey, then salmon, then pale yellow, then white, where the ember of shot 9, in shade, goes white, orange, red and out (D333, D334).
  7. From behind Command: the cut finds the ship, on a long lens, where the white core was; the lens widens to the shot's own and is still before the burn (D351). Then the burn, the camera following the ship a moment late (D354).
  8. From the side, wide, the camera closing and going a little round as the ship comes in: the turn-over, which the thrusters push the ship into and out of, and the docking, closing from 240 m to 145 m to show the gap at the lock. The camera comes to rest as the ship does, and the shot holds two seconds on the docked ship (D351, D354).
  9. Docked: the ember. Seen up the bell, the core's face fades from white through orange to nothing, at its true pace, which leaves it white for about 14 s after the cut-off and gone by about 21 s. The camera draws back as it fades, the way shot 6 pushed in. The shot holds on the dark core a little over two seconds (D351). The station is then wholly dark.
  10. A last cut to the whole station, dark, on the camera the base screen rests at. The one control comes up a moment later, and the light climbs by the player's hand (D351).
- **The wreck is seen, and since D423 it can be inspected** by a survey ship docked at Cradle, from the body's card (`Game/Story.md` section 4). It is a fixed object in orbit near the station, seen in the film alone for now (D333): the base view cannot look round, and the wreck lies behind its camera. It shows no light of its own and stands too far off for its state to be read, since showing it opened and stripped would give away the story's first answer (`Game/Story.md` section 5). It adds no rule and nothing to the save. The story's first discovery is made there.
- **The film has a score, and the background waits for the lights.** The score (D437) plays in time with the film and is gone before its last cut, the premise is spoken as each line is laid in (D356), the ship's own sounds carry the approach (D328, D329), the first of them the core's low flow as it warms, some 55 s in (D351), and the background enters when the station is brought up and plays on (`Game/Sound.md`).
- **It is built before G0's build is cut,** which amends D275 as D298 did.

**Decided (D338). A drag turns the camera within a shot, and a cut brings it home,** by the owner's confirmation of 18 December 2026 of the leader's reading. The look round stays (D298), and no shot waits on it.

**Decided (D338). The wreck is sunlit, not a silhouette,** by the owner's confirmation of the leader's reading. Hollin is full because the star is behind whoever looks at it, so a hull seen against Hollin is lit by the same star (D193). What marks it as dead is that it carries no light and turns slowly, with nothing holding it.

**Decided (D333). The film's warm-up, and the wreck seen in the film alone.** By the owner's choices of 17 December 2026, on what the storyboard found. The core can warm no faster than it cools, 83 K/s (D327), so the engine cannot light at a stroke: it comes up from dark to white over some 32 s while the ship still coasts, at a flow of hydrogen too small to brake it. Seen from behind Command that is a point of a pixel, so the warm-up has a shot of its own, close on the bell, before the burn is seen from the station. And the base view cannot look round, so the wreck is in the film alone until the story's first discovery gives the player a way to see it. **Set aside:** the warm-up seen from behind Command only; a look round added to the base view; the wreck as a speck in the base view's frame.

**Decided (D351). The film's polish,** by the owner's confirmation of 18 December 2026 of the leader's readings on the owner's brief of that day, which asked for the film reviewed and refined with its direction, its physics (D193), its story and its rules kept. ADR-073 carries each as built and measured.

- **The film ends on a cut, not a draw-back.** The draw-back lost the ship and the station from the frame while the control already stood, and a press during it snapped the camera. The ember's shot now holds until the core is dark, and the film's last cut is to the whole station, dark, on the camera the base screen rests at. Nothing moves there. The control comes up a second and a half after the cut, and no press, skip or setting moves the camera. A skipped arrival, and one landed by reduced motion, stand there with the control at once.
- **The cut behind Command keeps the eye.** The warm-up's shot ends on the white core in the middle of the frame. The next shot opens on a long lens with the ship in the middle too, large enough to be seen for a ship, then widens slowly to its own lens and is still a second before the burn. The lens is the camera's, so the ship is never drawn larger than the place makes it (D193).
- **The station ahead is seen past the ship.** The camera flies a course of its own behind the ship, a little slower and a little aside, so the ship shrinks ahead of it while the station grows: depth and a closing, with nothing moved but by flying. It falls back from rest to rest, as every shot's camera moves (D354).
- **The wreck crosses alone.** Shot 3's lens is longer, the second line has gone before the wreck reaches Hollin's disc, and the wreck turns once a minute, so that its tumble is seen in the time it takes to cross.
- **The thrusters turn the ship by two pushes.** A push starts the turn, the ship turns at a steady rate, and a push against it stops the turn. The turn takes the six seconds it took, and the bell comes no nearer Command. The thrusters are heard whole for the two pushes.
- **The core's low flow is heard while it warms.** It is the ship's first sound, placed at the bell as the engine is (D328): near silence from the empty lock, present close on the bell, near silence again from behind Command, and gone under the engine as that lights. Before it only the premise, spoken (D356), and the score (D437) are heard, and the background still waits for the lights (D330).
- **The station wakes in the order its power reaches things.** Command first, where the ship is docked, alone for a beat; then the keel, the works on the ice and the collars' outlines, each within a second of the last; then the lit station stands a second and a half before the base screen takes over. The run still begins at the press.

**Implemented for the introduction review (D397).** The second line clears at 32 s. From 34 to 40 s the line about dark ships accompanies the wreck, which turns with the film clock. The station approach opens in silence. The side camera moves closer continuously through docking. A cut still resets a drag. The flight, heat, press and handoff keep their clocks.

Through the crossing and the widening view behind Command, stars keep their directions as the lens changes. A longer lens shows a smaller part of the same sky. See ADR-052 for the projection and the correction to the cloud boundary.

During the approach the Windows arrow rests out of sight after 1.5 seconds over passive content. Movement, a press, focus changes, Skip and the docked controls restore it. The premise and charter use larger lettering and the charter has a darker backing. Judge legibility, the new angle and the mix in C-12. The review records the earlier cut.

**Decided (D352). The arrival's words say who sent the ruler, and why the station is brought up,** by the owner's choices of 18 December 2026. The film never said either, which is the gap the owner named once the story was worked out (`Game/Story-Arc.md`, section 8). Two changes of text, and no more:

- **The second line names StarWatch:** "StarWatch sent an expedition before you, and it never sent word home." The premise is then 31 words, read at the pace it was (D309), and "home" stays the word for Earth (D343). In the film it breaks at its comma (D353, below).
- **The order stands over the one control:** "Your charter: restore the outpost." It comes and goes with the control and answers nothing, so the control is still the only one (D298). The owner chose "the outpost", the word of the tab the film hands over to, over "the post".
- **A governor's charter is named as one.** The chamberlain's hints said "the charter" for the Governor's charter (D90). They now say "the governor's charter" in full, by the owner's choice, so that the word alone is StarWatch's charter to the ruler (D348).

No shot, time or sound changes, and the film says nothing of the war, the enemy, the Dark or the doors (D344).

**A reading, in D352.** How the order is drawn is the leader's: smaller than the control's label, on a plate of the control's width so that it is read over a lit hull, and no part of the film, so that a skipped arrival and one landed by reduced motion show it with the control. ADR-073 carries it as built and measured. It stays a reading until the owner rules on it at G0's day 0, with the film's look (D339), by the owner's choice of 18 December 2026 (D353): whether the plate holds the words over Cradle's lit limb is a question for a real display, which no picture made here answers.

**Decided (D353). The second line breaks at its comma,** by the owner's choice of 18 December 2026. In the film the line is two parts, "StarWatch sent an expedition before you," and under it "and it never sent word home.", on every size, and each part wraps as its width needs: two rows on the tablet and the desktop, three on the phone, where "before you," is a row of its own. The line breaks where its sense does. Left to its width it broke where the width ran out, with "word home." alone on the last row. The words, their count and their time are D352's; the line takes the room it took, to the pixel, so it clears Hollin as it did.

**A reading, in D353.** The break is the film's line's: the whole premise, shown with reduced motion, stays one paragraph without it. Each part is drawn as a text of its own, so no line break is handed to the text system. ADR-073 carries it as built and measured.

**Left as it is (D353).** A window wider than tall and under some 89 mm tall at the tablet's density brings the second line down to Hollin's lit edge (ADR-073). By the owner's choice of 18 December 2026 nothing is done about it: the film plays once, at a run's first launch, and the line stands some five seconds.

**Decided (D354). Every shot's camera is operated,** by the owner's choice of 18 December 2026, on seeing the film run on Windows: it read as an old-fashioned cartoon, the ships at a steady pace before a camera that stood still. The camera rode with the ship or stood still for about half of the film. The ship's steady pace is its coast, which is its true course in real time (D193, D330), so the course, the cuts and the shots' order stand, and the camera is what changes: each shot has one authored move, with eased starts and stops, and where the camera follows the ship it follows a little late.

Each shot's move is the leader's reading of that choice, for the owner to see on a GPU. ADR-073 carries each as built and measured.

- **A move starts from rest and comes to rest.** It begins half a second after the cut, its rate eases up and then down, and it is at rest a second before the next cut. Where the camera follows the ship, behind Command and from the side, it follows from the cut.
- **The stars** are panned across, 9 degrees.
- **Over the nose,** the camera closes on the ship while it tilts down to the limb, so the ship grows against Hollin.
- **The wreck's shot** opens a little wider than its lens and closes to it, Hollin and the wreck growing together.
- **The station ahead:** the camera falls back from the ship as it did (D351), from rest to rest and no longer at one pace.
- **The bell's two shots** push in and draw back. Warming, the camera closes on the bell and goes a little round the throat, so that the bell's wall turns against it; on the ember it draws back the same way.
- **Behind Command,** the camera stays where it is and its lens is still for the burn (D351). It follows the ship a quarter of a second late once the lens is wide, so the ship runs a little ahead of where it is held, by two to three hundredths of the frame's height at the most.
- **From the side,** the camera closes on the docking and goes 9 degrees round it, so that Command turns against the stars, and it leans toward the incoming ship and follows it in. It comes to rest just after the ship does.
- **The last cut** is to a camera that does not move, as D351 has it.

**Decided (D355). The engine is seen: its core's face has a middle and a rim, its light falls on the bell, and the burn has a plume,** by the owner's choices of 18 December 2026, on seeing the film run on Windows: the engine was one plain colour, with no light round it and nothing to tell it by from the side.

- **The core's face** is hotter in its middle than at its rim, and it shows its fuel assemblies, hexagons seven across the throat, each a little cooler at its edge. That is true to a nuclear thermal core (D193). It is seen while the core warms and while it cools. Through the burn the whole face is far brighter than the frame can show, and it is white.
- **The face lights the bell.** Its light falls on the inside of the bell, orange while the core warms and white at the burn. The bell's wall shades the rest of the ship, so the tail takes none. The leader's question to the owner said the light would fall on the tail too, which was wrong.
- **The burn has a plume.** This is the second stated exception to D193; sound is the first (D328). Hydrogen gives no light (D327), so what is drawn is the nearest true thing: the core's own fuel, shed as grains that leave as hot as the core and cool by their own light. It is faint, orange at the bell and red within some 20 m, and it is drawn only while the engine burns, 10 s, starting and stopping with the burn.

What the film shows of it: the face's middle, rim and assemblies and the bell's light close on the bell, in shots 6 and 9; from behind Command the bell white, with the plume a small smear round it, since the camera looks almost up the plume; and the plume from the side for the burn's last 1.7 s, since shot 7 opens 1.7 s before the cut-off.

The leader's readings, for the owner to see on a GPU: the rim 15 % cooler than the middle, and an assembly's edge 12 % cooler than its own middle; the light drawn on the bell alone, which stops short of the station; and how much fuel the plume carries, which is the one figure chosen for the eye and not taken from an engine. ADR-073 carries each as built and measured.

The ship is never eased, sped up or slowed for the picture; the lenses' jobs, the words, the sounds' sources and the last cut are as they were. With reduced motion no shot is played (D331), so no move is.

**Set aside (D352):** "the post", which the leader proposed; another word than charter over the control; and the hints left as they were, for testers to find the two charters confused (`Game/Story-Arc.md`, section 9).

**Set aside (D353):** rows of even width, which part "before" from "you" on the tablet and the desktop; the wrap left as it fell; the charter's line confirmed as drawn before a real display has shown it, or drawn without its plate at the label's size; and, for the short window, the line's type stepped down until it clears, or a smallest window, which would be every screen's and a decision of its own.

**Set aside (D354):** the engine felt on the ship, as a tremor through the burn and a jolt at the cut-off, and a shorter coast, neither of which the owner chose; pictures that move, made before the build; the ship eased or its pace changed for the picture, which D193 rules out; a shake laid on the camera; and a move on the last frame, where the player takes over (D351).

**Set aside (D355):** the core's light on the station, which D327 set aside until its cost is measured and which stands set aside: at the burn it would light a face on its axis, in red, about two thirds as brightly as the star does from 100 m, and seven times as brightly from 30 m; a plume through the cool-down; and a plume of glowing hydrogen, which is not true.

**Set aside (D351):** an authored pull-back from the ember to the whole station, which must travel 450 m and turn 97 degrees, so it is either a move of some seven seconds that delays the control or the whip it replaces, and D330 has no move carry the camera from one job to the next; a clamp seen closing at the lock, since the parts are the owner's files (D316) and carry no moving clamp, and one half a metre long would be 2 px on the phone from the side shot's 230 m; and a sound for the lights, where the music enters (D330).

**Set aside:** about 90 seconds, and about three minutes; no wreck, a wreck in the film alone, and a wreck a ship can be sent to before the cut, which would be a new rule and a change to the save; a storyboard now with the build after the cut, and the design alone with no date; the background's loop under the whole film, and two pieces of music; and the core's cooling left unseen.

## 6. How it is drawn

**From Blender to the build.** The parts are `.glb` files in `GameData/Models/`, which the owner edits in Blender and the game reads at every launch with its own loader (D316, D317; ADR-076, ADR-077). They were first written by scripts, kept as a record under `Tools/StationModels/Seed/`, and until D316 a baker compiled them into the build as one table. R14 stands: Blender is a tool and never ships.

**Materials, no textures.** A part's faces carry one of a few materials: hull, panel, glass, lamp, truss, accent and the Shield's glow, coloured by the files since D317. Light does the rest. Textures can come later without changing the layout. *Amended by D317, D319 and D320: the colours are the files', the lamps light, and the parts carry textures, which add to the layout.*

**Decided (D319). The lamps light what is round them, and cast shadows.** A point or spot light placed on a part in Blender lights the station and the ships near it, falling off as the square of the distance, and goes up and down with its part's lamps (ADR-047, D284). Every light casts shadows, so none reaches through a hull. Out here the star gives 1.3% of Earth's light (D193), so a lamp is often the stronger light on what is near it. The share of a lamp's colour that each lit part takes today stands in for this light and goes when it comes. The first step measures what it costs, on the tablet and on the owner's desktop, and its ADR is written from those figures. **Set aside:** lights without shadows, which would light the far side of a wall; the light of each lamp baked into its own part, which never reaches a neighbour or a docked ship.

**Decided (D320). The parts carry textures.** A part's file may carry three images: a base colour, which multiplies its material's colour so the palette holds; an emission, a pattern of light such as rows of windows, which goes up and down with its part's lamps; and a normal map, fine relief lit by the star and the lamps. An image is the owner's or made by a tool, never third-party art. The images are PNG, inside the part's `.glb` as Blender exports them, as the owner confirmed the same day. The first step measures what the images cost in memory and time on the tablet, and their budget is set from it. **Set aside:** no textures; the base colour alone.

**Decided (D321). The star casts shadows.** Every part and every ship shades whatever lies behind it from the star, on the station and on the ships at it, so a module shades the one below it and a docked ship shades its berth. Valen is the Sun's twin seen from 8.6 AU, a disc of 0.062°, so its shadows are near hard: a caster 100 m off gives an edge about 11 cm wide. The shadow follows the star's direction in the station's own frame, so it moves with a drag or a glide, and its cost is measured on the tablet and the desktop first, by the measure C-30 began (ADR-078). It comes after the textures. **Set aside:** no shadows from the star, which lets the star light faces it cannot reach.

**Decided (D360). The lit look, and what the renderer is opened for.** By the owner's choices of 18 December 2026, on the models review of that day, which found the lit station reading as painted and the pass paying for pixels it never shows. The renderer is opened for three things now, each behind a developer's switch until a device has shown it: four samples a pixel, the depth drawn before the light, and the lit rooms. ADR-072 carries each as built, with its figures.

- **An unlit lamp is a dark lens.** A lamp that is off shows the panel's colour and not its own, so a station without power shows no lamps. This one is the look as built, with no switch.
- **The lit rooms keep their amber.** Lit glass and the windows show three times their light, bent under the screen's white so that their hue holds; nothing lit turns white. Provisional: it stays behind `--lit-rooms` until the owner has seen it on native captures beside the look as built.
- **Four samples a pixel** are the tablet's frame time to decide.
- **The depth first** stays behind `--depth-first` until the tablet's measure says what it saves.
- **Bloom** is taken if the tablet holds it, and with it a lamp's face stands at three times its light and never four. It is not built.
- **The ambient** is left as it is until a device shows the look.

**A reading, in D360.** With the lit rooms on, a lit lamp's face shows `lerp(1, 3, share²)` times its colour, where the owner's answer kept the lamp's level as it is without bloom: under the shoulder a face left at its level would stand below the windows beside it.

**Set aside (D360):** windows and lamps that clip to white; and, held as options with their bounds, a highlight and an occlusion term, the review's R5 and R6, which came back small on this set.

**Decided (D365). Plating is drawn by the shader, always.** `hull` and `panel` faces that lie on the sheet's plain tile, one flat colour, are drawn as plates 2.4 m by 1.2 m in a brick course, with a dark groove between them and each plate's value a little its own. It is the review's R7 as prototyped, without the groove's tilt of the normal. The owner asked for it on 18 December 2026, and for it on at every launch, after being told what the review measured: that it shows in the arrival's close shots and not at the base view's distance, that it is an even grid on every face, and that it runs across round forms. It has no switch. Built; nothing of it has run on a GPU (ADR-072 has the figures).

**The renderer gains** a depth buffer and one lit pipeline for triangles. The planet, the star and the text stay as they are, and the station is drawn over the body's disc.

**Decided (D307). The station's views have the system map's sky.** Behind the station, on the base screen and in the arrival, the stars are the system map's, laid on the sky by direction (D223, ADR-052), in place of the base screen's flat field. They stay fixed to the sky, so they move as the camera turns or glides to the Dock (D302) and in the arrival's free look, and never with the screen. They are faint, and dimmer while a sunlit moon or station fills the view, as an eye or a camera sees them at 1.3% of Earth's light (D193). **Set aside:** stars in the bench alone, which leaves the base screen's flat field to slide with the screen once the camera moves; and more or brighter stars, which the light out here does not allow.

**Decided (D312). Light is shown as it is.** The 3D passes light in linear terms, and what they draw is encoded to sRGB on its way to the screen. This covers the station, the ships, the bodies, the limb and the Shield's glow, on the base screen, in the arrival and on the system map. Until now a lit value went to the display unencoded, so whatever lay in shadow or in low light showed several times darker than it is. The ice in low sun read 9 of 255 where it should read about 38, and the backlit station's fill of 6 percent read near black. The interface, its panels, text and marks, keeps its colours exactly. Shadows and terminators come up on every 3D view, the base screen's approved look among them, so the owner sees before and after. **Set aside:** leaving it as it was; and doing it in the art pass after the cut. **Confirmed the same day:** C-25 keeps the far discs' look, the system map's planets and Hollin, because their palettes were tuned in display space; the owner had them re-authored for linear light before the cut, as C-27, rather than left to the art pass or kept as tuned art.

**The pipeline's cost on the devices is not yet known.** C-14's spike is built and ADR-072 is written from it, with the Shield's figures on x64 measured. The rest of x64 and the ARM64 tablet wait on the owner's runs at G0's day 0 (D339).

**Previews on Linux.** Blender renders the parts for the owner's approval. The screen's preview draws the parts' files with a small software rasterizer, as it mirrors the shaders today.

**Frames at rest.** Today the screen does not redraw to animate. The station keeps that: it draws when something changes or is dragged, and stops a few frames after it settles (ADR-072).

**Decided (D306). The Shield's drift is the one exception.** While a built Shield is on screen, the view redraws at a low rate, about 15 frames a second, enough for its slow drift; it stops when the Shield is off screen or not built, and a drag, a glide or a siege draws at the display's rate as before. Its cost in battery on the tablet is measured with C-21. **Set aside:** a drift only while the screen already redraws, which leaves the Shield still on a quiet screen; and the display's full rate, which costs the most.

## 7. What it replaces, and what it keeps

**Kept:** the top bar, the stats, the queue and Ships panels, the Operations panel, every sheet, the hints, the rules, the save, the wire, and the system map.

**Replaced:** the body with its marks inside `BaseScreen`, the darts on their orbit, and the walls' ring.

**Decided (D308). One base screen, and no bench.** The station is the base screen at every launch, with no flag. The old screen, the body with its marks, goes, and so does its use as a fallback: a build whose station's models cannot be read or drawn stops at launch with a message. The developer bench of C-14 goes as well, with `--station`, `--station-msaa`, its keys and its readout. What is left to measure on a device is measured on the base screen, from `--frame-log`'s line a frame and with PIX. **Set aside:** the bench's keys moved onto the base screen under `--dev`, and the old screen kept for a GPU that cannot make the mesh pipeline.

**The handoff from the map** (ADR-050) gains one more step of detail by approach (ADR-051): the glide to Cradle goes on to the station in its orbit, at the station's true place round the moon.

**Other bases** (D296). An outpost on Veil and the colony at Marrow use the same parts, shorter: fewer collars, and Command stops at 4 (D314).

**Tests and previews.** `BaseViewTests` reads marks from the layout and taps their centres, and the preview's scenarios of the base are drawn from the station.

## 9. Risks, and what is open

- **The pipeline is not yet measured on the tablet.** C-14 went first and alone for that reason. If its figures are bad on the tablet at G0's day 0, the fallback is the station drawn once to a texture and redrawn only on change.
- **G0 measures a longer opening.** The arrival adds about two minutes before the first build since D330. `Tools/G0Report` must still read the first sitting as it does, and C-39's tests hold that it does.

**Decided (D302). The shapes' direction.** From C-15's first renders, the owner approved the stacked spire, its order from the mast to the keel (Array, Lab, Command, Dock, Habitat, Shipyard, Depot, the keel), and levels shown as a count of tanks, rings, dishes and arms. Under D193 the leader returned three corrections the same day: no wings or fins on a hull, a fission reactor at the keel in place of solar arrays, which would gather 18 W/m² out here, and radiators where heat is made.

**Decided (D336). The revised renders are approved.** The owner approved the renders made after D302's corrections: no wings or fins, a fission reactor at the keel, and radiators where heat is made.

**Decided (D357). The models' corrections.** By the owner's choices of 18 December 2026, on the models review of that day (`Reviews/2026-12-18-Models`), whose backlog names each:

- **The free site** is a length of spine with six stub arms, each ending in a housing with a lamp strip, lit while the site is planned. Built.
- **The build frame** is four corner gantries and no longer a closed cage: open along X and along Z, where radiators, arms and booms reach out, with plain node blocks and a work-lamp strip up one post of each gantry, lit while the build runs. Built.
- **The free site and the build frame carry patterned tiles again (D363).** Their rebuilds left every face on the sheet's plain tile, one flat colour, where the parts they replaced had clamps, access panels and grilles. The owner asked on 18 December 2026 whether other textures were missing, was told of these two, and asked for the tiles back. The free site has an access panel on each of the six spine faces that carry no arm, and a clamp under each arm and on each of the twelve faces above the band. The build frame has an access panel and a grille, twice over, up each side of its four lamp housings. Where each tile stands and how large is the leader's reading: the owner chose the kinds of tile and the two parts, and was sent the picture. They are fine detail: at the base view's distance on the tablet a tile is 13 pixels across, and on the frame it is dark on a dark housing (ADR-047 has the figures). Built.
- **The seat's ship's bell** has 64 sides, a thin lip and three hoops, and its two side tanks 32, on the figures the arrival's engine is drawn by, which do not move (ADR-073). Built. A chamber behind its throat is chosen (D366) and built: the owner chose it on 19 December 2026, told that it takes from the light D355 put on the bell, and was sent its picture that day. It is a barrel of the throat's radius, 0.6 m deep, closed by a plate, and the hot face stands at its back. The exit, the area ratio and the plume do not move. The light's error against a true disc widens from 0.92 to 1.36 to 0.77 to 1.71 (ADR-073).
- **The bell's inner wall is dark and ribbed (D362).** It is `panel` on the sheet's ribbed tile, 32 ribs from the throat to the exit with two straps round. The owner was sent the two walls drawn side by side, and on 18 December 2026 said of the dark ribbed one that the game should look like it. The leader read that as the choice, and the owner confirmed it the same day by asking for it on main. It takes from the light D355 put on the bell, and the owner chose it seeing that: the wall stands far darker under the warming core than the wall in `truss` did, and is still white through the burn (ADR-073 has the figures). Built.
- **Accent is the seat's.** It is kept for the seat's own station and ships: the Trader and the Raider carry none. Built for those two. The stronger blue is (0.16, 0.42, 0.66), where it was (0.25, 0.39, 0.51), in every file (D366): the owner chose it on 19 December 2026 from the first screen and the seat's ship from astern drawn in today's blue and the review's two candidates. Built. The bands on the seat's own parts are moved (D368): the Guard's two flank walls, 905 m2 and wholly accent, are `hull`, so it is 5.5% accent where it was 16.5%, 5.0% of what of it can be seen, and keeps its blue edge strips along the wedge. The seat's ship came to 4.3% when its hull was rebuilt (D367).
- **The radiators go pale (D366).** Every face on the sheet's fin tile is `hull` where it was `panel`, in every part but the Raider, which D358 holds dark: the owner saw the keel and the seat's ship both ways and chose pale on 19 December 2026. That every radiator follows the two in the picture, and the Raider's not, is the leader's reading. Built: 7,390 m2 in 11 parts. Their form is slats on a manifold (D369), the review's: a slat 0.25 m thick and about 5 m along the manifold, 0.5 m from the next, the board's whole depth away from it, its broad faces lengthwise tubes with no cross line. The Keel's boards are six slats each, the Command deck's four, the Settler's four, the core's, the Habitat's, the Freighter's and the Survey ship's two, and the seat's ship's, the Guard's, the Trader's and the Raider's one. The leader's readings, where the review's sentence does not fit every board: where a spar already runs along the boards' shared long edge (the Keel, Command's core and its decks) it is the manifold and the rails on the far edges the return; elsewhere the spar across the board's middle goes, and a pipe, 0.6 m on the Habitat and 0.35 m on ships, runs along its root edge, where its block, the feed, meets the body, or along the forward edge, in to the body, where the board is one slat; and the tubes are a band of the fin tile with no rib, so the sheet the files share is not repainted. Built. No board of Command's core shows the review's five slats: at 5 m a slat its 12 m holds two.
- **The seat's ship's hull narrows forward (D366).** The owner saw today's hull and the review's two block-outs in the film's second, fifth and seventh shots and at its small sizes in play, and on 19 December 2026 chose the one that narrows forward. Built (D367): a crew drum 3.4 m across with four windows, a neck, and the body 3.88 m across as before, closed aft by a skirt to the bell's block. The bell, the engine's figures and the ship's bounds do not move. The tanks move 3.5 m aft and stay `hull`, by the owner's answer, so the ship is 4.3% accent where it was 16.0%. The four lights of the lamp pods the block-out drops stand along the roof's lamp trough, by the owner's answer (ADR-047).
- **The seat's ship carries its fittings (D402).** Each tank has two bands over its struts, a tensioner and two tie rods per band, a fuel line with a valve from its after dome to the engine block and a pressurant line along its length. A coolant manifold round the bell's neck feeds each radiator through a supply and return line. The bell has 24 outer ribs ending in gussets at the lip. Each of the aft skirt's twelve faces has two insulation panels. The bell, engine dimensions and ship bounds remain as measured in ADR-073. The structure and lines use `truss`, the fittings and insulation use `panel`, and the tanks stay pale (D366). Each tank carries a caution hatch and an access line on its belly side. Four of the skirt's panels carry thermal grilles. The hatch lettering stands upright in the sixth shot, which sees the ship belly up, and upside down in the ninth. The ship carries no `VZ//CRADLE` plate. The layout and material choices are open for the owner's review.
- **Heat wear and reflections on the arriving ship (ADR-089).** The engine bell darkens to charcoal at the lip. Patches of heat staining cross the collar and fade on the inboard shoulders of the pale tanks. Each dome has its own radial seams and a bolted ring round the caution hatch. This wear stays with the ship when the engine cools. During the arrival the star and the ground reflect most sharply in exposed metal and glazing. The lined bell catches a broad return from the hot core, which fades with the existing light. The wreck retains its earlier finish.
- **The station's surfaces (ADR-089).** Command has recessed service grilles, fasteners and panel seams. The keel and free collars have segmented jackets. The lock on Command and the Dock arms carry graphite cuffs worn at the contact edges. Reflections move with the camera in the arrival and in play. An unpowered station still has no interior light.
- **The Shield's coils** wait for a device's frame at four samples. D310 stands until then.
- **The lettering reads.** Every lettered tile that was mapped mirrored is turned the right way round, and "AIR LOCK" stands upright on Command's lock door, the Dock's arm and the Freighter's two doors. Built. The door's re-cut to a 3.0 m tile, and the rest of the lock face, are not.
- **A Depot's tanks stand in two columns.** A tier's `Top` no longer turns the tier above it 60 degrees on, so a Depot of six shows two columns of three and its level is a count, where its tanks stood at six bearings and hid one another. The turn is the file's (D318), and it reaches nothing above the Depot. Built. The Lab's booms stay at 6.5, 12 and 17.5 m: the review asked for 4 and 20 m, which are the drum's shoulders, where a boom's root, 3.4 m tall, would stand half on the drum and half over the cone below it, and the mounts the drum carries would have to move with it. That is a change to the drum and not to two points, and it is open.
- **The models have no budget (D403).** The loader refused the parts together past 100,000 vertices and 6,500,000 bytes. ADR-072's draft set the first figure with no measure behind it, and D322 and D357 kept it. On 20 December 2026 the owner asked who had set it, was told that, and ruled that it is not needed and goes completely. The loader and `Check.py` refuse no set for its size; `Check.py` still prints the counts. What a vertex costs a frame is shadow-map work, which no device has measured (ADR-072), and nothing now stands in for that measure. The faces no view can see are out of the files all the same (D357): 14,565 triangles and 5,749 vertices came out of 23 files, by a rule that takes only what lies inside a part's own closed solids, where no eye and no light reaches (ADR-072). It is fewer than the review's 29,516, which were counted by sampling directions, and of which its own test found 52 that a camera met through a slit: a face a part hides only in part, or behind an open shell, stays until the part is rebuilt.

**A reading, in D357.** `truss` is darker, (0.24, 0.245, 0.25) where it was (0.352, 0.353, 0.35), the middle value between hull and panel: the review's, applied by the leader in every file without a question to the owner. And the Trader's accent became `truss`, where the review left it between `panel` and `truss`. In the build frame: the gantries stand 2.8 m further out than the old cage's faces, which opens the gates to 30 m; each has two braces that cross, in two layers, where the old face had two that met at a node half way up; and each lamp housing shows a strip on its outer and its inner face, eight lit faces for the review's four strips, so that one is seen from either side. Its lamps burn at the station's share, a quarter while it recovers (D284).

**Open, for the owner:** the lit look on the device, from C-14, in C-12's runs; and with it, D360's three switches: the lit rooms beside the look as built, the frame time at four samples, and what the depth drawn first saves.
