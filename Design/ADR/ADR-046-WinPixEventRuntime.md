# ADR-046 — WinPixEventRuntime, for PIX event markers in the client

Status: accepted, 8 December 2026. Records a package the owner added on 8 December 2026 (commit 07c55f1, "PIX added"), under R14 and ADR-003. Amended 9 December 2026: the owner decided the open point on Release markers ("Release markers", under Decision).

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
- **Nothing uses it yet.** On 8 December 2026 no `.h` or `.cpp` in the tree includes `pix3.h` or calls a `PIX` function. This was checked with a grep over every `.h` and `.cpp` outside `packages\`.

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
  - This rests on how the MSVC linker behaves, not on a build: it records an import from a DLL only when a symbol from that DLL is referenced. So today the executable does not import `WinPixEventRuntime.dll`, even though the DLL is copied beside it.
  - From the first marker in a Debug build, the executable will not start without the DLL. A Release build starts without it while `USE_PIX` stays off there.
  - If a missing DLL should not stop the game, the DLL has to be delay-loaded (`/DELAYLOAD:WinPixEventRuntime.dll`). Nothing here does that yet.
- **No markers in Release by default.**
  - The Release configurations define neither `_DEBUG` nor `PROFILE`, so a timing capture of a Release build shows no regions.
  - Measuring in Release with markers would need `USE_PIX`, or `PROFILE`, defined for that build. That would also bring in the load-time dependency above.
- **clang-tidy cannot see `pix3.h` yet.**
  - `Build/RunClangTidy.py` adds `packages\<id>.<version>\build\native\include` for each package. This package keeps its headers in `Include\WinPixEventRuntime\` instead.
  - The first file that includes `pix3.h` will need `RunClangTidy.py` taught where the headers are, in the same change.
- **Size**, measured with `ls -l` on the downloaded and unzipped package: about 57 KB of DLL per platform, and the 173,282-byte `.nupkg` in `packages\`.

## What it forecloses

- **Hand-encoded event data on Direct3D 12 command lists and queues.** `ID3D12GraphicsCommandList::BeginEvent` and `SetMarker` with the client's own encoding are ruled out: markers go through `pix3.h`.
- **Any other marker or profiler library.** For a third-party one R14 already rules this out. This ADR also rules out a second Microsoft way of doing the same job.
- **The `_UAP` variants.** The client is a desktop Win32 program, so the targets choose the desktop DLL; the `_UAP` binaries in the package are never used.

## Open points for the owner

- **Shipping the DLL in Debug.** A Debug build with a marker in it will not start without `WinPixEventRuntime.dll` beside the executable. Whatever copies a Debug build to the ARM64 device must carry the DLL with it. Release is settled by the decision above.
