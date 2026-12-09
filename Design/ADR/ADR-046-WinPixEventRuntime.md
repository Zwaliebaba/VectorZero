# ADR-046 — WinPixEventRuntime, for PIX event markers in the client

Status: accepted, 8 December 2026. Records a package the owner added on 8 December 2026 (commit 07c55f1, "PIX added"), under R14 and ADR-003. Amended 9 December 2026: the owner decided the open point on Release markers ("Release markers", under Decision). Amended again 9 December 2026: the first markers landed in the render path and the client's frame loop ("The markers", below), which made a Debug build depend on `WinPixEventRuntime.dll` at load time and taught `Build/RunClangTidy.py` where the package keeps its headers.

## Context

ADR-003 amended R14 so that a package whose nuget.org owner is Microsoft is allowed. Each such package comes in by an ADR, at an exact version, in the `packages.config` of every project that compiles or links against it. ADR-028 recorded C++/WinRT that way.

On 8 December 2026 the owner added `WinPixEventRuntime` to three projects. The aim is to mark the client's CPU and GPU work so that it can be read in PIX on Windows. The commit came without an ADR, and this one records it.

## How the package was checked

Both R14 checks were made on the package as nuget.org serves it. The package was downloaded on 8 December 2026 from `api.nuget.org/v3-flatcontainer/winpixeventruntime/1.0.240308001/`. The `.nupkg` is 173,282 bytes, with SHA-256 `726acc93d6968e2146261a1e415521747d50ad69894c2b42b5d0d4c29fd66ec4`.

- **The owner is Microsoft.** Two sources say so.
  - The package carries nuget.org's repository signature (`.signature.p7s`). It was signed by the certificate "NuGet.org Repository by Microsoft", with the service index `https://api.nuget.org/v3/index.json`. Its `nuget-package-owners` attribute (OID 1.3.6.1.4.1.311.84.2.1.1.2) lists the owners as `Microsoft` and `PIX`. This was read with `openssl cms -print`.
  - The `.nuspec` agrees. It names `Microsoft` as author, `pix,microsoft` as owners and Microsoft Corporation as the copyright holder.
  - The registration entry (`api.nuget.org/v3/registration5-semver1/winpixeventruntime/1.0.240308001.json`) shows the version listed, published on 27 March 2024.
  - The gallery's search API could not be reached from the sandbox the check ran in, so the nuget.org web page itself was not read.
- **It ships ARM64 binaries.** The archive holds these files:

  | Platform | DLL | Import library |
  |---|---|---|
  | x64 | `bin\x64\WinPixEventRuntime.dll`, 58,368 bytes | `.lib`, 6,230 bytes |
  | ARM64 | `bin\ARM64\WinPixEventRuntime.dll`, 58,736 bytes | `.lib`, 6,230 bytes |

  Each platform also has a `_UAP` variant, which is not used here. The package's `build\WinPixEventRuntime.targets` turns itself on for `PlatformTarget` `x64` and `ARM64`. It does nothing on any other platform.

## Decision

- **The package** is `WinPixEventRuntime`, version **1.0.240308001**.
  - It is restored with the other packages into `packages\`, by `msbuild VectorZero.slnx /t:Restore /p:RestorePackagesConfig=true` (ADR-003).
  - Each project that carries it imports `build\WinPixEventRuntime.targets` in `ExtensionTargets` and checks for it with `EnsureNuGetPackageBuildImports`.
  - The import has no configuration or platform condition, so Debug and Release receive the same settings, and so do x64 and ARM64 (AGENTS.md section 3).
- **What it is for:** marking regions of the client's work with `PIXBeginEvent` and `PIXEndEvent`, and single moments with `PIXSetMarker`.
  - These are made on the CPU timeline and on a Direct3D 12 command list or queue.
  - PIX then shows them as named regions in a GPU capture and in a timing capture.
- **Where it is pinned:** three projects, each with a `packages.config` entry.
  - **`NeuronClient` compiles against it.** NeuronClient is the engine's client half, and the renderer that records command lists lives there (R9), so the markers belong there too. It is a static library, so it takes the package's include path but links nothing.
  - **`VectorZero` links it and deploys it.** It is the executable. The package's targets add `WinPixEventRuntime.lib` to its link line and copy `WinPixEventRuntime.dll` into its output folder.
  - **`NeuronClientTests` needs it because it builds NeuronClient's code.** It is a DLL that links `NeuronClient`. Once a marker is compiled into NeuronClient, this DLL has to resolve it as well. It takes the same `.lib` and the same copy of the DLL.
- **Release markers** (the owner's decision, 9 December 2026). PIX markers are compiled in Debug only, for now.
  - No configuration defines `USE_PIX`, `PROFILE` or `PROFILE_BUILD`, and no "profile" configuration is added. Release keeps `pix3.h`'s default, in which every marker expands to nothing.
  - So a Release executable never imports `WinPixEventRuntime.dll`, and a Release build does not need the DLL to start, on x64 or on ARM64. The package's targets still copy the DLL into the output folder; a Release package need not carry it.
  - Delay-loading the DLL is not needed while this holds, and is not done.
  - **What reopens it:** profiling a Release build on the ARM64 tablet becoming the job. Markers in Release then need `USE_PIX` defined for that build. Whoever takes that job decides then between shipping the DLL beside the executable as a load-time dependency and delay-loading it, and amends this ADR.
- **One translation unit includes `pix3.h`.** It is `NeuronClient/PixMarkers.cpp`, which wraps the calls in RAII scopes declared by `NeuronClient/PixMarkers.h` ("The markers", below). The header does not include `pix3.h`, so `GameApp`, `VectorZero` and the tests use the markers without the package's include path. On 8 December 2026 nothing used the package; the first markers landed on 9 December 2026.

## What it buys

- **Named regions in PIX.** A GPU capture shows the frame's draws and dispatches grouped by pass (the map, the planet shader, the interface kit) rather than as one flat list. A timing capture shows the CPU's work beside the GPU's on the same named regions.
- **Microsoft's encoding of the event.** PIX's own runtime writes the event in the format PIX decodes. Hand-encoding the data passed to `ID3D12GraphicsCommandList::BeginEvent` would mean depending on a format Microsoft does not document as a contract.
- **Markers that disappear from builds that should not carry them.** `pix3.h` defines `USE_PIX` only when `_DEBUG`, `DBG`, `PROFILE` or `PROFILE_BUILD` is defined, and only on x64 or ARM64. Otherwise the macros expand to nothing.

## What it costs

These costs were read from the package's own `build\WinPixEventRuntime.targets` and `Include\WinPixEventRuntime\pix3.h`, as downloaded. None of them was measured in a build.

- **A DLL beside the executable, on both platforms.**
  - The targets copy `bin\<platform>\WinPixEventRuntime.dll` into the output folder of each project that imports them, through a `Content` item with `PreserveNewest`. Today that is `VectorZero`'s and `NeuronClientTests`'s output folders, and possibly `NeuronClient`'s too.
  - Whatever packages or installs the game must ship that DLL, on x64 and on ARM64.
- **A load-time dependency once a marker is compiled in.**
  - The targets put `WinPixEventRuntime.lib` on the link line of every project that imports them and links.
  - This rests on how the MSVC linker behaves, not on a build: it records an import from a DLL only when a symbol from that DLL is referenced.
  - **That dependency now exists in Debug.** With the markers compiled in, `pix3.h` calls into the DLL (`PIXGetThreadInfo`, `PIXEventsReplaceBlock`, `PIXReportCounter`), so a Debug `VectorZero.exe` and a Debug `NeuronClientTests.dll` import `WinPixEventRuntime.dll` at load time and will not start without it beside them. Whatever copies a Debug build to the ARM64 tablet must take `WinPixEventRuntime.dll` from the same output folder with it. This follows from the header and the linker rule above; no `dumpbin /imports` of a built executable has been read yet.
  - A Release build still compiles every marker to an empty inline function, references nothing in the DLL, and starts without it.
  - `GameAppTests` links `GameApp` and `NeuronClient` but does not carry the package. It still links, because the only objects that call a marker (`PixMarkers`, `Renderer`, `SwapChain`, `GraphicsDevice`, `TextSystem` and `GameApp`'s `Client`) are reached from `Client.cpp` alone, which no `GameAppTests` source includes, and a static library contributes only the objects a link needs. A test there that reached one of them would need the package added to `GameAppTests`.
  - If a missing DLL should not stop the game, the DLL has to be delay-loaded (`/DELAYLOAD:WinPixEventRuntime.dll`). Nothing here does that yet.
- **No markers in Release by default.**
  - The Release configurations define neither `_DEBUG` nor `PROFILE`, so a timing capture of a Release build shows no regions.
  - Measuring in Release with markers would need `USE_PIX`, or `PROFILE`, defined for that build. That would also bring in the load-time dependency above.
- **clang-tidy had to be taught where `pix3.h` is.**
  - `Build/RunClangTidy.py` added only `packages\<id>.<version>\build\native\include` for each package. This package keeps its headers in `Include\WinPixEventRuntime\`.
  - It now also reads each restored package's own `.props` and `.targets` and adds every `AdditionalIncludeDirectories` entry they make from `$(MSBuildThisFileDirectory)`, which finds `Include\WinPixEventRuntime\` here. An entry built on any other macro is left out. Checked with `--print-commands` against the three packages as downloaded from nuget.org: MsQuic still gets its one `build\native\include`, C++/WinRT gets the same directory as before (its targets add only `$(GeneratedFilesDir)`), and WinPixEventRuntime gets `Include\WinPixEventRuntime`.
- **Size**, measured with `ls -l` on the downloaded and unzipped package: about 57 KB of DLL per platform, and the 173,282-byte `.nupkg` in `packages\`.

## What it forecloses

- **Hand-encoded event data on Direct3D 12 command lists and queues.** `ID3D12GraphicsCommandList::BeginEvent` and `SetMarker` with the client's own encoding are ruled out: markers go through `pix3.h`.
- **Any other marker or profiler library.** For a third-party one R14 already rules this out. This ADR also rules out a second Microsoft way of doing the same job.
- **The `_UAP` variants.** The client is a desktop Win32 program, so the targets choose the desktop DLL; the `_UAP` binaries in the package are never used.

## The markers

Added on 9 December 2026. They are compiled in Debug only, by `pix3.h`'s own rule; nothing defines `USE_PIX`, `PROFILE` or `PROFILE_BUILD`.

**The wrapper**, `NeuronClient/PixMarkers.h`, in the `Profiling` filter. It names no game concept (AGENTS.md R9).

- `CpuScope(name)`: a CPU event on the calling thread, for the life of the object.
- `GpuScope(commandList, name)`: an event on an `ID3D12GraphicsCommandList`, around the commands recorded while it lives.
- `QueueScope(queue, name)`: an event on an `ID3D12CommandQueue`, around what is submitted while it lives.
- `ReportCounter(name, value)`: one sample of a named counter in a timing capture.
- A name is a string literal with no `%` in it, since PIX reads it as a format string. Scopes nest as blocks do. A null command list or queue marks nothing.

**The naming scheme.**

- A CPU event is `Type.Step`: the class and the step of the code it times, so a name leads straight to the code.
- A GPU event on a command list names the pass in plain words.
- A queue event names the call it surrounds.
- A counter is `Type.Quantity`.

**The CPU events**, nested as a timing capture shows them:

| Event | Where | What it times |
|---|---|---|
| `Client.ServerCatchUp` | `GameApp/Client.cpp`, the message loop | the in-process server's step (`RunHost::catchUp`), before the frame |
| `Client.Frame` | `Client::Redraw` | one whole frame |
| `Client.Show` | `Client::Redraw` | the screen's `Show`, from `Ui::Begin` to `Ui::End`: the DrawList build |
| `TextSystem.CreateLayout` | `TextSystem::Layout` | a new DirectWrite layout, on a cache miss only; it falls under `Client.Show` |
| `SwapChain.BeginFrame` | `SwapChain::BeginFrame` | opening the frame |
| `GraphicsDevice.WaitForFence` | `GraphicsDevice::WaitForValue` | the CPU blocked on the GPU, only when it does block |
| `Renderer.Record` | `Renderer::Record` | recording the DrawList |
| `TextSystem.Build` | `TextSystem::Build` | laying out the frame's glyphs and filling the atlas, under `Renderer.Record` |
| `SwapChain.EndFrame` | `SwapChain::EndFrame` | closing, submitting and presenting |
| `SwapChain.Present` | `SwapChain::EndFrame` | `IDXGISwapChain::Present`, where a wait for the display shows |

`GraphicsDevice.WaitForFence` also appears outside a frame, when a resize or shutdown waits for the GPU to go idle. The swap chain has no frame-latency waitable object, so there is no wait of that kind to mark.

**The GPU events**, on the frame's one command list:

- `Frame`: opened in `SwapChain::BeginFrame` after the command list is reset, and closed in `SwapChain::EndFrame` just before it is closed. Everything below is inside it.
  - `Clear`: the back buffer's transition to a render target, and its clear.
  - `Renderer`: everything `Renderer::Record` records.
    - `Glyph Upload`: the copies of new glyphs into the atlas, with the atlas's `Atlas Transition` to a copy destination inside it when there are any.
    - `Atlas Transition`: the atlas back to a shader resource, when it was written this frame.
    - `Draw Backdrop`, `Draw Surfaces`, `Draw Stars`, `Draw Shapes` and `Draw Text`: the draws, grouped by pipeline. `Draw Stars` holds both the photospheres and the additive coronas. A group's event spans consecutive batches of that group, so the batches drawn in list order can show a group more than once in a frame, for instance shapes, then text, then shapes again.
  - `To Present`: the back buffer's transition back for presenting.

**The queue events**, on the direct queue: `ExecuteCommandLists` around the submission of the frame, and `Present` around the present.

**The counters**, reported once per presented frame from `Client::Redraw`:

- `DrawList.Shapes`: the DrawList's shape instances. Glyph quads are not included.
- `DrawList.Texts`: the DrawList's text runs.
- `UploadRing.UsedBytes`: the bytes of upload memory the frame took, alignment padding included.

None of these has been seen in a PIX capture yet: the tree was changed and linted on Linux, and the first build of it is CI's Debug|x64.

## Taking a capture

These steps follow PIX on Windows as Microsoft documents it. They have not been tried on this tree yet; correct them here when they are.

1. **Build Debug.** Release has no markers. `msbuild VectorZero.slnx /p:Configuration=Debug /p:Platform=x64` gives `x64\Debug\VectorZero.exe` with `WinPixEventRuntime.dll` beside it. For the tablet, build `/p:Platform=ARM64` and copy `ARM64\Debug\VectorZero.exe` and `ARM64\Debug\WinPixEventRuntime.dll` together.
2. **Launch it from PIX.** In PIX, connect to the local machine, choose Launch Win32, and set the path to the executable, the working directory, and any arguments (`--run <folder>`, `--dev`). On the ARM64 tablet, run PIX there, or connect to the tablet from PIX on another machine.
3. **A timing capture** shows the CPU events, the counters and, with GPU timings collected, the GPU events on a timeline. Launch without GPU capture, start a timing capture, use the game for a few seconds, and stop it.
4. **A GPU capture** records one frame's commands, grouped by the GPU events. Launch with "Launch for GPU capture" ticked, then take a capture.
5. **Make it draw.** The client draws only when something changes. A capture waits for the next frame, so move the pointer, tap, or let the clock tick a redraw, or nothing is captured.

## Open points for the owner

- **Shipping the DLL in Debug.** This is now live: a Debug build will not start without `WinPixEventRuntime.dll` beside the executable, so whatever copies a Debug build to the ARM64 device must carry the DLL with it. Release is settled by the decision above.
