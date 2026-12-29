# Vector:Zero: The System Map's Look

**Status.** Sections 2.13, 2.15 and 2.18, the system map before the continuous map of `System-Map.md` 2.19, of `Overhaul.md`, moved here whole on 18 December 2026 and kept under their numbers (D335), so that a section of `Overhaul.md` cited in the log, an ADR or a review and the same number here name the same text. `Overhaul.md` is archived as [Archive/Overhaul.md](../Archive/Overhaul.md), with a table of where each of its sections went, and no rule is read there. Where this text cites a section on another page, it names the page.

**How to read it.** Every statement is in one of the states of `Design/README.md` section 3. Where the owner gave a reason, it is written as **Why.** Where the owner chose without giving one, none is written; where the option chosen was the one recommended to the owner, the reason it was recommended is given as such, and it is not the owner's.

## 2.13 The system map and the planet screens (SA.8)

The owner decided these on 7 December 2026, while SA.8 built D100's zoom. D163 is another task's. Each **Why** in this section is the Why, as adopted by the owner from the conductor's draft. ADR-037 holds the engineering.

**Decided (D164). A body without a base of the player's opens a body sheet, not a planet screen.** Tapping it zooms onto it, as D100 zooms onto a base, and opens a sheet over the map: what the survey has found, its build sites once it is surveyed, and "Send a ship here" with the errands that fit it: survey, found, move. There is no planet screen until there is a base. In Valen's home group today the one such body is Veil. Hollin is drawn as the group and is no body of the map, and the group has no other moon (ADR-033).

**Why.** A planet screen is where a base is built, and an empty one has nothing to build. What the player can do at a body without a base is send a ship there, and the sheet says which errands fit.

**Set aside:**

- An empty planet screen with greyed-out sites.
- Bodies that cannot be tapped.

**Replaced (D177).** The body sheet is replaced by the body card of 2.15: tapping any body selects it and shows its card, with "Send a ship here", and nothing zooms on the tap.

**Decided (D165). In A, the way out from the base view to the map is a "System" button, and a pinch out past the base's widest zoom.** The pinch is a discrete step: past a threshold it goes out to the map, and it does not scale the base on the way. It is not D100's set-aside continuous pinch. The game still opens on the base while the empire is one bound group (D91).

**Why.** A button can always be found, and a pinch out is what a touch player tries first. A discrete pinch costs almost nothing, where the continuous one is the most work (D100).

**Set aside:**

- A button only.
- Back only.

**Amended (D175).** The tabs of 2.15 replace the "System" button; the pinch out stays, as a shortcut.

**Decided (D166). There is one send-ship sheet.** The ship-orders work builds the orders to build, cancel and send a ship, and the rules both halves share, then a ships strip on the base view with a send sheet whose destination is chosen from a list. A body sheet's "Send a ship here" (D164) opens that same sheet with the destination filled in.

**Why.** One sheet means one set of refusals and one way to read a flight's cost and time, wherever the send starts.

**Set aside:** sending only from the map.

**Decided (D233). A survey ship surveys only what its empire does not know.** A survey of a body where the ship's empire has a settlement is refused as settled, and one of a body that empire has surveyed already as surveyed; the send sheet does not offer Survey there. "Go to" stays for every body but the one the ship is at, and the ships list says where each ship is docked.

## 2.15 The system map's look

The owner decided these on 7 December 2026, from their mockup of the system map, Design/Mockups/Overhaul/system-map-desktop.png (removed on 10 December 2026; in git at `78e941f`). The mockup is the direction and not a specification, as D104 says of the others, and its figures and content are placeholders. Each **Why** in this section is the Why, as adopted by the owner from the conductor's draft. ADR-040 holds the engineering.

**Decided (D175). A top bar with two tabs, "Outpost" and "System map", is the main way to switch,** with the keys 1 and 2. A pinch out on the base still goes to the map, and a second tap on a selected base views it: both are shortcuts. The "System" button goes. This amends D165.

**Why.** Tabs are always visible, and they say where you are.

**Set aside:**

- Tabs only.
- Keeping D165 as it was.

**Decided (D176, as D200 and D219 changed it). The far places are faded and labelled.** The map has no framings since D219; Valen and the home group are live. The far places, Marrow and any other group in range, are faded and labelled with their distance, light delay and the age of the last report. They can be inspected, and a far place's card offers "Send a ship here" for survey and move, with its flight time at 1 g (D224); founding stays within the home group in A. Tessaly is a pointer at the map's edge, with its distance and light. This brings forward the faded far places planned for B (SB.8), and amends the confinement of ADR-037.

**Why.** The map has a purpose in A, and it shows what lies ahead.

**Set aside:** the home group only.

**Decided (D177). Tapping any body selects it and shows its card,** at the lower left of the map. The card gives:

- the name and kind;
- the report's age;
- the distance and the light delay;
- the actions: "View base", or "View colony" in B, and "Send a ship here" with D166's sheet.

The zoom happens on "View", not on the tap. This amends D100 and replaces D164's body sheet.

**Why.** One way to inspect anything, and no accidental zooms.

**Set aside:** tapping a base still zooms straight in.

**Decided (D178). The chrome is the mockup's.**

- **The top bar** is shared by both tabs: the game's mark, the tabs, the stores with their limits, and the day of the run with the time.
- **The map's controls:**
  - zoom and recenter;
  - Legend;
  - the footer, which teaches the map's gestures by the input in use (`System-Map.md` 2.19, M51), with the tabs' keys.
- **On the map itself:**
  - the large title: the system's name under its breadcrumb;
  - labels on bodies and tracks, a name over a line of what each is.
- **The rail on the right** uses the mockup's cards:
  - a type icon;
  - a kind label: NEEDS YOU, NEWS, IN FLIGHT or COMING UP;
  - the title, the body and a meta line;
  - the count of decisions in its header.

On a phone or a portrait tablet:

- the rail is a sheet;
- the card sits above the footer;
- the top bar has two rows (D102).

**Why.** Most of it was already in the map; it is restyled and placed as the mockup does.

**Amended (D186).** The Tilted and Flat switch is removed: the map is tilted only (`Playtest-8-December.md` 2.17).

**Set aside:** changing only the map and the top bar.

**The outpost's look.** The owner added a second mockup on the same day, of the Outpost tab, Design/Mockups/Overhaul/outpost-desktop.png (removed on 10 December 2026; in git at `78e941f`). D179 to D182 decide it, under the same rule: it is the direction, its figures are placeholders, and each **Why** is the conductor's draft as the owner adopted it. ADR-041 holds the engineering.

**Decided (D179). The outpost screen's frame is the mockup's.**

- **The top bar** is D178's, shared with the map.
- **At the upper left:**
  - the breadcrumb ("HOLLIN / HOME GROUP");
  - the body's name, large;
  - under it, "Home outpost" or "Outpost", with a LIVE badge while the seat is there.
- **The stats column:**
  - the Command level;
  - the build sites used of all;
  - the staff assigned of all, in the game's word rather than the mockup's "crew";
  - the light delay to the nearest other place of the group.
- **The planet** is large at the centre. Its sites are diamonds on its surface, each labelled with its name and level. A free site is a dashed diamond with a "+", labelled "Build site 04".
- **The rail** is on the right, in D178's cards.
- **The footer** reads "Select a site to manage construction".

On a phone or a portrait tablet the stats are one line under the bar.

**Why.** One frame for both tabs, with what you build at the centre.

**Set aside:** today's layout, restyled.

D459 puts the stats in one row under the name on every screen wider than a phone (`UIDesignSystem.md` section 10).

**Decided (D180). The build queue is a panel at the lower left.**

- **Its heading** gives the slots used of all.
- **Each build** has:
  - its icon, name and level;
  - its state, "Upgrade in progress" or "Waiting";
  - its countdown and a progress bar;
  - Cancel, in the menu the build opens, its site's sheet.
- **"+ Queue construction"** opens the site sheet on the first free site. With none free, it opens a picker of the upgrades the built sites offer. Off the phone it reads "+ Queue" at the end of its section's line (D459).
- **A "Ships" panel** is stacked with the queue, in the same style. It is collapsed to a count while there are no ships. Tapping a ship opens the send sheet (D166).

On a phone or a portrait tablet the two panels are one strip above the rail.

**Why.** The queue is what a short visit checks first.

**Set aside:** the queue inside the site sheet only.

**Decided (D181). The planet is drawn procedurally, toward the mockup's look.** A pixel shader draws land, ocean and cloud from noise, with terminator and rim-light shading. Each body has its own palette and seed: Cradle as drawn, Veil and the others varied. There are no image assets.

**Why.** It comes close without licensed assets, and it leaves D173's choice open.

**Set aside:**

- Texture images now, which R14's licensing would gate.
- Keeping today's drawing.

**Amended (D194).** No body of Valen has land and ocean, or clouds of water: at 95 K and colder none can. Cradle is an ice shell, drawn as one, and the other palettes keep only what their cold allows (`Playtest-8-December.md` 2.17).

**Amended (D296, D297).** The planet with its sites gives way to the base's station in orbit, drawn in 3D from models, with the body below it. D179's frame round it stands, and the bodies stay procedural. `Game/Station.md` holds the design. The station is built (`Plan.md`, C-16 and C-23), and what this section says of the planet with its sites is the record of what it replaced.

**Decided (D182). "Choose your next module" is a hint, not a decision.** Hints have their own style on the rail, and they are not counted with the decisions. Their content comes with SA.7 (D118), and this slice builds only the hint's style and its place on the rail. The one nudge already on the rail, what to build on the free sites (D106), moves into that place.

**Why.** A decision has a clock; a nudge without one would keep the count of decisions from ever reading zero.

**Set aside:** a decision with no deadline.

## 2.18 A 3D system view (D200)

**Decided (D200).** The owner approved the mockups on 8 December 2026: "Approved, build it". It was built in slices, the game playable after each, and it replaced the system map of that day. ADR-045 holds the engineering. The mockups are in [Design/Mockups/D200/](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/D200/). They were rendered by `Tools/SystemViewMockup/Mockup.py` from Valen's real layout on day 2 at 08:26, 48,360 s into the run, as `MakeValen` places it:
1. the full system, on a desktop at 1920 × 1080;
2. Hollin with Marrow's ring, the mid zoom;
3. Hollin's group with Cradle and Veil;
4. the same group on a phone, 780 × 1688, turned 98° so that the line to the sun runs down the tall screen, and tilted to 45°.

**What the owner saw.** On main at 509a4e1, on the desktop:
- Cradle, Hollin and Veil read as three similar planets in a row. Hollin was drawn about twice the size of its moons, where its radius is 46 times theirs.
- One zoom out, Marrow was half Hollin's size against a true ratio of 65, and no sun was in view.
- The flat grid and the large boxed labels read as 2D.

The reference is the feel of a tilted 3D system view, with:
- rings round a glowing star;
- small lit spheres, and moons beside their planet;
- compact tags;
- a nebula behind.

Nothing of any game's art or interface is copied.

**The owner's decisions (D200):**
1. **True distances, as now.** The full system shows the true layout, with Hollin at 8.6 AU and Tessaly at 43.4 AU. The view zooms continuously into Hollin's group to Marrow at 0.6 AU and the moons at 2.0 to 2.4 million km. Labels keep AU and light time.
2. **Moons clearly small.** Each moon is drawn a quarter to a sixth of its primary, and the star is the largest. Order by true radius stands, and D199's radii stand. D199's soft cap and its exponent of 0.3 go.
3. **The camera is perspective, and it tilts and turns.**
4. **Mockups first, then the owner's approval, then the build.** The mockups were approved as drawn, with three corrections from the review:
   - only what the seat knows is shown;
   - D189's lighting is the rule, not D190's (a slip in the brief);
   - night sides keep a faint ambient term.

### The camera

- **The view.** A perspective camera looks at a focus point on the system's plane, 30° tall.
- **The tilt.**
  - It starts at 64° from the plane's normal (D460; 55° before), so that the orbits read as a plane and, on the phone, Cradle and Veil stand apart at first.
  - It can be set between 20° and 75°: 20° is near top-down, 75° near edge-on.
- **The turn.** The view turns about the normal through the focus, all the way round.
- **The zoom.** It sets the camera's distance. What it is measured by is the map scale at the focus, in metres per millimetre of screen:
  - from 3.5 × 10^10 m/mm, which is the full system, Tessaly's ring with room round it, 118 AU across a 508 mm desktop;
  - to 10^6 m/mm, close on a moon, 500,000 km across the same desktop.
  - That is a range of about 35,000.
  - A view narrower than the desktop's widens past 3.5 × 10^10, so that its widest still holds the full system: about 2.5 × 10^11 on a phone. That is the built reading of "the full system", where the number alone left the phone at 16 AU across (ADR-045, slice 4).
- **Precision.** The camera works in double, relative to the focus (ADR-017's rule carried into 3D). Only positions relative to the camera are narrowed to float, so a moon 2 million km from Hollin at 8.6 AU lands on the right pixel.
- **The focus.**
  - It follows a chosen body as that body moves.
  - A pan frees it.
  - Recenter returns it to the home group.
  - **Amended by D219:** Recenter centres the selection, else the active Outpost, else the seat's place, at the current scale, turn and tilt. See `System-Map.md` 2.19.

### Reading true distances across the range

- **Rings fade by their size on the screen.** A ring under 12 px across, too small to read, is not drawn, and it is drawn whole by 40 px. One wider than 12 screen widths is near a straight line, and it fades out by 40.
  - So the full system shows Hollin's and Tessaly's rings.
  - The mid zoom shows Marrow's and the raiders' base's rings round Hollin.
  - Hollin's group shows Cradle's and Veil's.
- **Everything stays findable.** Below 0.6 mm drawn radius, a body is a point marker with a ring round it, not a sphere, so a far body is never lost. The point is not part of the size order. It is a marker for something too small to draw.
- **The star is always findable.**
  - In view it has a strong glow, which reaches several radii.
  - Off the view, its light rises from the edge it lies beyond, with a compact tag: "VALEN · 8.59 AU" (D230). Mockups 2 to 4 show it.
- **Only what the seat knows.** Every disc, ring, marker, tag and count comes from the seat's known system: the system its brief names, as `MakeSystem` builds it, and what its view has heard. Nothing comes from the world's truth (D58). On day 2 the raiders' base is unknown, so neither it nor its ring is drawn, and the moons of Hollin the seat knows are three: Cradle, Veil and Marrow. The first mockups counted the base; they were re-rendered without it.
- **Grouping.**
  - Nothing folds: every moon is drawn at every zoom, where it is (D236, `System-Map.md` 2.19). Zoomed out, Cradle and Veil sit on Hollin's disc.
  - A tag that would overlap another, or the edge, tries right, left, above and below in turn, and is left off when none is free. The body keeps its tap target.

### The size rule

- **The rule.** The drawn radius, in mm, is 5 × (R / R☉)^0.42 × (S_ref / S)^(1/3), and never less than the body's true size at that scale. R is the true radius (D199), and S is the map scale at the focus, in m/mm. S_ref is the desktop's full-system scale, 100 AU across 508 mm.
- **The exponent of 0.42 sets the ratios.** Every moon comes out a quarter to a sixth of Hollin:
  - Veil 1/4.3;
  - Cradle 1/5.0;
  - Marrow 1/5.8.
  - Hollin is 1/2.5 of the star.
  - The ratios are the same at every zoom, with one exception close in. Below about 1.5 × 10^6 m/mm, Hollin's true size takes over from the rule, and the moons come out smaller still, down to 1/6.4 at the closest zoom. The floor stands: never drawing a body smaller than it really is beats an exact ratio there, and the order holds.
- **The cube root makes the bodies separate as you zoom in.** Distances grow with the zoom, but sizes only as its cube root.
- **There is no cap.**
- **There is a floor at true size.** At the closest zoom the true size takes over for anything truly larger than the rule. The larger of two increasing functions is still increasing, so the order holds.
- **The size is set at the focus's depth,** as a radius in the world. Perspective then draws nearer bodies a little larger and farther ones a little smaller, as a 3D view should.

**Radii in mm at each zoom.** The scale is in m/mm; the phone's is its own camera's.

| | full system (3.5 × 10^10) | mid, Marrow's ring (5.6 × 10^8) | Hollin group (1.4 × 10^7) | phone, Hollin group (4.3 × 10^7) | close on a moon (10^6) |
|---|---|---|---|---|---|
| Valen | 4.73 | 18.74 | 64.40 | 44.12 | 696 (true size, off the view) |
| Hollin | 1.89 | 7.50 | 25.77 | 17.65 | 78.6 (true size) |
| Veil | 0.44 | 1.76 | 6.06 | 4.15 | 14.52 |
| Cradle | 0.38 | 1.50 | 5.15 | 3.53 | 12.35 |
| Tessaly Reach | 0.33 | 1.32 | 4.53 | 3.10 | 10.85 |
| Marrow | 0.33 | 1.29 | 4.45 | 3.05 | 10.67 |
| Raiders' base | 0.17 (a point) | 0.67 | 2.30 | 1.58 | 5.52 |

At the full system the inner moons sit on Hollin's disc (D236). Tessaly Reach is a point, and Valen's light, at 4.7 mm, is the brightest thing on screen.

### The look

- **Bodies are lit sphere impostors in 3D.** Each is a screen-facing quad whose pixel shader rebuilds the sphere's normal in the world, so:
  - a body's bands and features turn with the camera;
  - its light comes from the star's true direction. This is D189's lighting with D193's principle: on the night side of a moon the terminator faces Valen.
  - Looking toward the star shows mostly night sides, which is physical, and accepted. **A faint ambient term, 3.5% of full light, the planets shader's own, keeps a night side reading as a sphere rather than a hole.** It is a stated convenience, like the sizes, not physics.
  - The surfaces are `PlanetPS.hlsl`'s palettes (D181, D194, D196), on the world normal.
- **Rings are drawn on the plane,** thin, pale and slightly blue, fading by their size as above, fainter far off than near, and each body trails the arc it has just run (D460, `System-Map.md` 2.19, M41 and M55).
- **The star is `StarPS.hlsl`'s photosphere and corona (D189),** with a stronger bloom that is always visible:
  - D197's 250 ms boil stays.
  - D199's ordered size is replaced by the rule above.
- **The backdrop is procedural, behind everything, and reads as deep space (D364) and as a natural sky (D441).** Its clouds are drawn once into a texture and the stars in every frame (D446). The same sky is drawn behind the station and in the arrival (D307):
  - most of it is empty space, near black and smooth;
  - one band of far starlight crosses it, the galaxy seen from inside: a dim warm white along its middle, cooler and fainter at its edges, fading into the dark on both sides. Dust lies along its middle, drawn out along the band, and dims and reddens what is behind it;
  - a few pockets of glowing gas lie mostly along the band, in a muted rose or blue, and faint blue wisps lie off it;
  - a starfield of points whose brightness follows a power law, many faint and few bright, from warm to cool, crowding towards the band and dimmed where its dust lies over them. The band has fainter stars of its own besides. Only the brightest few carry a small cross.
  - No image, and no third-party art (R14 and the owner's content rule).
  - The backdrop is fixed to the camera's turn, not its pan, so it reads as far away.
- **The grid is dropped.** A faint radial scale on the plane can come back if play shows a need for one.
- **The player's ships are drawn as hulls, and their courses in full (D412, after D411).**
  - A ship is a small hull in the accent, with a soft halo so it reads against the backdrop: fins, a body, a tapered nose and a light along its spine.
  - In flight its nose points along its course while it accelerates and coasts, and turns about once it brakes, as the drive flies it from rest to rest. While it burns, its drive's plume reaches out behind it: white-hot at the nozzle in `focus`, a glow beyond in `motion`. An outline, with no plume, is a ship presumed or not heard since (D93).
  - Its course: a faint glow along the whole of it, dashed where the ship has flown, bright ahead of it with a chevron every 17 mm that says which way it goes (D460), a short tick across it where the drive turns, and a ring where it lands. Chosen, it is brighter and wider.
  - A ship at a body is parked on a short orbit beside the body's disc, up and to the right, its orbit's trail fading behind it, so that the disc stays in sight; each further ship there stands a step farther round. Its tag stands beside it, not over the disc.
  - Each colour is a theme token (AC-20): amber keeps meaning "requires attention" (D223), so the plume is not amber.
  - Nothing moves while the map is still: the plume does not flicker, so the map draws no frames that its ships' motion does not ask for.
- **Tags are compact:**
  - a diamond for a place, or a thin bar for a ship or a contact (D460, M54);
  - the name in capitals, about 2.9 mm;
  - one line beneath, about 2.3 mm: distance and light time from home, or for the home group's primary, from Valen.
  - There are no boxes and no plates, but for the few tags that matter most, which are framed (D460, M54): what is selected, the home base, a ship in flight and a contact with an open decision.
  - The home base's tag reads "home base · live".

### Touch and keys

| | Touch | Mouse and keys |
|---|---|---|
| Pan | one-finger drag | left drag; arrow keys while the map holds the focus (D202) |
| Zoom | pinch, keeping the middle of the view where it is (D187: "Screen centre, always"). **Amended by D219:** a pinch zooms about the fingers | wheel, about the cursor (D220, D323); + and −, about the middle |
| Turn | two-finger twist, about the view's centre | right drag across; Q and E |
| Tilt | two-finger drag up or down, held to 20° to 75° | right drag up or down; R and F |
| Choose | tap, with a 9 mm target whatever the drawn size. **Amended by D219:** any body, Hollin included, and a tap frames nothing | click |
| Recenter | the recenter button | Home |

**Amended by D219:** the framings and the Home group framing are gone, and Home no longer turns the view. D203's composition is what the first visit of a session glides out to. See `System-Map.md` 2.19.

**Decided (D203): the Home group opens with its moons apart.** The Home group framing, the opening view and Home turn the view to see the line of the group's two bodies farthest apart, as they stand then, side-on across the view or up it, whichever draws them farther apart for their size, fitted on the discs where they are. A player's own twist stays theirs until they choose a framing or press Home. Presentation only.

**Decided (D204): compact edge pointers.** A pointer whose full tag has no clear place takes a compact form, its chevron and the name alone, anywhere along an edge, before it is left off. A tap still shows the distance.

**Decided (D202): the arrows pan when the map holds the focus.** While no control holds the keyboard focus, the arrow keys pan the view and move no focus. Tab moves the focus into the controls as before, and the arrows then move it. Esc, or a click or tap on the map, gives the focus back to the map.

A two-finger gesture is classified on its first 8 mm as one of three: a pinch, by its spread; a twist, by its angle; or a tilt, by both fingers moving the same way vertically. After that it stays that gesture until the fingers lift, so the three do not fight. `GestureRecognizer` gains twist and tilt.

### What happens to today's code

- **`MapScreen` keeps its role:**
  - the marks, the tags, the selection, the card;
  - the routes and contacts, drawn on the plane;
  - the redraw policy.
  - Its 2D projection goes, and so do its 2D size rules: D199's tanh curve and D176's group mark.
- **`MapCamera` becomes the 3D camera,** with a focus, a distance, a tilt and a turn.
  - Its framings (`HomeFraming`, `FrameGroupFor`) keep their meaning as a focus and a scale.
  - D197's zoom anchor becomes the scale at the focus.
- **D176's confined form, the system screen's,** stays as the one form, with its framing menu: Inner system, Home group, and a new Full system. **Amended by D219:** the framing menu is removed; the map is one continuous view (`System-Map.md` 2.19).
- **D186's removed Tilted and Flat buttons stay removed.** The tilt is a gesture now, with a recenter that restores 55°. **Amended by D219:** Recenter keeps the tilt; `System-Map.md` 2.19 proposes a separate Level control.
- **The Desk's unconfined form** kept its 2D map until SA.9 retired the Desk, so it was never rebuilt in 3D.
- **The renderer gains:**
  - an impostor pass, from today's planets pipeline with a world normal;
  - a backdrop pass;
  - the stars pipeline with bloom.
  - None of it needs a depth buffer: everything is sorted far to near, as the mockups do.

### A rough build plan, once approved

1. **The camera and projection.** `MapCamera` in 3D, tilt and turn, double precision, with tests of the projection and the gestures. The map draws today's marks through it.
2. **The size rule and grouping.** It replaces D199's curve, with D199's tests rewritten to the new rule. The fold-into-primary rule is tested at the three zooms.
3. **The impostors and rings.** World-normal lighting from the star, and adaptive rings.
4. **The star's bloom and off-screen light,** and the backdrop pass.
5. **Compact tags,** and placement in 3D, with labels and obstacles from the same sizes.
6. **Touch.** Twist, tilt and a stable gesture classification, on the phone first.
7. **Previews and a device run on the ARM64 tablet.** Then the owner's review, and G0.
