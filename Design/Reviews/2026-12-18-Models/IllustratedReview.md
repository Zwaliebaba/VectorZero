# Illustrated review

Model review of 18 December 2026, revision `34d49ca7`. The pictures behind the verdict in the [executive review](ExecutiveReview.md). Each figure says what kind of evidence it is, which frame it came from and what was observed in it. What the review proposes to do about it is kept apart, in a line that names the item of the [production backlog](ProductionBacklog.md).

## How to read the pictures

**There is no native GPU picture in this review.** No Windows machine or GPU was available. Every picture is one of two kinds, and the label is in each caption:

- **Software preview**: the game's own screens, cameras, layout and assembly code, drawn by `Tools/ScreenPreview`, a Python mirror of the game's shaders, at one sample a pixel as the game ships. It leaves out the lamps' point lights and their shadows. It shows what is on screen and how large, and the game's flat Lambert shading. It is probably right about form, size, texture and star shadow, and it says nothing about lamp pools, frame time or the GPU's filtering.
- **Blender**: Cycles renders of the same `.glb` files. Good for form, topology and layout. Its `star` pictures use roughness and metal that the game never reads, so they show a darker, glossier surface than the game draws: figure 12.

- **Software preview, review prototype** (figures 22 to 31, added in the revision of 18 December): the same frames drawn again from the same draw lists by a scratch copy of the preview's renderer with one or more terms the game does not have. Each tile's label names the term. They show what a renderer change would do to the picture. They are not the game, and they say nothing of what a term costs on a device.

Native output is the authority for final appearance. Until the captures listed in the [technical report](TechnicalReport.md), section 7, exist, read every figure here as the best evidence available and not as the last word.

**Sources and how to repeat a picture.** Unaltered frames are in [`Evidence/Preview/`](Evidence/Preview) (116 game frames, each with its draw list) and [`Evidence/Blender/`](Evidence/Blender) (486 frames of the 27 parts). The command, scenario and actions of every game frame are in [`Evidence/Preview/Shots.log`](Evidence/Preview/Shots.log); the camera and scale of every Blender frame in the `Shots-*.log` beside it; tools, versions and settings in [`Evidence/README.md`](Evidence/README.md). A crop keeps its source frame and crop box in its file name or its caption. Figures 1 to 4 are copies with numbered marks drawn on them by [`Evidence/Tools/Figures.py`](Evidence/Tools/Figures.py); the unmarked crops are in [`Evidence/Lead/`](Evidence/Lead). An enlarged picture says so, and its native crop is beside it in the same folder.

## Part A. What was observed

### Figure 1. The first station a player owns

![Figure 1](Illustrated/F01-Start-Station-Tablet.png)

Software preview. `Evidence/Preview/Gameplay/t-start.png`, tablet 2560 x 1706, crop (901, 379, 1673, 1406), native pixels.

Observed: the composition is clear and the family is recognizable. Command's dark band is the best passage in the whole set: one zone that carries every window and the lock. Against that, half of the picture is three identical cages, the radiators read as solar arrays, the aerials break up, and nothing in the frame is finished more finely than a module's panel lines. It reads as a clean toy, not as a place.

Proposed: B4 (thin members), B6 (Collar), H1 (radiators), H2 (palette).

### Figure 2. The hero of the film at 900 pixels

![Figure 2](Illustrated/F02-Hero-Ship-Shot2.png)

Software preview. `Evidence/Preview/Arrival/t-arrival-02-hollin-020.png`, tablet, crop (577, 471, 1487, 1486), native pixels. The black band at the foot is the film's caption bar.

Observed: the largest any ship is ever drawn outside the bell shots, and the model has nothing to show at that size: a loft of flat faces, a 16-sided bell, 12-sided tank caps on blank blocks, one dorsal port. The whole ship is 2,812 vertices; the Settler, which the film never shows, has 10,744.

Proposed: B1 (engine section), B2 (hull at film distance).

### Figure 3. Into the bell

![Figure 3](Illustrated/F03-Bell-Shot5.png)

Software preview. `Evidence/Preview/Arrival/t-arrival-05-bell-072.png`, tablet, crop (940, 600, 1620, 1280), native pixels. Source crop: `Evidence/Agent4/Crop-t-arrival-05-bell-072-940-600-1620-1280.png`.

Observed: the film's signature image, held for about 24 seconds over shots 5 and 8, is a 16-sided cone with a flat coloured disc in it. The lead counted 16 vertices on every ring of the bell from the file. Five seats found it independently; it is the one defect every seat that saw it called a blocker for the film.

Proposed: B1.

### Figure 4. The Dock of a fully built station

![Figure 4](Illustrated/F04-Dock-Full-Station-Desktop.png)

Software preview. `Evidence/Preview/Gameplay/d-full-dock-close.png`, desktop 3200 x 2000, crop (960, 600, 2400, 1280), native pixels. Ship positions from `Evidence/Metrics/ApparentSizes.csv`.

Observed: this is the richest view the game has, and the hulls hold up better here than the hero does in the film: seven classes, each told apart by its large masses. Three things spoil it. Ships on neighbouring arms pass through each other (326 to 2,080 edge crossings a pair by the performance seat's count). The player's own ship is the hardest thing in the frame to find. And the shadow side of every hull is black; whether the lamps lift it cannot be judged without a device.

Proposed: B8 (berths), H6 (the seat's ship at home), H10 (the hull family). The shadow side waits for a native capture (B9).

### Figure 5. The hot face through shot 8

![Figure 5](Evidence/Agent5/Challenge/t-arrival-08-upbell-109-114-bell-native.png)

Software preview. `t-arrival-08-upbell-109` and `-114`, tablet, crop (950, 523, 1610, 1183), native pixels. Sheet by the material seat.

Observed: the disc is 216 px across on the tablet and goes from clipped white to one flat orange in five seconds, while the wall beside it stays the same dark grey, (47, 44, 39), to the level. A hot body of one temperature is rightly one colour; the fault is that it lights nothing. The technical seat measured the face at 5,226 times the clip at full power, so nothing can be drawn inside it without a lower exposure: the structure has to come from what stands round it. The 16-sided throat round a 32-sided disc is the bell's fault again.

Proposed: B1.

### Figure 6. The lock the film ends against, and its lettering

![Figure 6a](Evidence/Agent4/Crop-t-arrival-08-upbell-109-lock-880-1150-1680-1690.png)

Software preview. `t-arrival-08-upbell-109`, tablet, crop (880, 1150, 1680, 1690), native pixels. Crop by the technical seat.

![Figure 6b](Evidence/Agent3/P05-crop-text-x4.png)

Blender, albedo mode. Command's lock door, from `Evidence/Agent3/P05-CommandCore-door-albedo.png`, enlarged four times; the native crop is `P05-crop-text-native.png`.

Observed: (a) at about 86 px a metre the lock is a plain drum with two hoops, whose facets are 3 px tall. Nothing on it says a ship docks here. (b) "AIR LOCK" is mapped mirrored top to bottom on `CommandCore` and `DockArm`, and on the `Freighter`'s two doors. The station and technical seats confirmed it from the UV map, and the station seat and then established that no shot of the film frames the door closely enough to read it, so it is minor today.

Proposed: B3 (lock face); the lettering is fixed in the same pass.

### Figure 7. The player's own ship at home

![Figure 7](Evidence/Agent2/SeatShip-at-home-gameplay-crops-x3.png)

Software preview, enlarged three times. Four frames: `t-dock-rest`, `d-full-dock-close`, `d-full`, `t-full-dock-close`; each tile is the ship's box plus 40 px. Native: `Evidence/Agent2/SeatShip-at-home-gameplay-crops.png`. Sheet by the spacecraft seat.

Observed: docked nose-up at Command's lock, the seat's ship is a cream sliver on a cream wall, 11.5 x 27 px on the phone's full station. Two seats could not find it without the draw list. The blind panel named it at phone size only by elimination.

Proposed: H6.

### Figure 8. The raiders

![Figure 8](Evidence/Agent2/p-siege-raiders-x8-and-native.png)

Software preview. `p-siege`, phone. Below, the three raiders at native pixels; above, the same enlarged eight times. Sheet by the spacecraft seat.

Observed: the hostile ship of the game is seen only nose-on, about 22 x 6 px on the phone and 45 px on the tablet, at 3,000 m. Its shape, which the lineup shows is the most pointed and least like the others, is never presented to the player.

Proposed: H7.

### Figure 9. The seven hulls at one scale, and the blind test

![Figure 9](Evidence/Lineup/Ships-side-CommonScale-star.png)

Blender, `star` mode, side view, 0.168 m a pixel. The surfaces are darker and glossier here than the game draws them (figure 12); judge outline and mass only. Twenty-one more lineup sheets are in [`Evidence/Lineup/`](Evidence/Lineup).

Observed: the classes differ in their large masses, which is the right way to differ. Three readers who had not seen the key named every hull on every one of six unlabeled sheets (18 of 18 each). The weaknesses are of direction and of confidence, not of identity: the Settler's nose was given correctly 13 times of 18 and never by all three readers on a cold sheet; the seat's ship seen from above, 0 of 3; and at phone size the seat's ship was named with low confidence by every reader. The spacecraft seat's own cold test swapped Trader and Freighter. The readers are models, not players, and a sheet that shows every hull once allows naming by elimination: [`Evidence/Lineup/BlindPanel/Results.md`](Evidence/Lineup/BlindPanel/Results.md).

Proposed: H10.

### Figure 10. A module under construction

![Figure 10](Evidence/Agent3/t-building-frame-native.png)

Software preview. `Evidence/Preview/Gameplay/t-building.png`, tablet, crop (800, 20, 1660, 900), native pixels. Crop by the station seat.

Observed: the scaffold and the thing it builds are one tangle of the same grey members. The game stretches one frame to any section's height, so its node blocks are drawn 0.65 to 6.6 times their height, and its ring (26.5 to 36 m from the axis) is pierced by radiators that reach 38 to 44 m. Three seats found it independently.

Proposed: B7.

### Figure 11. One sample a pixel, in motion

![Figure 11](Evidence/Agent6/p-motion-turn-strip-x2.png)

Software preview, enlarged two times. `p-motion-turn-00` and `-01`, phone: two frames of one drag, 1.93 degrees apart. Strip by the performance seat; the native strip is beside it.

Observed: between the two frames 39% of the Shipyard's lit pixels change. Its members are one to two pixels wide and are drawn as dashes whose gaps move as the station turns. A still picture hides this; a player turning the station sees the lattice crawl. This is the software preview at the game's sample count, so it is probably right, and a device must confirm it.

Proposed: B4.

### Figure 12. The look the repository's review pictures promise, and the look the game draws

![Figure 12](Evidence/Agent5/RootCause/Sheet-start-station-neutral-vs-game.png)

Four Blender tiles (clay, albedo, materials, `star`) and one Software preview tile, all at the base view's rest angle and star direction. Sheet by the material seat; settings in [`Evidence/Agent5/RootCause/README.md`](Evidence/Agent5/RootCause/README.md).

Observed: the fourth tile is how `Tools/StationModels/Render.py` shows a model to its artist: dark, metallic. The fifth is what the game draws from the same file: matte cream. The game reads no roughness and no metal. Anyone judging a model from the repository's own pictures is judging a surface the player never sees.

Proposed: O2 (a review mode that shows the game's look).

### Figure 13. Lit, recovering, dark

![Figure 13](Evidence/Agent5/RootCause/Pair-RC04-RC05-lamp-states.png)

Software preview. `p-start` drawn three times from one draw list with the lamp share at 1, 0.25 and 0; native pixels. By the material seat.

Observed: the three states of a station differ in 2.5% of its pixels. An unlit `lamp` face keeps the lamp's colour wherever the star reaches it, so a dark station shows 1,221 lamp-coloured pixels where a lit one shows 1,797. Lamp point lights are not drawn in this kind of picture, so the lit state is understated here; the unlit lamps drawn as lit are not.

Proposed: B5.

### Figure 14. One image for everything, and most of it unused where it matters

![Figure 14](Evidence/Agent4/Texture-Cladding.png)

The set's one base-colour image (2,048 px, shown at 512), read from the files by the technical seat.

Observed: the sheet has identity: a mark, lettering, hatches, a lock door. But the top-left tile is blank, and three quarters of all `hull` area in the set is mapped to one texel of it. On the seat's ship it is 93% of the hull. The same tile is laid 1.34 x 3.57 m on one part and 10.07 x 4.09 m on another, and a window pane with its frame runs from 1.08 m to 5.50 m wide, so the sheet gives no scale. Texel density is highest where the camera never goes and lowest in the film.

Proposed: H4 (one metric and one re-unwrap), done first on the film's parts under B2 and B3.

### Figure 15. The wreck still has its lamps on

![Figure 15](Evidence/Agent2/Challenge-wreck-031-033-035-x2-and-amber-x6.png)

Software preview. `t-arrival-03-wreck-031`, `-033`, `-035`, tablet: each frame enlarged two times with its amber pixels enlarged six times beside it. Sheet by the spacecraft seat.

Observed: the lost expedition ship is the Survey ship drawn unlit. It reads whole and sunlit, as the design asks: `Station.md` keeps it too far off for its state to be read. But the same page says it "shows no light of its own", and its unlit lamps are drawn as 8, 15 and 13 amber pixels: the fault of figure 13 in a story beat. The struts between dish and feed are 0.16 m and draw as dashes.

Proposed: B5; the struts under H10.

### Figure 16. The Shield at rest

![Figure 16](Evidence/Agent5/Challenge/Shield-rest-x1-x3-x7-native.png)

Software preview, phone, native pixels. **Only the left tile is the game today** (`p-full-shield`). The right tile is a review frame drawn with the resting level multiplied by seven; the middle tile is arithmetic between the other two, not a drawing. By the material seat.

Observed, left tile: a station's largest purchase adds a median of 2 levels of 255 inside its shell and 5 to 6 at its limb. It cannot be seen in ordinary viewing. What can be seen is its five coils, as broken hairlines round the station.

Proposed: H8. The faint glow is the design's own choice (D305, D310), so H8 puts the Shield's presence on the coils and the strike. The right tile shows why the level cannot simply be raised: at seven times it is a bubble.

## Part B. Proposals pictured

These are not the game. They are review pictures of a change, made to see whether it earns its place.

### Figure 17. The empty site: today, and a quiet socket

![Figure 17](Evidence/Agent3/C03-Today-vs-MockSocket-pair.png)

Blender, clay mode. Left: today's start station under Command. Right: the same with the three Collars replaced by a mock-up of primitives drawn by a scratch copy of the review's shot tool. No game file was made or changed. By the station seat.

What it shows: with the cages gone, the three sites still count, by their plates, and Command carries the frame. The mock is 792 vertices unbevelled where today's Collar is 2,886.

Backlog: B6.

### Figure 18. One sample and four

![Figure 18](Evidence/Agent3/p-full-1x-vs-msaa4-x2.png)

Software preview, enlarged two times. The phone's full station from one draw list at one sample and at four (`SCREEN_PREVIEW_MSAA=4`, the pipeline's multisampled path, which the game has switched off). By the station seat; the material seat's own pair on the start station agrees (26% of station pixels change, 48% of `truss` pixels).

What it shows: lattices, booms and coils become continuous lines. It does not show what four samples cost on the tablet: that is device check 2.

Backlog: R1, B4.

### Figure 19. Two palette values

![Figure 19](Evidence/Agent5/RootCause/Pair-RC09-palette.png)

Software preview, enlarged two times. `p-start` from one draw list with two palette entries changed: `truss` from (0.352, 0.353, 0.35) to (0.24, 0.245, 0.25) and `accent` from (0.25, 0.39, 0.51) to (0.10, 0.34, 0.64). By the material seat.

What it shows: structure separates from hull, which today it does not. It also shows why the accent must be moved before it is strengthened: half of the stronger blue lands on the three Collars.

Backlog: H2.

### Figure 20. The raider nearer, and turned

![Figure 20](Evidence/Agent2/Challenge-Raider-phone-sizes-noseon-vs-yaw35.png)

Blender, `black` and `star` modes, reduced to the sizes the phone would draw; each small tile is native and the large one beside it is the same enlarged. Left to right: nose-on at 3,000 m, as the game stands; nose-on at 700 m; turned 35 degrees at 3,000 m, 1,500 m and 700 m. By the spacecraft seat. `star` is darker and glossier than the game.

What it shows: at today's distance no treatment gives the raider a shape. At 700 m nose-on it is a mask of two pods and four prongs that no friendly hull resembles. The distance is the owner's decision; the performance seat measured that nearer raiders drop into the station's part of the phone screen, so their three heights must be reset with it.

Backlog: H7.

### Figure 21. The seat's ship: today, a blunt stack, and the form two seats signed

![Figure 21a](Evidence/Agent2/Challenge2-SeatShip-today-A1-signed-blockout.png)

![Figure 21b](Evidence/Agent2/Challenge2-SeatShip-today-A1-signed-at-23px-and-45px.png)

Blender block-outs, **not game assets**: plain shapes drawn beside the shipped hull by a scratch script, outline exact and tone approximate. (a) At 30 px a metre, the film's size: from the roof and from the side, each time today's hull, the art director's blunt stack as the spacecraft seat read it, and the one form both signed. (b) The same three reduced to 23 px and 45 px long, the sizes at home, on black and on a lit cream wall. By the spacecraft seat.

What it shows: at film size either stack gives the camera vessels and joints to hold where today's hull is a bare loft. At 23 px today's dart is a near-symmetric spindle and the blunt stack a bar with a lump at each end; the signed form puts its mass aft, and its two blue tanks are the only mark that survives on the lit wall. It does not show the form in the film's shots, which is the test the lead asks for before the owner decides.

Backlog: B2. The form reopens the part's description, "slim hull with a canopy".

## Part C. The renderer opened: prototypes

Added in the revision of 18 December 2026, after the owner said the renderer may be changed. Every picture in this part is a **Software preview, review prototype: terms the game does not have**, drawn by the material seat from the review's own draw lists, and for figures 30 and 31 by the lead; the lamps' own lights and their shadows are not drawn in any tile, the baseline included. The terms, their method, the measurements and the seat's reading are in [`Evidence/Agent5/Renderer/README.md`](Evidence/Agent5/Renderer/README.md); what the lead concluded is in the [production backlog](ProductionBacklog.md), section 0. In the labels: L1 is a highlight (a, the files' own factors; b, paint as paint and frames as full metal; c, frames at a quarter metal), L2 the ice fill hidden by the station, L3 a curve in place of the clip with bloom (a, emission as built; b, lit lamps and glass at four times), L4 plating drawn by the shader, L5 all of them.

### Figure 22. The first screen under each term

![Figure 22](Evidence/Agent5/Renderer/Sheet-1-p-start-command-3x.png)

Software preview, review prototype, enlarged three times. `p-start`, the phone's first screen, crop (300, 372, 520, 562). Top row: the game as built; L1a; L1b; L2. Bottom row: L4; L5 at one sample; four samples with no new term; L5 at four samples.

What it shows: on the screen every game starts with, a highlight, the fill's occlusion and the plating cannot be told from the game as built at this size. Two tiles differ at a glance: four samples, which clean every edge, and the tiles with L3b in them, where the windows and lamp strips are lit. The last tile has both.

Backlog: R1, R3; R5, R6 and R7 as options.

### Figure 23. Lamps and windows above the screen's white

![Figure 23](Evidence/Agent5/Renderer/Sheet-1-p-start-lamps-4x.png)

Software preview, review prototype, enlarged four times. `p-start`, crop (300, 440, 500, 545). The game as built; L3a, the curve and bloom with emission as built; L3b, with lit lamps and lit glass at four times; L5.

What it shows: the curve and bloom alone change nothing here, because nothing on a base at rest is above the screen's white. With the level raised the windows read as lit rooms. It also shows why: at four times the lamp strips leave amber for white while the windows beside them stay amber. Figure 30 is the same crop with the amber kept.

Backlog: R3, R4, B5.

### Figure 24. The Shield's coils

![Figure 24](Evidence/Agent5/Renderer/Sheet-5-p-full-shield-coils-3x.png)

Software preview, review prototype, enlarged three times. `p-full-shield`, the phone's full station with Shield 5, crop (290, 250, 500, 570). The game as built; L1b; four samples with no new term; L5 at four samples.

What it shows: the highlight leaves the coils as the dashes they are today. Four samples draw them as unbroken rings: faint (a mean of 40 of 255 on the coils' own pixels against a sky of 11, measured by the lead) and countable. The last tile adds lit windows on the Habitat and the Command.

Backlog: R1, H8. If a device frame confirms it, D310 need not be reopened.

### Figure 25. The Dock in play

![Figure 25](Evidence/Agent5/Renderer/Sheet-6-full-dock-close.png)

Software preview, review prototype, native pixels. `t-full-dock-close`, the tablet's Dock shot of a full station, crop (790, 640, 1700, 1220). The game as built; L2; L4; L5.

What it shows: at a play distance the fill's occlusion and the plating are not seen (2.8% and 0.07% of station pixels move by 16 levels). The combined tile is a different station: windows lit along the Command and the Habitat, lamps with a tight halo, the hulls at the Dock marked by their lights. Nearly all of that is L3b, with its lamps gone white; figure 31 is the same frame with the amber kept. The darker arms and frames in the same tile are L1b's full metal, which the lead does not take.

Backlog: R3, R4.

### Figure 26. The hero of the film

![Figure 26](Evidence/Agent5/Renderer/Sheet-2-arrival-02-hero.png)

Software preview, review prototype, native pixels. `t-arrival-02-hollin-020`, crop (577, 471, 1487, 1486), the frame of figure 2. The game as built; L1b; L1c; L4; L5.

What it shows: the hull does not change under a highlight: paint on flat faces, 0.15% of its pixels by 16 levels. Full metal turns the bell and the docking collar black; a quarter metal keeps them. The plating gives the loft a scale, and it is an even grid on every face. The form is the same blank dart in all five tiles: no renderer term reaches the review's finding on this ship.

Backlog: B2 stands; R5 and R7 as options.

### Figure 27. How much metal

![Figure 27](Evidence/Agent5/Renderer/Sheet-L1-truss-trials.png)

Software preview, review prototype. The `truss` material at five settings, left to right: metal 1 and roughness 0.35; metal 1 and 0.5; metal 0.5 and 0.4; metal 0.25 and 0.45; no metal, 0.45. Top: the collars of `p-start`, enlarged three times. Middle: the bell in shot 5, native. Bottom: the stern in shot 2, native. By the material seat, who added the trials to the lead's list.

What it shows: with one star and the ice below to reflect and nothing else, a metal has nothing to show and goes black: the bell's wall loses its form and the cage its members. At a quarter the form holds and the frames sit a little darker than the hull, which is what H2's palette move does in value.

Backlog: R5's bound of a quarter metal; H2.

### Figure 28. The film's last image

![Figure 28](Evidence/Agent5/Renderer/Sheet-4-arrival-08-lock-and-bell.png)

Software preview, review prototype, native pixels. `t-arrival-08-upbell-109`. Left pair: the lock, crop (880, 1150, 1680, 1670), as built and under L5. Right pair: the bell, crop (950, 523, 1610, 1183), as built and under L5.

What it shows: on the lock's drum the plating's courses run as planes through a cylinder and its seams land nowhere in particular; the hoop takes a highlight band, the one place in the six frames where a highlight draws a form. The bell under full metal is a black disc round a white core with a glare.

Backlog: R7 is not taken as prototyped; B3's hand unwrap stands.

### Figure 29. Into the bell

![Figure 29](Evidence/Agent5/Renderer/Sheet-3-arrival-05-bell.png)

Software preview, review prototype, native pixels. `t-arrival-05-bell-072`, crop (940, 600, 1620, 1280), the frame of figure 3. Top row: the game as built; L1b; L1c. Bottom row: L3a; L3b; L5.

What it shows: the 16 sides are in every tile: the rim is an outline, and no shading changes an outline. Under L3a the core keeps its white middle and gains an orange rim that falls on the wall beside it; the rim is orange because a 2,700 K face is orange where it is not clipped. Full metal makes the wall a black hole; a quarter metal keeps its slope.

Backlog: B1 stands; R4, and the owner's decision on what the hot face may do.

### Figure 30. A lamp with its amber kept

![Figure 30](Evidence/Lead/Renderer/Sheet-A-p-start-lamps-4x.png)

Software preview, review prototype, enlarged four times. `p-start`, crop (300, 440, 500, 545), the crop of figure 23. Top row: the game as built; seat 5's L3b, a curve on each channel at four times with bloom; the hue kept at three times, no bloom. Bottom row: the hue kept at three times with bloom; at four times with bloom; half way to white at three times with bloom. By the lead, from the seat's layers.

What it shows: with the amber kept, the lamp strips are the strips of the first tile: their red is at 241 of 255 as built and 255 after, and no level changes that. What does change is the windows, which go from dim panes to lit rooms in every tile but the first. The tile that reads most as "lights" is the second, and it does so by turning the lamps white. The last tile is the middle course.

Backlog: R3, R4; the owner's decision on what a lit lamp looks like.

### Figure 31. The Dock's lights, and the three states

![Figure 31a](Evidence/Lead/Renderer/Sheet-C-dock-lamps-2x.png)

![Figure 31b](Evidence/Lead/Renderer/Sheet-D-states-2x.png)

Software preview, review prototype, enlarged two times. Above: `t-full-dock-close`, crop (1060, 700, 1560, 960), the six variants of figure 30 in the same order, two to a row. Below: lit (`t-start`, crop (1060, 500, 1460, 760)) over recovering (`t-recovering`, crop (920, 520, 1320, 780)); as built, the hue kept at three times, the same with bloom. The whole Dock crop at native size is [`Sheet-B-dock.png`](Evidence/Lead/Renderer/Sheet-B-dock.png). By the lead.

What it shows: on a full station the gain with the amber kept is the glass and the windows (third tile against the first: lit glass at twice its luminance). The bloom is what makes the lamp points and rings on the arms read as lights (fourth tile against the third), and it stays within a few pixels of them. In the lower sheet a recovering base at three times has windows about as bright as a lit base has today, and a lit base is brighter again; the lamp strips barely differ between the columns, which is the measured narrowing of the step from 0.60 to 0.73, and only the right-hand column gives the lit base a glow the recovering one lacks.

Backlog: R3, R4, H5.

## Part D. Contact sheets and source frames

| What | Where | Count |
|---|---|---:|
| Turnaround sheet for each part: six views in `star`, labeled, with a scale bar | [`Evidence/Blender/Sheets/`](Evidence/Blender/Sheets) `<Part>-Turnaround.png` | 27 |
| Diagnostics sheet for each part: clay, wire, normals, materials, albedo, back faces, black silhouettes | [`Evidence/Blender/Sheets/`](Evidence/Blender/Sheets) `<Part>-Diagnostics.png` | 27 |
| The single frames behind the sheets | [`Evidence/Blender/Parts/`](Evidence/Blender/Parts) | 486 |
| The repository's own review pictures, as `Render.py` writes them | [`Evidence/Blender/Standard/`](Evidence/Blender/Standard) | 14 |
| The seven hulls side by side: normalized and at common scale, five views, four modes | [`Evidence/Lineup/`](Evidence/Lineup) | 22 |
| Unlabeled recognition sheets, their key and the panel's answers | [`Evidence/Lineup/Blind/`](Evidence/Lineup/Blind), [`BlindKey/`](Evidence/Lineup/BlindKey), [`BlindPanel/`](Evidence/Lineup/BlindPanel) | 6 |
| Game frames in ordinary play: phone, tablet, desktop | [`Evidence/Preview/Gameplay/`](Evidence/Preview/Gameplay) | 35 |
| Game frames of the arrival, shot by shot | [`Evidence/Preview/Arrival/`](Evidence/Preview/Arrival) | 40 |
| Game frames in motion: drags, a burn, a docking, a strike, a departure | [`Evidence/Preview/Motion/`](Evidence/Preview/Motion) | 41 |
| Each seat's crops, sheets, tables and scripts | `Evidence/Agent1/` to `Evidence/Agent6/` | |
| The renderer prototypes of the revision: frames, sheets, measurements, the patch | [`Evidence/Agent5/Renderer/`](Evidence/Agent5/Renderer) | |
| The lead's check on the lamps: frames, sheets, measurements, the patch | [`Evidence/Lead/Renderer/`](Evidence/Lead/Renderer) | |

Two sheets worth opening first: [`SeatShip-Turnaround.png`](Evidence/Blender/Sheets/SeatShip-Turnaround.png) and [`CommandCore-Turnaround.png`](Evidence/Blender/Sheets/CommandCore-Turnaround.png), the two benchmarks of the [first milestone](FirstMilestone.md).
