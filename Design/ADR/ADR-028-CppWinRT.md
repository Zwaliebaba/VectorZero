# ADR-028 — C++/WinRT, for calling Windows Runtime APIs from the client

Status: accepted, 7 December 2026. Records a package the owner added on 6 December 2026 (commit e92ac04, "Solution Cleanup"), under R14 and ADR-003.

The number is 028, not 027: `Archive/Tutorial.md` and `MvpPlan.md` S4.20 already reserve ADR-027 for the tutorial's engineering choices.

## Context

ADR-003 amended R14: a package whose owner on nuget.org is Microsoft is allowed, and each one comes in by an ADR, at an exact version, in the `packages.config` of every project that compiles or links against it. It named C++/WinRT as an example of an allowed package; it did not add it.

On 6 December 2026 the owner added `Microsoft.Windows.CppWinRT` to every project in the solution, to call Windows Runtime APIs from the client. Which APIs is not yet decided. On 7 December 2026 the owner decided to keep the package and to record it here.

## Decision

- **The package** is `Microsoft.Windows.CppWinRT`, version **3.1.261203.4**, restored with the others into `packages\` by `msbuild VectorZero.slnx /t:Restore /p:RestorePackagesConfig=true` (ADR-003). Its `.nuspec` names Microsoft as author and owner, and it is MIT-licensed.
- **What it is for:** calling Windows Runtime APIs from the client. The APIs are not chosen; the first task that calls one names it, and says in its report which project the call lives in.
- **Where it is pinned:** all thirteen projects, each with a `packages.config` entry, the package's `.props` import at the top of the `.vcxproj`, its `.targets` import in `ExtensionTargets`, and the two `EnsureNuGetPackageBuildImports` checks:
  - the libraries `NeuronCore`, `NeuronClient`, `NeuronServer`, `CommonLogic`, `GameLogic` and `GameApp`;
  - the executable `VectorZero`;
  - the test DLLs `NeuronCoreTests`, `NeuronClientTests`, `NeuronServerTests`, `CommonLogicTests`, `GameLogicTests` and `GameAppTests`.

  The imports carry no configuration or platform condition, so Debug and Release, and x64 and ARM64, receive the same settings from it (AGENTS.md section 3).
- **Nothing uses it yet.** *Until ADR-048, 9 December 2026: `NeuronClient/Window.cpp` reads Windows' interaction mode through it, and `Build/RunClangTidy.py` generates the projection for the lint.* On 7 December 2026 no `.h` or `.cpp` in the tree includes a `winrt/` header or names `winrt::` (checked with a grep over every `.h` and `.cpp` outside `packages\`).

## What it buys

- Windows Runtime APIs from standard C++, through headers generated from the Windows SDK's own metadata, with no language extension: no C++/CX, no `/ZW`.
- Reference-counted WinRT objects and coroutine-based asynchronous calls, so a call to an asynchronous Windows API does not need hand-written COM.
- Nothing to ship: the package is a build tool and a set of MSBuild rules, and its targets copy no file beside the executable for a project of this kind (they copy a `.winmd` only for a project that authors its own Windows Runtime components, which none does).

## What it costs

Read from the package's own `build\native\Microsoft.Windows.CppWinRT.props` and `.targets`, as downloaded from nuget.org on 7 December 2026, not measured in a build:

- **A generation step in every project that imports it.** Before compiling, the targets run `cppwinrt.exe` over the Windows SDK's metadata and write the projection headers into `$(IntDir)Generated Files\`, which they add to the include path. Today that runs in all thirteen projects, whether or not they use it. Its cost in build time has not been measured.
- **`/bigobj` on every translation unit** of every importing project, appended after the project's own settings.
- **`WindowsApp.lib` on the link line** of every importing project that links: the executable and the six test DLLs.
- **No change to the language standard.** The `.props` sets `stdcpp17` and the `.targets` add `/await:strict` only where a project states no standard; every project here states `stdcpplatest` (AGENTS.md section 3), so neither applies.
- **clang-tidy cannot see the projection yet.** The headers exist only after a build has generated them, in each project's intermediate folder. `Build/RunClangTidy.py` adds `packages\<id>.<version>\build\native\include` for each package, and this package has no such folder; the lint job restores and compiles shaders but builds nothing. The first file that includes a `winrt/` header will need `RunClangTidy.py` and the lint job taught where the headers are, in the same change.
- **Size**, measured: the `.nupkg` is 625,013 bytes (SHA-256 `b4ed7506ff6feb92019a8a372e37f42b7313b2f7944aa298f18e788d67ac7db2`), and `cppwinrt.exe` inside it is 1,298,712 bytes, both read with `ls -l` on the downloaded and unzipped package. None of it ships.

## What it forecloses

- C++/CX, and hand-written WRL calls to Windows Runtime interfaces, as the way the client calls Windows Runtime APIs. WRL's `ComPtr` stays the COM smart pointer for Direct3D (R12); this ADR does not change that.
- Any non-Microsoft projection of the Windows Runtime.

## Open points for the owner

- **Narrowing the pins.** R14 says a package is pinned in each project that compiles or links against it. The package is for the client, yet it is pinned in the server-half projects `NeuronServer` and `GameLogic`, in the shared `NeuronCore` and `CommonLogic`, and in every test DLL, and so far nothing compiles against it anywhere. Narrowing it to the client projects that call Windows Runtime APIs, and their test DLLs, is left to the owner; this ADR records the pins as they are.
- **Which APIs**, and so which project owns the first call: `NeuronClient` if it is engine code, `GameApp` if it is game code (R9).
