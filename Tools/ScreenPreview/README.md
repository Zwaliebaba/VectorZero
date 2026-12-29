# Screen previews on Linux

Pictures of the real screens, made without a GPU or Windows. The driver runs the first week's system screen and base view (`GameApp::SystemScreen`, `GameApp::BaseScreen`) over a real `GameLogic::HostedRun`, or the base view over its fixture (ADR-030), at a chosen moment and size class. The seat screens' scenes went with the seat screens (SA.9). It replays taps and keys, and writes the frame's draw list as JSON. `Render.py` draws that list as a PNG.

The layout, the words and the hit-testing are the game's own. The text is not: the driver measures and the renderer draws in Inter, where the game uses Segoe UI through DirectWrite.

**These are not GPU captures, and they never stand in for the device run (AGENTS.md §3).** Every picture says so in a strip at its foot.

This is a development tool under `Tools/`. It never ships and never links into the game, so Pillow, fontTools, numpy and the Inter font are allowed here (AGENTS.md R14).

## What it needs

- Linux with g++ 13 or later (C++23).
- Python 3.10 or later, with Pillow, fontTools and numpy: `pip install pillow fonttools numpy`.
- The Inter and DejaVu fonts: `apt install fonts-inter fonts-dejavu-core`. DejaVu supplies the few glyphs Inter lacks, such as ⛨ and ⌖.

## Running it

```sh
python3 Tools/ScreenPreview/Shoot.py                  # build, then render every standard shot
python3 Tools/ScreenPreview/Shoot.py --only t-base-run p-system-map
```

Pictures land in `~/.cache/VectorZero/ScreenPreview/shots/`, or under `$SCREEN_PREVIEW_OUT` if it is set, as `<name>.png` beside `<name>.json` (the draw list) and `<name>.json.txt` (every text drawn, one per line, which is handy for `grep`).

The output stays outside the repository on purpose. `Build/CheckFormat.py` walks the whole tree, and it would otherwise find the generated header.

`Shoot.py` exits non-zero when a tap found no text to tap. The picture still shows where that shot stopped.

The shots are listed in `SHOTS` in `Shoot.py`:

- Each name is prefixed with its size class: `p-` phone, `x-` phone turned to landscape, `t-` tablet, `l-` laptop, `d-` desktop.
- Each entry lists a scenario and the actions that reach the screen.

Add one there when a fix needs a picture that can be taken again.

### Building alone, and the driver by hand

```sh
python3 Tools/ScreenPreview/Build.py [--clean]
~/.cache/VectorZero/ScreenPreview/Driver <scenario> <size> [action ...]
python3 Tools/ScreenPreview/Render.py in.json out.png
python3 Tools/ScreenPreview/StarParity.py            # the preview's star shadow against the game's rule (ADR-080)
SCREEN_PREVIEW_LIGHTS=1 python3 Tools/ScreenPreview/Render.py in.json out.png   # with the lamps' lights and their shadows (ADR-078)
SCREEN_PREVIEW_RELIEF=0 python3 Tools/ScreenPreview/Render.py in.json out.png   # the ground under the station smooth, as --no-relief (D463)
SCREEN_PREVIEW_PLATING=0 python3 Tools/ScreenPreview/Render.py in.json out.png  # without the station's plating, as --no-plating (D457)
SCREEN_PREVIEW_WEAR=0 python3 Tools/ScreenPreview/Render.py in.json out.png     # without the hulls' wear, as --no-wear (D458)
SCREEN_PREVIEW_TERRAIN=0 python3 Tools/ScreenPreview/Render.py in.json out.png  # without the planet surface's ground, as --no-terrain (ADR-102)
```

`Build.py` does four things:

1. It compiles every `.cpp` of NeuronCore, CommonLogic, GameLogic, NeuronClient and GameApp, except the Windows, Direct3D and MsQuic side listed in `WINDOWS_ONLY` and the precompiled headers.
2. It supplies stand-ins for `windows.h`, `d3d12.h`, `dxgi1_6.h` and `wrl/client.h`. They are empty, except that `windows.h` defines `far` and `near` as empty macros, as `minwindef.h` does, so that an identifier of either name fails here as it fails on Windows.
3. It writes Inter's advance widths to `FontWidths.h`.
4. It links the result with `Driver.cpp`.

An object is rebuilt when its source, or any header it includes, is newer. A source that does not compile is reported and left out. If the driver then fails to link, the source that needs a stand-in is named in the error.

**Scenarios:**

| Scenario | What it is |
|---|---|
| `base-start` | The base view and its rail over the base fixture at D94's start: Cradle, Command 1, Mine 1 and Ice works 1 on six sites (ADR-030) |
| `base-week1` | The same on day 3 at 19:00, the evening the raider scout is sighted |
| `base-run` | The base view alone over a real HostedRun of the first week a minute in (ADR-035). The default launch does not open here: it opens on the system screen, `system-run` (D138, ADR-037; `GameApp/Client.cpp`, `ShowBase`) |
| `base-run-scout` | The same on day 3 at 10:10, six minutes after the scout is sighted: the rail's decision and its answer sheet (ADR-036) |
| `base-run-assault` | The same on day 5 at 10:40, as the scout reaches Cradle: the siege, too soon for an answer (ADR-036) |
| `base-run-requests` | The same on day 2 at 10:00, with two requests from a colony at Marrow told to the seat on top of the run's view: a project and goods (SB.6, ADR-062) |
| `system-run` | The system screen over the same run a minute in, on Cradle's outpost: what the default launch opens on (D138, ADR-037) |
| `system-run-colony` | The same with a far colony held: Marrow founded on day 7 by a settler sent on day 1, seen half a day later, its outpost reporting across its light delay (D90, D250). Its stores are topped up on the universe for the settler's cargo and flight, as the trader's scenario calls its trader there (P-21) |
| `system-run-settler-kept-out`, `-waits` | Day 8 with a settler docked at Marrow, its founding prevented by raiders there (D447); and twelve hours after they left |
| `system-run-frame` | The owner's review of the base screen (D313): the first week with Lab 1 built, the settler ship and the guard ship researched, then Mine 2 under way and Command 2 queued behind it, which fills Command 1's two slots |
| `system-run-raid-source` | The same run on day 10 at 09:00, with a survey ship docked: where the raids fly from is traced (D418) |
| `system-run-base-found` | That run an hour after the survey ship's report from the raiders' base (D418) |
| `system-run-strike` | That run with three guard ships docked at Cradle, a fourth lost to the raid of day 9, ready for a strike (D419) |
| `system-run-drives` | `system-run-strike` with the Low-thrust and Hard-burn drives researched (D425) |
| `system-run-strike-won`, `-thrown`, `-lost` | The survey ship of `system-run-base-found` sent with a strike of four, three or one of the home's guard ships at any odds, an hour after word of it was due (D420) |
| `system-run-new-base` | The run of `system-run-strike-won` fourteen days on: the raiders' next base has stood for an hour, and its first flight is traced (D422) |
| `system-run-radio`, `-crate`, `-hull` | Day 2 with the missing radio (D423): the dark ship inspected and Veil surveyed, ten minutes after its signal; ten minutes after the service rack's record; and ten minutes after the dark hull's at Marrow |
| `system-run-old-war`, `-read` | Day 9 or later with the old war's records (D436): a trade, a Shield and a first research done at Cradle, and Splint surveyed, ten minutes after its shelter is seen; and ten minutes after the shelter's notebook is read |
| `system-run-day14` | The same run left alone to day 14 at 19:00, past the week-2 raid (P-21) |
| `system-run-charter-<step>` | The run a newcomer on the hints plays, as `GameLogicTests`' `NewcomerBench` plays it: three visits a day, each sending what the shown hints point at and nothing else. It stops at the first visit where the chamberlain's charter hint (D90, D108, D352) is at `<step>`, before that visit acts on it. A step is named by what the hint points at, with `-wait` where there is nothing to do there but wait. This run shows fourteen, from day 8 at 20:00 to day 16 at 20:00: `lab`, `ice-works`, `freighter`, `command`, `habitat`, `lab-wait`, `research`, `research-wait`, `shipyard`, `shipyard-wait`, `settler`, `building`, `goods` and `found`. For a name the run does not show, the driver lists those it does and exits. The hint's card stands after every open offer: `seek:` pages the rail to it |
| `arrival` | A new run's first launch before it begins (C-19, ADR-073): the arrival over the first week's run, not stepped until the station is brought up and then stepped by the screen's clock, as the client does, and the system screen it hands over to. Nothing moves but by `wait:N`, the screen's clock: the black, the approach, the lock, then `tap:Bring the station up`, the climb and the first hint. `Design/Mockups/Arrival/` holds its shots |

**Sizes:**

| Size | Pixels | Density |
|---|---|---|
| `phone` | 780 × 1688 | 70 mm wide |
| `turned` | 1500 × 700 | the phone's density, turned to landscape (D229) |
| `tablet` | 2560 × 1706 | 274 mm wide |
| `laptop` | 2880 × 1920 | 274 mm wide with a keyboard and a pointer, so three panes (ADR-048) |
| `desktop` | 3200 × 2000 | 192 dpi, 200% scale |

**Actions** run in order, after three settling frames:

| Action | What it does |
|---|---|
| `tap:Text` | Taps the first drawn text that is exactly `Text` |
| `line:Prefix` | Taps the first drawn text that starts with `Prefix` |
| `seek:Prefix` | Pages the rail on, by its `›` where it is a phone's strip and by its `▼` where it is a column, until a drawn text starts with `Prefix`. The shot fails when no page draws one |
| `at:X,Y` | Taps a point, in pixels |
| `field:N` | Taps field N of the open ground, counted from 1: the ground draws no numbers (D442) |
| `site:N` | Taps site N's mark where the base view put it, or the Shield's with `site:walls`: a tablet draws its marks without labels (D304) |
| `key:N` | Presses number key N; 1 to 4 are the tabs and the map |
| `advance:Minutes` | Advances the real run by this many minutes, then draws again |
| `hint` | Closes any requested hints showing, by their "Got it" |
| `frame` | Draws one more frame |
| `dump:path.json` | Writes the current frame |

Hints stay closed until requested from the game's menu.

## The map's art checks

```sh
python3 Tools/ScreenPreview/MapMetrics.py [--keep DIR]   # build, dump the nine map shots, measure them
python3 Tools/ScreenPreview/MapMetrics.py a.json b.json   # measure dumps already made
```

`MapMetrics.py` holds the system map to `Design/Game/System-Map.md` 2.19's checklist (ADR-052). It runs AC-1 to AC-6 and AC-9 to AC-16 on `d-`, `t-` and `p-map-first`, `-mid` and `-widest`, through `Render.py`'s own drawing. It prints one line per check and exits non-zero when one fails.

What it measures is what the shaders are written to draw, not what a GPU drew. The rest of the checklist is checked elsewhere:

- AC-17 and AC-19 are in `SystemScreenTests`.
- AC-7 and AC-8 are a hardware run.
- The captures are the owner's to judge against the mockups.

A desktop shot takes a minute or two; the nine run in parallel.

## What it does not show

- **The font.** Text is wrapped greedily at spaces, in Inter, with a line height of 1.33 em. Segoe UI is slightly narrower, so a line that only just wraps here may not on the device.
- **The station's solids as a GPU draws them.** A base is drawn as its station (C-16). The driver reads the parts' files from `GameData/Models` with the game's own loader, `NeuronClient/GltfModel.cpp`, as the game reads the copy beside its executable (ADR-077), and draws in the colours the files give; `Render.py` takes the table the driver read, through `Driver --table <file>`, and draws each mesh pass with a small rasterizer that mirrors `MeshVS.hlsl` and `MeshPS.hlsl`: the parts' rows, their normals by the inverse transpose, back faces left out, a depth buffer of the pass's own, and the same light. A part's images (ADR-079) are drawn as `MeshPS.hlsl` draws them: the table carries each vertex's UV and tangent, each part's slots and wraps, and every image's mipmaps as `MeshPipeline` makes them, decoded by the game's own PNG reader (`NeuronClient/Png.cpp`, `TextureMips.cpp`); `Render.py` samples them as the game's sampler does: trilinearly, between the two mipmaps its UVs' derivatives name, with up to eight taps along the footprint's longer axis for the game's eight times anisotropy. Its filter is the float arithmetic of a mirror, not the GPU's fixed-point one, nor WARP's own anisotropic footprint. `MeshParityTests` holds the two together: the textured slab (`textured-slab`, the `t-textured` shot) drawn by the game's pass on WARP and read back differs from the preview's picture by 0.651 levels of 255 on the mean over its 41,583 pixels, against 0.002 for the same slab without its images (`textured-slab-bare`); the test fails above 1.0 and 0.05. `SlabGolden.py` writes the preview's pictures it compares, into `Tests/NeuronClientTests/Fixtures/`. [the recorded slab preview](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/Station/TexturedSlabPreview.png) is the `t-textured` shot. The base colour multiplies the material's colour, the emission adds its light by the lamp share, and the normal map, scaled, turns the normal the star and the fill meet. The star casts shadows (ADR-080, D321): `Render.py` makes the star's map on the processor as the game does, one view from the star over every solid that stands still, fitted to their boxes, which the table carries, 2,048 x 2,048 of 16-bit depth, the moving parts drawn into it by the flags the pass carries; and reads it at each lit pixel by `MeshPS.hlsl`'s `StarShadow`, the disc's penumbra over the lamps' 3 x 3 floor. A pass's map is kept by the star and the parts' places, as the game's key keeps it. `StarParity.py` holds the reading to the game's own, `MeshStarVisibility`, on a known case `Driver --star-parity` writes: the view's rows within 1e-5 and each point's share of the star within 0.002, which it meets at 7.5e-9 and 0.00002. Making a map takes the preview some seconds a pass. `SCREEN_PREVIEW_MODELS=<folder>` reads the parts from another folder, such as the textured parts `Tools/StationModels/MakeTextureMeasure.py` writes; `Design/Mockups/Station/TexturedPreview.png` is `t-dock-rest` over them, at 256 pixels an image. It takes one sample a pixel, for speed, where the game takes four (D453), and is close enough to judge layout and silhouette, not the finish. The parts of the glow material, the Shield's (C-21), are drawn after the solids by a numpy mirror of `MeshGlowPS.hlsl`: both sides, behind the solids' depth, their light added. With `SCREEN_PREVIEW_MSAA=4` a pass is drawn at four samples a pixel, on a 2 × 2 grid rather than the GPU's pattern, and resolved as `MeshResolvePS.hlsl` does: the game's own path. Every pass is drawn with the lit rooms, as the game draws them (ADR-072, D453), and with `SCREEN_PREVIEW_LIT_ROOMS=0` without, as under `--dev --no-lit-rooms`: lit glass and a part's emission at three times their light, a lamp's face up to as much by the square of its lamps' share, and the sum bent under the screen's white with its hue kept; a pass whose star carries a fourth value above 0 is drawn so whatever the switch says, which is how the scenario `textured-slab-lit-rooms` asks for it, and `SlabGolden.py` writes that slab as the third picture `MeshParityTests` compares. The hot face of the seat's ship's engine (C-36), the part `MESH_INSTANCE_HOT` marks, is drawn by the same mirror as a grey body at the core's temperature, cooler toward its rim and its assemblies' seams (C-46), and its plume, the part `MESH_INSTANCE_PLUME` marks, as the grains' light summed along each line of sight from the pass's eye. The mirror was held to the shader's own text, compiled by glslang and run on a software rasterizer: the face within 1e-5 of its value over 20,000 points at five temperatures, the plume within 1.2e-6 over 38,000 points from each of seven eyes, the eye inside the plume among them. `MeshParityTests` holds the two together on WARP as it does the slab: the scenarios `engine-face` and `engine-plume` (`EngineGlowScene.h`), whose pictures `SlabGolden.py` writes too. It holds the sky the same way (D364): the game's renderer draws `BackdropPS.hlsl` over a turned camera on WARP, against `BackdropPreview.png`, `Render.py`'s `BackdropImage` on the same camera, which `SlabGolden.py` draws without the driver, and over the camera turned about, against `BackdropBehindPreview.png`. The game reads the clouds from a cube texture that `NebulaPS.hlsl` draws once (D446); the preview works them out at each pixel. The preview hashes the sky in float32, as the GPU does, and the two agree to 0.000 levels; the test fails above 0.05. The lamps' lights and their shadow maps (ADR-078) are left out of a picture unless `SCREEN_PREVIEW_LIGHTS=1` asks for them: `Render.py` then makes each light's maps as the game does, 256 x 256 a view, six views for a point light and one for a spot, the solids its reach meets cut at the near plane and the distance over the reach kept in 16 bits, and reads them by `MeshPS.hlsl`'s `LampLight` and `Shadow`. The cube's faces lie along the world's axes where the game's lie along the station's, and no GPU picture has held this mirror yet: it is for seeing where a light falls, and a frame of the arrival with the ship's five lights takes two minutes and more on the desktop. Without it, the core's light on its bell (C-46) is left out as every lamp's light is. The scenarios `base-shield-1` to `base-shield-5` show the first week's base with its Shield at that level, and `base-shield-struck` at level 5 struck on the camera's side; `wait:N` moves the screen's clock, so the plasma drifts and the strike ages. The native driver reads no table and makes no mesh pipeline, so its base views draw no base (D308).
- **Shading.** Spheres use the native shader's Lambert lighting and procedural ocean/rock/ice material families. Floating-point details, grid fade and shadows remain software approximations.
- **Rendering detail.** There is no DirectWrite layout, no glyph atlas and no multisampling.
- **Time.** Nothing animates between frames. The run advances only when an `advance` action asks it to.

## Native Windows rendering

`NativeDriver.exe` is a development-only driver, built against the libraries of a solution build.
Build the solution, then compile the driver, and `ApplicationSmoke.exe` beside it, in a Developer
PowerShell from the repository root. CI's step "Smoke-test the application" runs the second compile
only, as the smoke no longer needs the driver's fixture (SA.9):

```powershell
msbuild VectorZero.slnx /p:Configuration=Debug /p:Platform=x64 /m /v:minimal /nologo
$out = Join-Path ([IO.Path]::GetTempPath()) 'VectorZero-NativePreview'; New-Item -ItemType Directory -Force $out | Out-Null
$flags = @('/nologo', '/std:c++latest', '/permissive-', '/W4', '/WX', '/fp:precise', '/EHsc', '/utf-8', '/arch:AVX2',
  '/DVECTOR_ZERO_NATIVE_PREVIEW', '/MDd', '/D_DEBUG', '/Od')
$libraries = @('GameApp', 'GameLogic', 'CommonLogic', 'NeuronClient', 'NeuronServer', 'NeuronCore')
$includes = $libraries | ForEach-Object { "/I$_" }
$archives = $libraries | ForEach-Object { "x64\Debug\$_.lib" }
cl @flags @includes "/Fo$out\" "/Fe$out\NativeDriver.exe" Tools\ScreenPreview\Driver.cpp Tools\ScreenPreview\NativePreview.cpp @archives
cl @flags /INeuronCore "/Fo$out\" "/Fe$out\ApplicationSmoke.exe" Tools\ScreenPreview\ApplicationSmoke.cpp user32.lib
```

For Release, build the solution with `/p:Configuration=Release`, and replace the last three flags
with `/MD /DNDEBUG /O2` and `x64\Debug` with `x64\Release`.

The driver uses the game's **D3D12 renderer, embedded shaders and Segoe UI through DirectWrite**, on the Windows WARP software adapter. No window or desktop session is required.
Use `NativeDriver.exe` with the same actions above; `dump:path.json` also writes `path.json.png`.
Every PNG is decoded and compared with GPU readback samples to check lossless color export. The `native` size reproduces the reported 1916 × 1080 desktop at 150% scaling; `desktop`, `tablet` and
`phone` retain the physical dimensions above.

These captures verify the native text and shader pipelines. WARP is neither a performance measurement
nor evidence that a Qualcomm GPU, touch or pen works. Follow `Design/Playtests/SystemMapHardware.md`
on the ARM64 device for that check. Native preview code never links into the shipped executable.


The native CI step launches the **actual x64 VectorZero.exe** three times, using the diagnostic
`--dev --software --frame-log` switches. `--frame-log` makes the application write one line a frame to
the debugger ("Vector:Zero frame: CPU … ms, GPU … ms, N glyphs, station … ms, sky … ms, ground … ms, its picture … ms"), which an ordinary run does not.
`ApplicationSmoke.exe` reads those frame messages under the Windows debug API, requires nonzero
glyphs and changing screens, sends the same number, zoom and developer-navigation keys to its real
HWND, and requires exit 0.

- The default launch, the first week (D138), from an empty run folder: a new run's arrival (C-19,
  ADR-073), skipped with Escape, the station brought up with Enter and its climb skipped with Escape,
  then the base view, then the developer page and back. `application-smoke.json` records it. It is the only launch since SA.9
  retired the Ruler's Desk and its `--desk` run (D117).
- The same run twice more, resumed from the `Run.sav` the first launch saved, with `--away 1` and then `--away 7`
  (ADR-081): as if left a day and a week more, so that its catch-up before the first frame is in the startup timeline,
  which the tool prints with the frames. A resumed run has no arrival, so its keys begin at the base view.
  `ApplicationSmoke.exe <VectorZero.exe> <run folder> <report.json> <days>` is that launch; it fails if the folder has
  no save, or the timeline no catch-up. `application-smoke-away-1.json` and `-7.json` record them.
 Normal launches continue to select a hardware adapter.
This covers x64 startup, swap-chain presentation, the message loop and keyboard integration; WARP still
does not substitute for a physical GPU or touch/pen check.
