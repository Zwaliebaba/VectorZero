# Screen previews on Linux

Pictures of the real screens, made without a GPU or Windows. The driver runs the first week's system screen and base view (`GameApp::SystemScreen`, `GameApp::BaseScreen`) over a real `GameLogic::HostedRun`, or the base view over its fixture (ADR-030), at a chosen moment and size class. The seat screens' scenes went with the seat screens (SA.9). It replays taps and keys, and writes the frame's draw list as JSON. `Render.py` draws that list as a PNG.

The layout, the words and the hit-testing are the game's own. The text is not: the driver measures and the renderer draws in Inter, where the game uses Segoe UI through DirectWrite.

**These are not GPU captures, and they never stand in for the device run (AGENTS.md §3).** Every picture says so in a strip at its foot.

This is a development tool under `Tools/`. It never ships and never links into the game, so Pillow, fontTools, numpy and the Inter font are allowed here (AGENTS.md R14).

## What it needs

- Linux with g++ 13 or later (C++23).
- Python 3.10 or later, with Pillow, fontTools and numpy: `pip install pillow fonttools numpy`.
- The Inter and DejaVu fonts: `apt install fonts-inter fonts-dejavu-core`. DejaVu supplies the few glyphs Inter lacks, such as ⛨ and ⌖. If Inter is extracted into a user-owned directory, set `SCREEN_PREVIEW_FONTS` to the directory containing `Inter-Regular.otf` and `Inter-Bold.otf`; both the builder and renderer read this override.

## Running it

```sh
python3 Tools/ScreenPreview/Shoot.py                  # build, then render every standard shot
python3 Tools/ScreenPreview/Shoot.py --only hd-outpost hd-facility p-operations p-system-map
```

Pictures land in `~/.cache/VectorZero/ScreenPreview/shots/`, or under `$SCREEN_PREVIEW_OUT` if it is set, as `<name>.png` beside `<name>.json` (the draw list) and `<name>.json.txt` (every text drawn, one per line, which is handy for `grep`).

The output stays outside the repository on purpose. `Build/CheckFormat.py` walks the whole tree, and it would otherwise find the generated header.

`Shoot.py` exits non-zero when a tap found no text to tap. The picture still shows where that shot stopped.

The shots are listed in `SHOTS` in `Shoot.py`:

- Each name is prefixed with its size class: `p-` phone, `t-` tablet, `d-` desktop.
- Each entry lists a scenario and the actions that reach the screen.

Add one there when a fix needs a picture that can be taken again.

### Building alone, and the driver by hand

```sh
python3 Tools/ScreenPreview/Build.py [--clean]
~/.cache/VectorZero/ScreenPreview/Driver <scenario> <size> [action ...]
python3 Tools/ScreenPreview/Render.py in.json out.png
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
| `base-run` | The base view over a real HostedRun of the first week a minute in, as the default launch opens on it (ADR-035, D138) |
| `base-run-scout` | The same on day 3 at 10:10, six minutes after the scout is sighted: the rail's decision and its answer sheet (ADR-036) |
| `base-run-assault` | The same on day 5 at 10:40, as the scout reaches Cradle: the siege, too soon for an answer (ADR-036) |

**Sizes:**

| Size | Pixels | Density |
|---|---|---|
| `phone` | 780 × 1688 | 70 mm wide |
| `tablet` | 2560 × 1706 | 274 mm wide |
| `desktop` | 3200 × 2000 | 192 dpi, 200% scale |
| `native` | 1916 × 1080 | 144 dpi, 150% scale |
| `hd` | 1920 × 1080 | 96 dpi, 100% scale |
| `qhd` | 2560 × 1440 | 96 dpi, 100% scale |
| `720p` | 1280 × 720 | 96 dpi, 100% scale |
| `ultrawide` | 3440 × 1440 | 96 dpi, 100% scale |
| `touch` | 1280 × 800 | 144 dpi, 150% scale |

**Actions** run in order, after three settling frames:

| Action | What it does |
|---|---|
| `tap:Text` | Taps the first drawn text that is exactly `Text` |
| `line:Prefix` | Taps the first drawn text that starts with `Prefix` |
| `at:X,Y` | Taps a point, in pixels |
| `site:N` | Taps the current hit target of build site N (one-based); works at any viewport |
| `walls` | Taps the current rim installation target |
| `hover:X,Y` | Moves a mouse pointer without activating or focusing |
| `hover-site:N` | Hovers the current hit target of build site N (one-based) |
| `key:N` | Presses number key N; 1 to 4 are the tabs and the map |
| `advance:Minutes` | Advances the real run by this many minutes, then draws again |
| `hint` | Closes any requested hints showing, by their "Got it" |
| `frame` | Draws one more frame |
| `dump:path.json` | Writes the current frame |

Hints stay closed until requested from the game's menu.


The `hd-outpost`, `qhd-outpost`, `720p-outpost`, `uw-outpost` and `touch-outpost` shots exercise the actual system-screen shell over `HostedRun`, including its global resource bar. `hd-facility` and `p-facility` inspect the Mine through a real tap; `hd-operations` and `p-operations` queue a Shipyard and Shield through the existing orders and advance two simulation minutes. `hd-resources` opens the resource explanation. Semantic `site:` actions derive their coordinates from the game's current layout and still use input hit-testing; they never issue a gameplay command directly. A hidden or inaccessible target therefore remains a failed interaction.

The large procedural planet is expensive in this software approximation. For a quick layout review, start with `hd-outpost` and `p-facility`; use the complete size sweep for final validation. Software rendering time is not a GPU performance measurement.

## What it does not show

- **The font.** Text is wrapped greedily at spaces, in Inter, with a line height of 1.33 em. Segoe UI is slightly narrower, so a line that only just wraps here may not on the device.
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
nor evidence that a Qualcomm GPU, touch or pen works. Follow `Design/Playtests/CommandDashboard-Finish.md`
on the ARM64 device for that check. Native preview code never links into the shipped executable.


The native CI step launches the **actual x64 VectorZero.exe** once, using the diagnostic
`--dev --software --frame-log` switches. `--frame-log` makes the application write one line a frame to
the debugger ("Vector:Zero frame: CPU … ms, GPU … ms, N glyphs"), which an ordinary run does not.
`ApplicationSmoke.exe` reads those frame messages under the Windows debug API, requires nonzero
glyphs and changing screens, sends the same number, zoom and developer-navigation keys to its real
HWND, and requires exit 0.

- The default launch, the first week (D138), from an empty run folder: the base view, then the
  developer page and back. `application-smoke.json` records it. It is the only launch since SA.9
  retired the Ruler's Desk and its `--desk` run (D117).
 Normal launches continue to select a hardware adapter.
This covers x64 startup, swap-chain presentation, the message loop and keyboard integration; WARP still
does not substitute for a physical GPU or touch/pen check.
