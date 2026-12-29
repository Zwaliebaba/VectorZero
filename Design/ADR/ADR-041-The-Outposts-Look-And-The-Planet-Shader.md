# ADR-041 — The outpost's look, and the planet shader

Status: accepted for review, 7 December 2026. The owner's mockup of the Outpost tab, Design/Mockups/Overhaul/outpost-desktop.png (removed on 10 December 2026; in git at `78e941f`), as D179, D180, D181 and D182 decide it (`Game/System-Map-Look.md` 2.15). It follows ADR-040, which gave the system map its look and the two tabs their shared bar.

## Context

Inside the system screen, the planet screen was ADR-030's base view under ADR-040's bar. It had:
- a summary panel;
- round site marks with level badges;
- a build queue panel and a ships strip;
- the giant drawn behind the moon.

The planet was drawn by the shapes pipeline's lit sphere in its ice material: a few octaves of noise, the same for every body.

The mockup asks for more:
- a large name over a stats column;
- diamond sites labelled beside them;
- queue and ships panels in its style;
- a planet whose land, sea and cloud read as a world;
- the free-sites card as something other than a decision.

Development is otherwise paused, so the work stays in views and shaders, and changes no model, message or rule.

## Decision

### The planet shader (D181)

**`NeuronClient/Shader/PlanetPS.hlsl` is a new pixel shader, with a pipeline of its own.** It pairs with `ShapeVS.hlsl` and reads the shapes' instance record, so the frame uploads nothing new:
- `Renderer` creates `m_planetPipeline` from the shapes' vertex shader and `g_PlanetPS`.
- `DrawList::FillSurface` adds a shape instance in a batch of its own kind, `BatchKind::Surfaces`.
- The renderer binds that batch's pipeline and draws from the shapes' buffer.
- `DrawList::Append` keeps the batch kind.
- `NeuronClient.vcxproj` compiles the shader by `FXCompile`, as the other four are compiled. Its header, `CompiledShader/<Configuration>/PlanetPS.h`, is build output. `Renderer.cpp` includes it and nothing else does (AGENTS.md section 2).

**The surface is noise alone, with no image.**
- Five octaves of value noise, warped by three more fields, give the height: ocean below a threshold, land above it.
- Cloud is a further swirled field.
- The day side has a soft terminator. The rim glows in the colour of the body's air.
- There are five palettes, `SurfacePalette`: IceShell, Rust, Ice, Ash and GasGiant. IceShell replaced Temperate under D194, and GasGiant was added under D196 (below).

**The palette and the seed travel in the record's `radius`,** which a sphere does not read, as `palette * 4096 + seed`. The light's side is in the kind: `SurfaceFront` is 13, `SurfaceBehind` is 14. So `ShapeInstance` stays 48 bytes, and `ShapeVS.hlsl` is unchanged.

**The floats are `/fp:precise` on the CPU,** as R16 asks: the packing is integer arithmetic held exactly in a float below 2^24. On the GPU the shader is a placeholder picture, with no bearing on any rule, so nothing in it needs to reproduce across platforms.

**`SurfaceFor(name)` (`BaseArt`) gives each body its look:**
- Cradle is IceShell, Veil Rust, Tessaly Reach Ice, Marrow Ash and Hollin GasGiant.
- Any other body takes a palette and a seed from an FNV-1a hash of its name, the same on every machine.

The outpost draws its body with it. So does the system map, in the system screen's form; the Ruler's Desk keeps its spheres.

**The preview renders it too.** `Tools/ScreenPreview/Render.py` mirrors the shader in numpy for kinds 13 and 14, as it mirrors the shapes' spheres, and the driver dumps the surfaces' batches with the shapes. The pictures are the preview's and not GPU captures.

### The outpost's frame (D179)

Inside the system screen, the planet screen (`BaseScreen`, `OfferSystem`) lays itself out to the mockup.

**At the upper left:**
- the breadcrumb, from the group the system screen names: "HOLLIN / HOME GROUP";
- the name in capitals, large;
- "Home outpost" or "Outpost", with a LIVE badge while the pool is live, that is, while the seat is there (D81);
- the stats: the Command level, the build sites used of all, the staff assigned of all, and the light to the nearest place.

**The light comes from the client's own system.** The system screen works out the light from the base to each other body of its group, and hands the nearest to the feed as `NearPlace`. No report is needed (ADR-014). Today that is Veil, which is a place and not a base: the mockup's "Light to Veil".

**The body is centred between the left column and the rail.** It stands against the stars alone: the giant behind it is the map's to show.

**The sites are diamonds,** each with its module's sign, labelled beside it with its name and level ("Mine  LV 1"). A free site is a dashed diamond with a "+", labelled "Build site 04". The faint links from Command are gone.

**The system screen draws the footer under both tabs.** Its key hints can be tapped as the tabs can.

**In portrait** the stats are the one line under the bar, as before.

### The queue and the ships (D180)

**The build queue panel** has:
- "BUILD QUEUE" with "1 / 2 SLOTS";
- up to three builds, each with its sign in a box, its name and level, "Upgrade in progress", "Construction in progress" or "Waiting", the time left, and a progress bar;
- "+ Queue construction", dashed.

A tap on a build opens its site's sheet, which holds Cancel. "+ Queue construction" opens the sheet on the first free site. With none free it opens a picker of the built sites' next levels, and each opens its sheet.

**The ships panel** stands above the queue in the same style. With no ships it is "SHIPS · NONE" alone. A docked ship opens the send sheet (D166).

**In portrait** the two are one strip above the rail, the queue beside the ships.

### The hint (D182)

**`RailSection::Hint` and `RailHeading::Hint` are new.**
- A hint card is labelled "HINT" with a ring.
- It is outlined in the standing colour, with no tint and no time.
- It follows what needs the player.
- It is never counted with the decisions.

**The free-sites card (D106) is the one hint today.** `BaseFeed` makes it a hint rather than a decision. SA.7's hints, when they come, take the same place.

### Tests

`OutpostLookTests` covers:
- the name, the breadcrumb, LIVE, the four stats and "Light to Veil";
- a site's label and a free site's;
- the footer;
- "+ Queue construction" opening site 3 on the phone and the tablet;
- the ships panel's count with no ships;
- the free sites as a hint, with "0 DECISIONS".

`DrawListTests` covers the surfaces' batch, its packing and `Append`. `EventRailTests` now expects the store warning to lead and the free-sites hint to follow it.

The previews are `d-`, `t-` and `p-system-outpost`, and `d-` and `p-system-building`.

## What it forecloses

- **A second pipeline is bound per frame wherever a surface is drawn.** Surfaces between shapes split the shapes' batches, so a body drawn amid other marks costs a pipeline change. That is fine at today's handful of bodies, and the first thing to look at if many are drawn.
- **The palette and the seed have no field of their own.** A surface that needs more parameters needs a record of its own, or a second word, and a change to `ShapeVS.hlsl`.
- **A body's look is chosen by its name.** Renaming a body changes how it looks, until the art pass replaces all of this.
- **The free sites no longer count as something that needs the player.** A visit whose only open question is the free sites shows "0 DECISIONS".

## Not done here

- **The renderer has not been run here.** There was no Windows machine. The shader and pipeline compile and draw for the first time in CI's build and its WARP smoke test of the first week, which opens on the outpost.
- **There is no device run on ARM64.**
- **The planet in the pictures is the numpy mirror,** not the shader.
- **Mockup details A's content cannot show:** the mockup's typeface, "CONCEPT PREVIEW", and the hint's own words for SA.7.

## Amended

**By ADR-043 (D189), 8 December 2026: the planets' light.**
- **On the system map,** a body's light keeps the world's direction to the star through the map's camera, with its side in the kind as above. Its bearing across the screen is turned to point from where the body is drawn to where the star is drawn. That matters only for a mark moved off its place.
- **The outpost's planet** is lit from the star exactly as the map lights it, the world's direction through the map's tilt (D193's principle), instead of the fixed key from the upper left. With Cradle in line with Valen it is half lit. The developer's base view over the fixture keeps that fixed key.

`PlanetPS.hlsl`, the packing and `ShapeInstance` are unchanged.

**By D194, 8 December 2026: Cradle is an ice moon, and no body has ocean or cloud.**

**The palettes.** `SurfacePalette::Temperate`, which was ocean, land, polar ice and heavy cloud, is replaced by `IceShell` in its place, 0, so the packing and every other palette's number stay:
- **IceShell:** bright water ice; seven lineae, each a band near a great circle chosen from the seed, wandering off it by noise; finer cracks; chaos terrain where a broad noise field is high. It has no haze, and a limb rim of 0.08, close to none.
- **Rust:** its cloud is now an ochre haze of at most 0.15, where it was white cloud of up to 0.25.
- **Ice:** its cloud is gone, and its limb rim falls from 0.75 to 0.30.
- **Ash:** its limb rim is gone.

`Surface` now returns, besides the ground, a haze with its colour and a limb-rim strength per palette. Before, it returned white cloud and one rim strength for all four palettes. `Tools/ScreenPreview/Render.py` mirrors the change.

**The halos.** In the system screen's form, the map's atmosphere halo round a large body now follows its palette:
- faint ochre round Rust;
- fainter blue round Ice;
- none round IceShell or Ash.

Before, it was blue or rust by the body's index, whatever its air. The outpost's faint halo round its body is drawn only for a palette with air.

**The fallback.** `SurfaceFor`'s fallback for an unnamed body hashes to one of the four, so it now lands only on a cold palette.

**By D196, 8 December 2026: Hollin is a gas giant.**

**The palette.** `SurfacePalette::GasGiant` is palette 4, packed as 4 × 4096 + seed, still well below 2^24. `SurfaceFor("Hollin")` gives it. The fallback for an unnamed body still hashes to one of the first four palettes, so it never lands on a gas giant. The palette draws:
- latitude bands, two sines of a latitude that turbulence perturbs;
- streaks from noise stretched along the bands;
- three storm ovals placed from the seed;
- a limb darkening of 0.30 + 0.70 μ^0.45, where μ is the cosine of the angle between the line of sight and the normal;
- a limb rim of 0.25 in cream.

**The map.** A group drawn as one world (`groupRepresentative`) takes its primary's look, `SurfaceFor` of the group's name, when that look is a gas giant. Otherwise it keeps its first body's look as before. In the system screen's form its halo is a faint cream.

**The base view.** Outside the system screen, the giant behind the moon was a dim lit sphere (`FillSphere`). It is now Hollin's surface at the same strength.

**By D201, 8 December 2026: the outpost screen's cues.**
- **Pure first.** `GameApp::OutpostCues` holds what the drawing follows from: `PulseOpacity` (35% at whole periods of 2 s, full half a period after, a raised cosine between, and full with no clock), `MarkStateOf` (not built at level 0, built from 1), `QueueMarkOn` (a ring for a job under way, a place counted from 1 for one that waits), `QueuePlaceText` ("2nd") and `TimeLeftText`. `OutpostCuesTests` covers each.
- **The clock.** `BaseScreen::SetPulseClock` takes the wall clock. The system screen gives it only while the screen is awake, the 60 s after any input that the star already uses (ADR-043), and asks for a redraw at the star's 250 ms while something pulses (`BaseScreenResult::pulsing`). At rest no clock is given and both pulses stand at full. The frame rate is not raised. At 4 frames a second the sine moves in 8 steps a period, at most about a quarter of the range a step; whether that reads as steppy has to be judged on a device, since a preview is a still.
- **No reduced-motion setting exists** in the game or in what it reads of Windows; none is added here. When one is, it gives no pulse clock.
- **The yellow** is the theme's `needs` amber; no colour is added. It is used for both LIVE dots, the base view's top-bar chip and the outpost's title in the system screen.
- **The Shield's sign** is drawn by `DrawModuleSign`, so the badge, its sheet and the queue rows all have it. The event rail draws glyphs, not module signs, so it has none to change.
- **The ring** of the job under way is drawn on its site's mark, on the Shield's badge and in the base view's queue rows: an arc a seventh of the mark's radius wide and never under 6 pixels, twice the old 3, set one arc's width out from the mark, over a dark band and a faint accent track so that it reads on Cradle's bright ice as on space; its head a dot of the arc's width, outlined dark, in a glow. A job that waits shows a pill with its place at the lower right of its mark, and under its sign in a queue row. The system screen's queue panel keeps its bar. The time left is `DurationText`'s, "1 h 7 min", as every duration on screen is, rather than "1 h 07".
- **Not built** is the Shield's badge at level 0, in both views, and any site whose module stands at level 0 in the base view's discs; the rules give a site no such module today, so it is a guard. A free site keeps its "+ Build".
- **The top bar's stores** (`TopBar`) were laid out one by one, and the one that did not fit was left out: on a phone, 103.3 of 150 materials. Now `FitStores` chooses one `StoreDetail` for both, the most that fits: the full store; without its limit; without its word but with its limit, since the sign names the store; with its sign and amount only; and, whatever the room, the amount. `OutpostCuesTests` checks the order and draws the phone's bar at 103.3 / 150 and 40.5 / 60 at three widths, both amounts on it.
- **LIVE's dot in the outpost's title** is 1.6 mm across, as the top bar chip's is, and never under the word's x-height; the chip grows round it, its border and word unchanged.
- **Open points, left as they are:**
  - *Closed by D205, 9 December 2026.* On a phone the base view's queue lists one row, the job that ends first, as ADR-030 and ADR-031 decided; its heading now says how many it leaves out ("BUILD QUEUE · 2 OF 2 SLOTS · 1 MORE", `QueueHeadingText`), and so does the system screen's queue panel ("2 / 2 SLOTS · 1 MORE"), whose phone row is one of the builds and the research. Where the heading is too narrow for all of it, as on a phone, the name gives way and the count of the rest never does: the base view's band reads "QUEUE · 2 OF 2 SLOTS · 1 MORE", then "2 OF 2 SLOTS · 1 MORE" (`HeadingLength`); the panel's half-width heading "QUEUE" beside "2 / 2 · 1 MORE".
  - On the phone's outpost inside the system screen, the ring of a job under way on a site can touch the diamond of the site beside it.
  - Inside the system screen, the outpost's stats can overlap the planet's limb on desktop and tablet. That was so before D201.

## Amended, 15 December 2026: the body under its station

A base is now drawn as its station in orbit round its body (D296, D303, `Game/Station.md` section 3, C-16). The planet shader stays the body's, and `PlanetPS.hlsl`, the packing and `ShapeInstance` are unchanged; what changes is where `BaseScreen` asks it to draw.

**The limb is where the orbit puts it (D193).** The station is drawn 200 km above a body of 1,700 km, Cradle's model (`STATION_ORBIT_HEIGHT_METERS`, `STATION_BODY_RADIUS_METERS` in `BaseStation.h`). From there:
- the horizon lies acos(1700 / 1900) = **26.5 degrees** below the level, and the body's disc spans 127 degrees;
- the camera's own field is **20 degrees** from top to bottom (`STATION_FIELD_OF_VIEW_DEGREES`), and it looks down by the horizon's depression less half its field, **16.5 degrees** (`StationPitchRadians`), so that the horizon lies on the foot of the camera's own view, under the station;
- the camera's view is then scaled to the station's box on the screen, the same scale both ways, so a pixel is the same angle across and down; its focal length in pixels is `StationCamera::FocalPixels`.

`StationCamera::HorizonAt(x)` solves, for each column of the screen, the ray that grazes the body: with the camera turned down by the pitch, a ray forward + a·right + b·up has a world height over its length of −sin 26.5°, a quadratic in b for each a. The shader draws a disc, so the limb is drawn as the circle through the horizon at the station's axis and at the area's farther edge; on these screens the circle and the true curve agree to within a pixel or two, which no one can tell from a horizon of ice.

**Measured on the previews** ([Design/Mockups/StationScreen/](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/StationScreen/), from the draw lists): the limb's circle has a radius of 7,889 px on the tablet's 2560 × 1706 and 8,878 px on the desktop's 3200 × 2000, so the limb falls 2.5 and 2.3 px within 200 px of the axis, about 10 px within 400 px, and 119 and 151 px at the far edge; on the phone's 780 × 1688 its radius is 1,911 px and it falls 10.5 px within 200 px. A disc's edge it was before, falling some 45 px within 200 px of the axis at half scale on the tablet.

**One light.** The limb, Hollin and the station are lit by one direction, the star's as the map gives it (the amendment by ADR-043), or in the developer's base view the fixed key from the upper left. The planets pipeline reads it as the viewer sees it, right, up and toward; the station's mesh pass is given the same vector carried into the station's world through the camera's own right, up and toward (`StationCamera::WorldToward`), so on the screen the light falls from the one direction on all three. The station's fill comes from below on the screen, where the body is.

- `BaseLayout::body` is still the square of the disc, now mostly off the screen, so `TheBodyLeavesTheStatsClear` and `FoldingThePanelGivesTheWorldItsRoom` read it as before.
- **Hollin** is drawn as before, in the developer's base view only, from the same rule of the old body's size and place.
- **Where the mesh pipeline cannot be made**, the client hands the screen no table (`BaseScreen::SetStation`), and the body is drawn large and centred with its marks, exactly as before this amendment. D308 removes that path at C-23.

**Previews.** `Tools/ScreenPreview/Render.py` draws a surface only where it falls on the picture: the limb's square is several times the screen. The pixels it draws are the same as before.

## Amended, 15 December 2026: the ground lit from its own normal (C-19)

The limb of the amendment above was a disc seen face on: the planets pipeline shaded a sphere as if it were seen from far off, so its light depended on where the star stood relative to the screen and not to the ground. Turned from the star, as the arrival's free look turns it (ADR-073), the disc read full and the ice stayed bright to the horizon. D193 holds the picture to the physics, and Cradle has no air (D194).

**A body seen from close is a surface of its own.** `DrawList::FillSurfaceNear` draws, over an area, every pixel whose ray from the eye meets the body: the eye stands `NearBodyView::distanceRadii` radii from the body's centre, straight above it, and the ray is built from the camera's right, up and toward, where its axis meets the screen, and its focal length. Two shape kinds carry it, `SurfaceNearFront` and `SurfaceNearBehind` (19 and 20), and `PlanetPS.hlsl` follows each pixel's ray to the nearer root of t² + 2tD·ray.y + D² − 1 = 0, lays the same palette and seed on the ground's normal there, and lights it by Lambert's law from that normal. There is no wrapped terminator, no glow at the limb and no fill on the night side: the night is black, since the brightest thing that lights it, a full Hollin, gives some 1/1300 of the star. The pixels past the horizon are left as they were, smoothed over one pixel by the angle between the ray and the horizon's. `ShapeInstance` is unchanged. The camera rides on the batch's `ViewBasis`: its right and up are sent a pixel long, and `ViewBasis::bodyDistanceRadii` is the fourth part of its toward, which was unused.

**Both station screens draw their limb so.** `BaseScreen` and `ArrivalScreen` give it their own camera (`StationCamera::NearBody`, `ArrivalCamera::NearBody`), so the light on the ice turns with the camera, as C-18's glide will turn it. `LitShare` counts the near body's day side and not its night (`LitNearBody`), so the stars dim for the lit ice only. `BaseLayout::body` is still the square of the circle through the horizon, for the tests that read it. A far body, Hollin and the map's bodies, keeps the disc.

**The base screen's star.** The map gives the star in its own view, which for a world in one plane lies on the level: (−1, 0, 0) at the first week's start. Laid on the station's camera as it was, it stood on the station's horizon, so with the ground lit from its own normal the ice went dark and the ice's fill was nothing. `StationStarSeen` keeps the map's bearing (D189) and takes the star's height over the ground under the station from the orbit, `STATION_STAR_ELEVATION_DEGREES`, 20 degrees: the arrival's moment, so that the base screen the arrival hands over to is lit as the arrival left it. The orbit passes into Cradle's shadow and out ten times a day (`Game/Station.md` section 3), so the moment is a choice, which the leader confirmed on 15 December 2026.

**Measured** (`Tools/ScreenPreview`, which mirrors the shader in numpy; not a GPU): with the arrival's star 20 degrees up and the camera turned straight from it, the ice the frame's foot shows, 30 degrees below the level, sees the star 4.4 degrees up, against 29 to 45 degrees looking toward it; the terminator lies 27.6 degrees below the level and the horizon 26.5, so a band of night a degree tall stands at the horizon. `IceLightTests.TurnedFromTheStarTheIceDimsToASharpTerminatorAndANightBandAtTheHorizon` holds those figures through the same arithmetic as the shader (`NearBodyFacing`), and that a ray that meets lit ice looking toward the star meets the night turned from it. The base screen's pair before and after is `Design/Mockups/Arrival/base-before-*.png` and `base-after-*.png`.

## Amended, 15 December 2026: the bodies in light (C-25, D312)

The planets pipeline draws through the back buffer's sRGB view (ADR-072's amendment of this date) and gives it light. The palettes are authored as the screen shows them, so `PlanetPS.hlsl` decodes the surface, the haze and the vertex's tint where they enter the lighting, and the view encodes the light; a face lit full keeps its colour.

- **The ground seen from close** (kinds 19 and 20) is lit by Lambert's law in light: the decoded ground times the cosine. Turned from the star, where the arrival's frame showed the ice at 9 of 255, it now shows at about 38.
- **The far disc** (kinds 13 and 14), Cradle's limb in the developer's view, Hollin, and the system map's bodies, keeps its shading as it was approved. That shading, a floor of 0.035, a soft terminator, a night fill of 0.10 in a cool tint and the air at the limb, was tuned by eye as display values and is no light's geometry, so it is worked out as before, as a display value, and decoded whole to the light it stands for: the view writes an opaque pixel of it back as it was. Decoding its terms apart was tried first: the lit faces then came out some 6% darker and Veil's warm limb lost its warmth against its face (AC-15, b* 26 against 29). The map's pictures before and after now differ only where a disc's coverage or a translucent tint blends in light ([Design/Mockups/LinearLight/](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/LinearLight/)).
- **The star** is light of its own: `StarPS.hlsl` decodes what it gives, so the view writes the photosphere back as it was, and the corona's light is added to the light beneath it.
- **Blends at the edges** are in light: a disc's coverage at its rim, and Hollin's alpha of 0.55 behind the station, blend the decoded colours, which differs from a blend of display values by up to a few levels where they meet.

`Tools/ScreenPreview/MapMetrics.py` reads a surface's pixels as the screen shows them, encoded, and its art checks are run again on the new pictures.

## Amended, 15 December 2026: the far discs in light (C-27, D312)

This amendment replaces the C-25 bullet above on the far disc. That disc (kinds 13 and 14) is Hollin, Cradle's limb in the developer's view, and the system map's bodies. Its shading was worked out as a display value and decoded whole. Now it is lit as the near ground is: the decoded palette times the light that falls on it. So the day side falls off to the terminator as light does, with no gamma.

**The face.** The albedo is the palette decoded after the gain an approved full face had: `FACE_GAIN`, 1.055, which is the old floor of 0.035 plus daylight of 1.02. A face in full sun therefore keeps its colour. On a disc lit from the eye, the five palettes' centres are within 0.1 of a level of what they were, and Hollin's centre in the arrival's look round is within half a level.

**The light.** Minnaert's law, I = μ₀^k μ^(k−1), where μ₀ and μ are the cosines from the normal to the star and to the eye. The emission cosine is held at 0.05 or above so that the limb stays finite. A solid ground has k = 1, which is Lambert's law: Cradle, Veil, the Ice and Ash palettes, and the ground seen from close, whose pixels are unchanged. `Surface` returns k for each palette and no longer takes the line of sight.

**Hollin's limb darkening** was an eye-tuned factor, 0.30 + 0.70 μ^0.45, laid on the bands whatever the light. It is now Minnaert's law with **k = 0.9**. A k under 1 is how a deep, scattering atmosphere behaves: it darkens toward the limb more gently than Lambert's law. The value was fitted to the approved disc seen full, which is how the arrival shows it. The mean luma of the rings of the disc, in steps of r², is:
- before: 0.731, 0.698, 0.692, 0.614, 0.462;
- with k = 0.9: 0.726, 0.688, 0.674, 0.621, 0.553.

The outermost ring stays lighter than before, because the old factor fell to 0.3 at the edge. Lit from the side, as the map lights it, the old factor darkened even the limb that faces the sun. Minnaert's law does not, since the sun stands square on that limb. That brighter sunward limb is the physics and is kept, which the leader confirmed on 15 December 2026; AC-10 still passes (below).

**The night fill** (ADR-047) is in light: `NIGHT_FILL` is 0.03 of full sun, in its cool tint decoded, on the share of the ground the sun does not reach, 1 − saturate(μ₀). It replaces 0.10 of the display value. The night side reads as before:
- Hollin: 17.0 of 255 against 17.1;
- Veil: 5.6 against 8.2, deeper red, as dim light is.

**The air at the limb** glows in light: the air's colour decoded, times (1 − μ)^2.6, times how lit the air is, smoothstep(−0.3, 0.6, μ₀). That reach past the ground's terminator is the twilight that forward scattering gives. The air takes the star's light alone: the night fill is a viewing concession (ADR-047), not light that reaches the air. Each palette's rim strength was re-fitted in light so that the fully lit limb, sun on it and line of sight grazing, keeps the colour the display sum gave it:

| Palette | Before (display) | Now (light) |
|---|---|---|
| IceShell (Cradle) | 0.08 | 0.23 |
| Rust (Veil) | 0.75 | 1.98 |
| Ice | 0.30 | 0.40 |
| GasGiant (Hollin) | 0.25 | 0.10 |

Hollin's strength was fitted to its full disc instead, with Minnaert's law, because its limb is not the palette's full colour. Veil's night limb is darker than before: at the very edge about 0.02 of full in red, where it was 0.09.

**The map's art checks** (`MapMetrics.py`, the nine map shots, the same dumps measured before and after) pass at the thresholds they had. **No threshold changes.** AC-11 on `t-map-widest` fails as it did, now "VEIL" at 3.1:1 where it was 2.9:1; that failure is not this change's. These values moved:
- **AC-9, disc against its sky** (at least 1.3×). Before, then after:
  - Veil: 2.63× → 1.99× (`d-map-first`), 2.33× → 1.75× (`t-map-first`), 1.84× → 1.38× (`p-map-first`, the closest to its threshold), 6.71× → 4.81× (`d-map-mid`);
  - Cradle: 8.34× → 6.55×, 8.86× → 6.96× and 7.13× → 5.59× (the three `first` shots);
  - Hollin: 10% to 14% down on every shot, for example 8.87× → 7.82× (`d-map-first`) and 5.73× → 5.03× (`p-map-widest`).

  The half-lit discs are darker on average, because the day side no longer stays full to the terminator.
- **AC-10** (`d-map-widest`): Valen 0.995 against everything else, now 0.952 where it was 0.916; `t-map-widest` and `p-map-widest` stay at 0.890. The 0.952 is Hollin's sunward limb. The old factor darkened that limb to 0.3. Minnaert's law with k = 0.9 brightens it slightly instead: μ^(−0.1) is 1.17 at μ = 0.2.
- **AC-14**: Cradle against Veil, ΔE 49 where it was 60 (at least 40), on all three `first` shots.
- **AC-15**: Veil's limb b* 34.8 against its face's 25.5, where they were 33.7 against 29.8. The limb keeps its warmth, and the face is darker.

**Previews.** `Tools/ScreenPreview/Render.py` mirrors the shader: `SurfacePattern` returns the Minnaert exponent, and `SurfaceImage` and `NearSurfaceImage` light by it. The pairs are in [Design/Mockups/FarDiscs/](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/FarDiscs/): the map on tablet and desktop, close zooms on Veil and on Hollin, and the arrival's look round to Hollin.

## System Map surface detail

The disc radius already carried by the quad controls grain and crater contrast. The close ray pass uses its focal length for fully resolved detail. Ice faults share the terrain warp and widen to a pixel as their contrast falls. A rust basin and its lip fit in one noise cell. The giant's storm stays at a fixed latitude and longitude in the body frame, so it can turn into shadow. Only the gas palette receives extra twilight. No texture, clock, instance field or additional draw pass is needed. ScreenPreview mirrors these calculations in Render.py.

## Amended, 20 December 2026, for the arrival review (D397)

Hollin uses the existing latitude, jet and turbulence fields to fold finer wisps into the cloud boundaries and break up storm edges. The extra variation and rim fade out on small discs. Cradle has a lighter frost shoulder around darker faults. Render.py mirrors both surfaces. The reported diagonal was inconclusive in offscreen captures at 9.5 and 26.4 seconds. The sky pass stays unchanged pending hardware comparison.

## Amended, 21 December 2026, for the planetary materials (D193, D194, D196, D397)

Hollin's belts and fine clouds turn together around three vortices fixed in the body's frame. The arrival and Outpost views dim the disc with its colour alone. It stays opaque so stars and nebulae disappear behind it. Hollin has cloud decks only. Cradle's airless shell has no atmospheric rim. Dark seams divide broken plates, and the star lights paired ridges beside the refrozen faults. The same light picks out the walls of impact basins on Veil, Tessaly Reach and Marrow.

Detail falls away as the ground turns edge-on. The far disc uses its projected radius times the cosine of the emission angle. The near view uses the focal length times that cosine divided by the distance along the ray in body radii. Both estimate pixels per radian of surface at the sample. The preview follows the same rules. The WARP zoom test compares matching surface normals in resolved patches of Hollin and Cradle.

## Amended, 28 December 2026: the ground's relief under the leaning station (D456)

From D455's camera the ground fills half the frame at a slant, and a surface of colour alone looked blurred. `PlanetPS` turns the ground's normal by craters of five sizes, from 13 to 400 cells a radius with at the most one in each, and ridges of six, from 14 to 900, as slopes worked out with the noise and not by differences. Each size fades out before it is finer than the pixels that show it. The ice's own colour is taken 38% of the way to a cold grey and to 86% of its light, on the ice shell alone. The limb stays the sphere's.

**Asked for a draw at a time.** `NearBodyView::relief` puts `SURFACE_RELIEF_SPAN` on the palette the shape carries, and the base screen's leaning view alone sets it. `Renderer::SetRelief`, the planets' fourth constant, turns it off for the whole frame: `--dev --no-relief`.

**Cost on a device: not measured.** Compiled by DXC 1.8.2505.1 for `ps_6_7` at `-O3`, the shader goes from 22,739 to 25,190 instructions of DXIL, and the ground covers about half the frame. If it is too dear for the tablet, the ground at rest does not change, so it can be drawn once into a texture as the sky is (D446).

`Render.py` draws the same relief unless `SCREEN_PREVIEW_RELIEF=0`; `DrawListTests` holds the flag. No test draws it on WARP against the preview. The colour the light under the station takes from the ice (`ICE_MEAN_COLOR`) was not measured again.

## Amended, 29 December 2026: low ranges under the station, and the softer terminator (D463)

This replaces D456's relief, whose tables and slopes are out of the shader. The owner chose "low ranges" from pictures beside the concept of `CinematicSovereignty/`.

**The heights are an image.** Three bent octaves of ridged noise and one more, held to ranges by a slow mask, over rough plains and with craters of three sizes, are too dear to work out at every step of a ray. The renderer draws them once into a texture of 2,048 texels a side, two channels of 16 bits, 16 MiB: the height, from 0.006 radii under the sphere to 0.010 over it, and where bright frost lies. It holds the cap of 35 degrees about the point under the eye, laid out by a stereographic projection from the far pole; from 200 km over Cradle the horizon lies at 26.6 degrees. `PlanetPS` draws the image itself, as `ShapeKind::GroundHeights`, so that the shader that writes the heights and the one that adds to them share their noise. `Renderer::Record` draws it before the first frame that shows a ground with relief, and again when a frame shows another body's. The texture is the renderer's own, as the sky's clouds are, and is not in the models' image budget (ADR-079).

**A pixel** follows its ray down to the shell the peaks reach, then goes on by its gap to the ground over the steepest slope there is (`GROUND_STEEPEST`, 0.7), and stops half a pixel off it. On the laptop's picture that takes 15 reads a ray on average, and 64 at the most. A ray that passes a peak within a pixel covers a part of that pixel, so the skyline is smooth. Twelve more reads toward the star find the shadows. Five finer octaves, worked out from the same noise as slope alone, give the near ground its detail. Each fades out before it is finer than its pixels.

**The switch** stays `--dev --no-relief`, which draws the smooth ground. The planets' fourth constant now carries the packed number of the ground the image holds, and one more; any other ground is drawn smooth.

**Cost on a device: not measured.** The shader goes from 25,202 to 27,492 instructions of DXIL (DXC 1.8.2505.1, `ps_6_7`, `-O3`), which counts both paths and the image's own. A pixel of the ground no longer works out the painted surface and eleven slopes of relief, so it may be cheaper than D456's. The image's one drawing falls in a single frame, whenever a station of another body is first shown.

**The terminator on the map.** A far disc's light now fades a little past its terminator: by 0.30 of a radius for Hollin's clouds, 0.16 for Veil's dust and 0.10 for bare ground, with a steeper fall for the first two. Its night fill is 0.0135 of daylight, where it was 0.03, its day side 1.04, and its air's glow half as strong again. The figures come from the map's redesign after the concept (`CinematicSovereignty/`, its third phase). It replaces the giant's twilight band and the solid moons' sharp shadow, which is a departure from Lambert's law for bodies without air: the map is read at a glance, and its discs are small.

**The words over brighter ice.** Ice in full sun is now white, and the shades under the words at the left and under the rail let too much of it through: muted words read at 2.8:1 over the old left shade and at 3.5:1 over the rail's. Both shades are 0.80 now, and the left one keeps its full strength to the end of the words. By the WCAG formula on that white, `mutedText` reads at 4.7:1, `accent` at 4.6:1, `needs` at 5.0:1 and `text` at 7.8:1. `positive` reads at 4.3:1 there; its one use on the rail, "ALL CLEAR", stands at the top over the sky. The tags and panels are plates of 0.88 (D459).

`Render.py` mirrors all of it. No test draws the ground on WARP against the preview. The colour the station takes from the ice below it (`ICE_MEAN_COLOR`) is still the arrival's.
