# ADR-081 — The start: no white screen, and the station read beside the device

Status: accepted, 17 December 2026. It answers the owner's report of the same day: "When it starts, I see a white screen and it takes 5 seconds or so before something happens." Its figures are CI's, on the Windows runner's four processors and its WARP adapter, read from the startup timeline this record adds. The owner's processors and GPUs are not CI's, and only the tablet's first Present is measured here; the timeline is how they would be (below).

## Context

The launch ran in one line on the main thread (`GameApp/Client.cpp`, `Client::Run`): the launch options; the first week built and the save read; the window shown, full screen; the device, the swap chain and the renderer; DirectWrite; the station's 26 `.glb` read from `GameData/Models`, their PNGs decoded, their mipmaps made and their tangents built, and the mesh pipeline made from them (ADR-072, ADR-077, ADR-079); then the message loop and the first frame.

**The white.** The window class had no background brush, `WM_ERASEBKGND` returned 1, and nothing pumped messages between the window being shown and the first frame. The window stayed unpainted, which is white, for every step after it, and after five seconds Windows marked it as not responding.

**The time.** Nobody had measured where it went. Since the owner's textures of 16 December, each part's file carries two distinct images of 2,048 pixels a side and one of 1,024, where it carried two of 1,024, so the decode and the mipmaps had grown about four times.

## Decision

**A timeline of the launch.** `NeuronClient/StartupTimeline.h` records the end of each step as milliseconds since Windows created the process (`GetProcessTimes`, against `GetSystemTimePreciseAsFileTime`), and the parts of a step as the milliseconds each took. `wWinMain` marks its entry; `Client::Run` marks each step; `GltfLoadCost` (`NeuronClient/GltfModel.h`) and `MeshCreateCost` (`NeuronClient/MeshPipeline.h`) split the station into its read, parse, decode, tangents, assembly, mipmaps, upload and pipeline states. At the first frame presented the timeline goes to the debugger, once, as lines beginning `Vector:Zero startup:`, which the Visual Studio output window shows and which `--frame-log` runs capture with the frame lines. After the first Present the client waits for the GPU once, only to mark the frame's end there: a stall of the CPU for that frame's GPU time, a second on WARP and milliseconds on a GPU. `Tools/ScreenPreview/ApplicationSmoke.cpp` prints the lines into CI's log.

**The smoke without the debug heap.** The smoke starts the game under the Windows debug API, and Windows gives a process a debugger starts the NT debug heap, which checks every allocation; Visual Studio turns it off for the processes it starts (`_NO_DEBUG_HEAP=1`). The smoke now sets the same, so that its timeline is the game's own as the owner runs it from Visual Studio or from Explorer. With the debug heap the renderer's creation took 5.4 s in Debug, its six pipeline states made through the D3D12 debug layer, and the parts' parse 2.5 s even in Release; without it, 0.27 s and 0.15 s (below). The D3D12 debug layer stays on in Debug: it was the heap, not the layer.

**No white.** From the moment the window is shown it shows the game's background, `DEFAULT_THEME.background`, #0C141E, never white (`NeuronClient/Window.cpp`):
1. the window class's brush is that colour, and until the owner says a frame was presented (`Window::FramePresented`), `WM_ERASEBKGND` erases with it and `WM_PAINT` paints through `BeginPaint`; after it, as before, the swap chain covers the client area and nothing is erased;
2. `UpdateWindow` paints it synchronously as the window is shown, rather than when the loop first runs;
3. a frame of the same colour is presented as soon as the swap chain exists (`Client::PresentBackground`), before the renderer, DirectWrite and the station;
4. the main thread waits for the station inside `Window::DispatchUntil`, a `MsgWaitForMultipleObjectsEx` loop that dispatches every message as it comes, so the window repaints, moves and answers, and is never ghosted as not responding; closed meanwhile, the launch ends there with exit code 0;
5. the first frame is asked for through the queue (`Window::RequestRedraw`) as the loop is entered, since the wait has dispatched every message there was and the loop draws only when one comes.

Nothing beyond the dark is shown while the station is read. A loading line is possible: once the renderer and DirectWrite are made, which is before the station in every measure here, a frame of the kit's text, "Vector:Zero" and a line saying the station is being read, can be drawn on each `WM_PAINT` of the wait. It costs a frame's layout and its glyphs, some milliseconds, and a second path through `Redraw` that draws no station. It is not built: at the figures below the dark lasts some two seconds in Debug on CI and under one in Release, and whether that wants words is the owner's to say. *Decided since: no loading line (D451).*

**The station on its own thread.** The station's read has no Direct3D in it, so it runs on a thread of its own (`std::jthread`, `LoadStation` in `GameApp/Client.cpp`) from just after the launch options, beside the first week's build, the window, the device, the swap chain, the renderer and DirectWrite. The thread fills a `StationLoad` of its own: the table, the fault's message as the player is told it, the mipmaps, its costs, and any exception it met; the main thread reads none of it until it has joined the thread, and throws such an exception again there. A model that cannot be read stops the launch with the same message as before, at the same point, after DirectWrite. The thread is joined before `Run` returns on every path.

**The read, side by side, to the same table.** `LoadGltfFolder` reads every file whole, in one call each; reads every part from its bytes on as many threads as the machine runs (`NeuronClient/ParallelFor.h`), its PNGs left undecoded; decodes each PNG of distinct bytes once, on threads side by side; and then adds the parts to the table in file order, each image whose bytes the table already took being that image, as the cache of ADR-079 would have known it. Each thread writes only what its index owns. The table is the one reading in order makes, bit for bit (`GltfModelTests.TheLoadSideBySideMakesTheTableReadingInOrderMakes`); and at any fault or exception in the side-by-side read, the files are read again in order by the code as it was, which names the fault, so a fault's message is the same by construction (`AFaultInTheLoadSideBySideIsNamedAsReadingInOrderNamesIt`).

**A corner by hash.** The corners seen so far within a part were an ordered map keyed on thirteen values, the part's dearest step in Debug; they are an unordered map with a hash that holds 0 and -0 alike, as the key's `==` does. Every value is finite, which the reader already requires, so the keys that are one vertex, and the vertices' order, are as they were.

**The mipmaps made at the read.** `MakeTableMips` (`NeuronClient/TextureMips.h`) makes, on the station's thread and side by side, the chain `MakeMips` makes for each of the table's images and each way a slot reads it; `MeshPipeline::Create` takes those chains and makes only any it lacks, as the measure of textures still does. sRGB's byte for a linear value comes from a table of 255 thresholds halved out of the formula itself when it is first used, not from a `pow` a texel; the formula climbs with its input, so it is the same byte for every float: checked so on all 1,065,353,217 floats from 0 to 1, on Linux, and in `TexturesTests` at every step's edge.

**Pointers in the decode and the mipmaps.** The inflate writes its output, sized once, through a pointer; the PNG's rows are unfiltered through pointers; `MakeMips` reads its texels through a pointer and keeps its sums in locals. Every bound is checked as before. The arithmetic and its order are unchanged: the same bytes, the same refusals, on PngTests' corpus, on 7,500 mutations of it and on the committed images, and the same mipmaps on 200 images of random sizes and the committed ones, compared on Linux with the code as it was. In Debug a checked index or a call a byte had been most of the decode and the mipmaps.

**Untouched.** The deterministic core, the save's bytes and the wire layouts. The table, the images, the mipmaps and the textures are the same bits: `MeshParityTests` measures the same 0.002 and 0.651 levels it did, and the preview's slab pictures, which draw through the game's own `Png.cpp` and `TextureMips.cpp`, are written again byte for byte by `Tools/ScreenPreview/SlabGolden.py`.

## The figures

Milliseconds since the process was created, from the timeline in CI's log, on x64 and WARP. "Before, debug heap" is the timeline as CI first measured it (runs 49999641300 and 49999644674, commit 58a90dd); "before" is the same code with the smoke's debug heap off (50001897236 and 50002748554, bdb117e), the comparison that counts; "after" is this record's code (50005315521 and 50006386599, 90764cf). One run each: the runners differ from run to run by some tens of per cent on the same code, so a figure under about a fifth apart is not a difference.

| The end of | Debug, before, debug heap | Debug, before | Debug, after | Release, before, debug heap | Release, before | Release, after |
|---|---:|---:|---:|---:|---:|---:|
| `wWinMain`'s entry | 22 | 22 | 27 | 21 | 26 | 20 |
| the launch options, the week, the save | 37 | 38 | 44 | 25 | 29 | 23 |
| the window shown | 60 white | 63 white | 89 dark | 48 white | 57 white | 92 dark |
| the device | 170 | 205 | 248 | 150 | 177 | 267 |
| the swap chain | 177 | 212 | 260, dark presented | 155 | 188 | 277, dark presented |
| the renderer | 5,533 | 479 | 866 | 539 | 220 | 307 |
| DirectWrite | 5,533 | 479 | 866 | 539 | 221 | 307 |
| the station read, waited for | | | 2,052 | | | 379 |
| the station on the GPU | 13,589 | 9,085 | 2,094 | 4,387 | 1,003 | 396 |
| the first frame recorded | 13,639 | 9,101 | 2,110 | 4,402 | 1,013 | 403 |
| **the first Present** | **15,551** | **9,313** | **2,357** | **4,980** | **1,529** | **458** |
| the first frame done on WARP | 18,577 | 10,293 | 3,398 | 6,256 | 2,781 | 1,123 |

The station's parts, in milliseconds each; before, one after another on the main thread; after, on the station's thread, which began at 42 ms in Debug and 23 ms in Release:

| Part | Debug, before, debug heap | Debug, before | Debug, after | Release, before, debug heap | Release, before | Release, after |
|---|---:|---:|---:|---:|---:|---:|
| the files read | 525 | 853 | 29 | 64 | 70 | 18 |
| the parts parsed and added | 3,375 | 2,314 | 966 + 11 | 2,458 | 151 | 69 + 5 |
| the PNGs decoded | 2,160 | 3,448 | 461 | 184 | 193 | 124 |
| the tangents (within the parse) | 17 | 21 | 56 summed over four threads | 5 | 2 | 2 summed |
| the mipmaps | 1,126 | 1,936 | 517, on the thread | 302 | 335 | 126, on the thread |
| the GPU's memory and the upload | 21 | 12 | 12 | 20 | 21 | 11 |
| the root signatures and pipeline states | 831 | 22 | 27 | 816 | 9 | 6 |

What they say:
- **The white is gone.** The window is dark from the moment it is shown, 89 ms in Debug and 92 in Release, and the swap chain presents the dark as soon as it exists; before, it was white until the first Present, 9.3 s in Debug and 1.5 s in Release.
- **The first Present comes four times sooner in Debug and three times in Release**: 9,313 to 2,357 ms, and 1,529 to 458. In Release the station is finished 72 ms after DirectWrite, so the device and the renderer are now most of the wait; in Debug the station's thread is the wait, ending at 2.05 s: the parse 0.97 s of it, the decode 0.46 s and the mipmaps 0.52 s.
- **The steps beside the station's thread are slower than they were**: the window's own step by 20 to 40 ms, the device by 20 to 90 ms, and the renderer by 0.34 s in Debug, since they share the four processors with its threads. What they cost is far under what the overlap saves.
- **The debug heap was the D3D12 debug layer's cost and the Release parse's**, as above: CI's first figures overstated both, for a cause the owner's runs do not have.
- **The tablet's first Present comes at 209 to 221 ms,** 28 December 2026 (C-12): Snapdragon X, Adreno X1-85, `Release|ARM64`, three launches of new runs, on battery on Windows' Balanced power plan. The window is shown at 48 to 57 ms and the station is waited for until 149 to 159 ms. The files were most likely in Windows' cache. On a later build of the same day the first launch after the build took 1,541 ms to the first Present, and the two after it 216 and 217 ms. Of the 1,541 ms the renderer's step was 1,115, where a launch after it takes a fifth of that in all, and the station's root signatures and pipelines 128, where they had been 2: most likely the driver compiling shaders it had not met, which it then keeps. The models were read by 373 ms and held nothing up. It is one launch, but a player's first is of its kind. A launch after a restart was not measured. Whether the window is dark from the moment it opens is the owner's to see.
- **The owner's desktop is not measured.** The read side by side takes as many threads as it runs, so a desktop of eight or more processors should read the station faster than CI's four; the timeline, in Visual Studio's output window, says by how much.

## A resumed run's catch-up

A run restored from its save catches up, on the loop's first pass and before its first frame, across the time it was away: the smoke, which starts a new run, never does. The timeline marks `Run.sav read`, `run restored` and `first catch-up`, with the sim hours it covered and the events it fired (`HostedRun::EventsFired`). `GameLogicTests.HostedRunTests.AResumedFirstWeeksCatchUpIsTimedOverAnHourADayAndAWeek` times it from a first week saved at its start and three days in, in CI's logic legs, without the debug heap; Debug in two runs (50011756487 and 50014936540), whose runners differed by half, Release in one (50011790317):

| Caught up | Events | Debug, saved at 0 h | Debug, saved at 72 h | Release, saved at 0 h | Release, saved at 72 h |
|---|---:|---:|---:|---:|---:|
| 1 hour | 722 | 9 to 15 ms | 11 to 17 ms | 0.2 ms | 0.3 ms |
| 1 day | 17,343 | 220 to 347 ms | 267 to 401 ms | 7 ms | 9 ms |
| 7 days | 121,280 | 1,766 to 2,720 ms | 1,901 to 2,935 ms | 56 ms | 76 ms |

The events are those from the save three days in, the same on Windows and Linux. Restoring takes 2 to 3 ms in Debug and 0.1 ms in Release. The cost is the events, 15 to 24 microseconds each in Debug and half a microsecond in Release, so it grows with the time away: in Debug a day away adds 0.2 to 0.4 s of dark before the first frame, and a week 1.8 to 2.9 s; in Release, under 0.1 s for a week.

**The catch-up on a thread of its own, during the launch.** As the owner suggested, a resumed run now catches up beside the rest of the launch rather than before its first frame. Once the save is read and the run begun, `Client::LendRunForCatchUp` moves the run host, and the visit and map-use logs whose callbacks reach the run, out of the client into a `RunLoan` with a thread of its own, which calls the host's `catchUp` to the clock's now at that moment. Until `Client::ReturnRun` gives them back the client holds nothing that reaches the run, so nothing reads the run, the seat's feed or its view meanwhile: it is the type, not a rule. `ReturnRun` waits in `Window::DispatchUntil` for the thread's event, joins it, takes the host and logs back, and throws again on the main thread whatever the thread threw. It is called before the loop; by `Finish`, first, on every way out that saves; and a guard in `Run` resets the loan, joining the thread, on any other way out, before the host's captures in `wWinMain` go. The loop's first catch-up then covers the seconds since the launch. That the state is the one a single catch-up makes rests on ADR-005's guard, that catching up in steps gives the state of one leap (`UniverseTests.SmallStepsGiveTheSameStateAsOneLeap`, `FirstWeekTests.CatchUpAcrossSavesGivesTheSameState`), held for exactly this split by `HostedRunTests.AResumedFirstWeekCaughtUpInTwoStepsIsInTheStateOfOne`: a first week saved three days in, caught up a week in one step and in two, three seconds short and then the rest, gives the same save, byte for byte. The host keeps each catch-up's figures (`RunHost::lastCatchUp`), which the timeline reads once the run is back: `catch-up taken back`, with the thread's start and end, the sim hours and the events, and `loop's first catch-up`.

**The resumed launch in CI.** A developer's `--away <days>` (with `--dev`, 1 to 365; `GameApp/LaunchOptions.h`) moves a restored run's clock on as if it had been left that many days more. The smoke launches the run its first launch saved twice more, with `--away 1` and `--away 7`; a resumed run has no arrival, so its keys begin at the base view, and the smoke fails if the folder has no save or the timeline shows no catch-up (`Tools/ScreenPreview/README.md`).

The first Present, in milliseconds, before (serial, 9d1156f: runs 50022848013 and 50022974899) and after (the thread, 3884a4b: 50024807807 and 50025876031), each launch in one job, one after another:

| Launch | Debug, serial | Debug, thread | Release, serial | Release, thread |
|---|---:|---:|---:|---:|
| a new run | 2,404 | 2,004 | 431 | 299 |
| resumed, a day away | 2,552 | 2,141 | 435 | 304 |
| resumed, a week away | 3,742 | 2,494 | 509 | 305 |
| the week's catch-up | 1,372, before the frame | 35 to 2,163, beside the read | 66, before the frame | 116, beside the read |

- **A day away** costs nothing noticeable either way: its catch-up, 0.17 s serial in Debug, ends well inside the station's read on the thread.
- **A week away in Debug** added 1.34 s to the first Present serially and adds 0.49 s on the thread, against the new run in the same job. The ideal was the larger of the launch without it and the catch-up alone, about 2.0 s; the 0.49 s above it is the four processors shared: the catch-up took 2.13 s beside the station's threads where it took 1.37 s alone, and the station's read 0.3 s longer. The catch-up, not the station, ended last, 0.19 s after it.
- **In Release** the week is hidden: 305 ms against 299.
- The new run's own figure differs between the two Debug jobs by 0.4 s with no change to its path, the runners' spread; compare within a column.

## Measured, and not done

- **Optimising `Png.cpp` and `TextureMips.cpp` alone in Debug.** Not done. MSVC refuses `/O2` with `/RTC1` (its command-line error 8016), which Debug has from `UseDebugLibraries`, so each file would need `BasicRuntimeChecks` turned off as well as its `Optimization` set: a setting that is not about optimisation, differing between the configurations, on two items, where `Build/CheckProjectFiles.py` reads the configurations' own groups and not an item's. That is the drift `AGENTS.md` section 3 forbids. Measured on Linux as a stand-in, GCC with its checked library, the two files at `-O2` and the rest at `-O0`: the decode's wall time falls from 240 to 102 ms and a 2,048 chain from 128 to 47 ms, after the pointers above. It was not measured on MSVC, which would take a build of its own.
- **A pipeline library on disk** (`ID3D12PipelineLibrary`). Not done. Without the debug heap the renderer's creation, its six pipeline states among it, and the mesh pipeline's root signatures and states take 0.03 and 0.01 s in Release and 0.27 and 0.02 s in Debug, on WARP; a GPU's driver keeps its own cache of compiled shaders. A cache of our own would have to be invalidated by the driver's version, the adapter and every shader's bytes, for tens of milliseconds.
- **The pipeline states made side by side.** Not done, for the same figures. They already overlap the station's read.
- **The first week built beside the rest.** Not done: it takes 1 to 3 ms.
- **The mipmaps on the GPU.** Not done. They are now made on the station's thread, side by side, beside the device and the renderer; a compute pass would need a root signature and pipeline of its own, an sRGB texture it cannot write as such, and would no longer be `MakeMips`'s bytes, which the preview and the tests read.

## What it forecloses

- **The client has threads.** The station's read, and the threads `ForEachInParallel` starts within it, are the client's first threads beside the main one. They share nothing with it until they are joined, and nothing of the game's state, the run's or the server's is read or written on them. The one exception is the catch-up's thread, which has the run to itself, lent and taken back as above.
- **The launch's order.** The station's read begins before the window is shown and is waited for after DirectWrite; a step that needs the table must come after the wait.
- **The first frame's GPU time on CI** is WARP's, a second for the arrival's first frame with its shadow maps; a GPU takes milliseconds. It is in the timeline, not in what the owner waits for.
- **A known issue it leaves: the arrival's clock.** A new run's arrival is anchored when the launch decides to open on it (`m_arrival.emplace(WallClock::MonotonicNow())` in `Client::Run`), before the window, the device and the station, so the time to the first frame is taken off the arrival's opening: 9.3 s in Debug before this record, 2.4 s after, on CI. It was so before; it is not changed here.
- **The figures are four processors'.** The side-by-side read takes as many threads as the machine runs; on fewer, the parse and the decode take longer, and on one, as long as the read in order took, less the pointers' and the hash's gain.

## Done

- `NeuronClient/StartupTimeline.h`, `.cpp`, `NeuronClient/ParallelFor.h`: new, in the project and its filters; `StartupTimeline` is Windows' alone and left out of the preview's build (`Tools/ScreenPreview/Build.py`).
- `NeuronClient/Window.h`, `.cpp`: the background in `Window::Desc`, the class's brush, `UpdateWindow`, `FramePresented`, `DispatchUntil`.
- `NeuronClient/GltfModel.h`, `.cpp`: `GltfLoadCost`, the read side by side and the read in order, the corners by hash, the files read whole.
- `NeuronClient/TextureMips.h`, `.cpp`: `TableMips`, `MakeTableMips`, sRGB's thresholds, `MakeMips` through pointers. `NeuronClient/Png.cpp`: the inflate and the rows through pointers.
- `NeuronClient/MeshPipeline.h`, `.cpp`, `NeuronClient/Renderer.h`, `.cpp`: the chains taken at `Create`, `MeshCreateCost`.
- `GameApp/Client.h`, `.cpp`, `VectorZero/Main.cpp`: the timeline, the station's thread and its wait, the background presented, the first frame asked for.
- `Tools/ScreenPreview/ApplicationSmoke.cpp`: the timeline into the log; `_NO_DEBUG_HEAP=1`; the resumed launch with its days away. `.github/workflows/build.yml`: the two resumed launches.
- `GameApp/LaunchOptions.h`, `.cpp`: `--away`. `GameApp/RunHost.h`: `CatchUpFigures`, `lastCatchUp`. `GameLogic/HostedRun.h`: `EventsFired`. `GameApp/Client.h`, `.cpp`: `RunLoan`, `LendRunForCatchUp`, `ReturnRun`.
- `Tests/NeuronClientTests/GltfModelTests.cpp`, `TexturesTests.cpp`: the table and the fault side by side against in order; sRGB's byte; the table's chains.
- `Tests/GameLogicTests/HostedRunTests.cpp`: the catch-up timed, and caught up in two steps against one. `Tests/GameAppTests/LaunchOptionsTests.cpp`: `--away`.
