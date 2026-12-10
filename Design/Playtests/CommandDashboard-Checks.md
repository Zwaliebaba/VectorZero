# Command dashboard checks — 6 December 2026

D64 / ADR-025 implements the approved steel-blue concepts in the shared Windows x64/ARM64 client. The concepts were under `Mockups/CommandDashboard/` (removed on 10 December 2026; in git at `78e941f`, see `Design/Mockups/README.md`); generated software previews are development output, not shipping assets.

## Review the implementation

- The Briefing uses layered navy panels, bright blue actions and a wider decision pane. Hints wait for a request from the menu.
- Map, or the 4 key, expands the desktop/tablet chart. System fits the outer orbit. Magnified local views show spherical ocean, rock and ice materials; selecting a planet focuses its region.
- Signals and Ships start enabled. Hollow envelopes use 0.30 alpha. The transit list contains every active command and journey, including overlapping or offscreen routes; narrow screens page the list.
- Commands retain their transmission origin across movement and reload. Expected arrival remains distinct from received acknowledgement. Ship estimates follow the last received plan's acceleration and braking, with a reported-position marker and report time.
- Save format 10 stores command geometry. Format 9 is refused under ADR-006's existing MVP policy and requires a new run.

## Checks run in the Linux cloud environment

- `Build/CheckProjectFiles.py`: all 13 projects clean, including dependency boundaries and new file registration.
- `Build/CheckFormat.py` with clang-format 18.1.8: all 302 C++ files clean.
- Screen-preview build with g++ 14.2: 87 portable production sources linked. All 24 standard scenarios replayed successfully at phone, tablet and desktop sizes. The `transit` scenario sends real orders through `HostedRun`; `d-transit` also advances the simulation.
- 218 existing/new test methods executed through a local Linux assertion adapter: 66 NeuronClient, 103 GameApp, 17 CommonLogic and 32 GameLogic. These cover draw batches, layout/input, map geometry and selection, command timing/serialization, flight estimates, universe saves and hosted runs. They are a portable subset, not a VSTest execution of the full solution.
- Shape vertex/pixel shaders compiled with warnings as errors using Microsoft's DXC v1.10.2611, targeting Shader Model 6.0 for syntax validation. The shipping project still uses its existing FXCompile/Shader Model 5.0 settings.

Native MSVC v145 x64/ARM64 builds, the Windows clang-tidy gate, FXC compilation, full VSTest execution, Direct3D presentation and ARM64 device/performance checks could not run in this Linux environment. They remain required before release. No compiler setting or dependency boundary was relaxed.

Reproduce the visual scenarios with `python3 Tools/ScreenPreview/Shoot.py`; its README lists dependencies and individual shot names. Use the existing solution build and `Build/RunTests.py` for Windows validation.
