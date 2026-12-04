# ADR-001 — Projects, edges and namespaces

Status: accepted, 4 December 2026. Task: MvpPlan S0.2.

## Context

The MVP is one executable in which the client and the server run in the same process (MvpPlan section 1). The game is meant to become a client and a server, and the design's one hard rule about information is that a client never holds the truth of the world: it holds only what has reached its seat (GameDesign D5, D39; MvpPlan 3.5). A boundary that is only a convention while both halves share a process will not survive until they are split. The owner set the libraries on 4 December 2026: three engine libraries and three game-logic libraries, each split into shared, client-only and server-only.

## Decision

| Project | Kind | Namespace | Holds | May reference |
|---|---|---|---|---|
| `NeuronCore` | static library | `NeuronCore` | Engine code both halves use: the Windows header, the QUIC transport (ADR-003) | nothing |
| `NeuronClient` | static library | `NeuronClient` | Engine code only a client uses: the window, Direct3D 12, input, text, the interface kit | `NeuronCore` |
| `NeuronServer` | static library | `NeuronServer` | Engine code only a server uses | `NeuronCore` |
| `CommonLogic` | static library | `CommonLogic` | Game rules both halves need: time, positions, flight, light delay, the catalogue, what a place knows, the messages between the halves | `NeuronCore` |
| `GameLogic` | static library | `GameLogic` | The server's game: the world as it truly is, the event queue, sensors, fights, the scenario, saving | `CommonLogic`, `NeuronServer`, `NeuronCore` |
| `GameApp` | static library | `GameApp` | The client's game: the loop, the screens | `CommonLogic`, `NeuronClient`, `NeuronCore` |
| `VectorZero` | Windows executable | — | `wWinMain`, which runs the client and the server in one process | all six |
| `<Library>Tests` | native unit-test DLL | `<Library>Tests` | The tests of one library | its library and what that library may reference |

- **The client half never references the server half.** `GameApp` and `NeuronClient` may not reference, or put on their include path, `GameLogic` or `NeuronServer`. What the client learns of the world reaches it as messages whose types are in `CommonLogic`. Only `VectorZero` joins the two halves, and when the server moves out of process the join becomes a transport and nothing in either half changes.
- **Engine below game (R9).** No `Neuron*` library references a logic library, and no engine type names a game concept.
- **Whatever links lists every library below it.** A static library does not carry its references into a link, so `VectorZero` and each test DLL reference every library they link, and a library references every library whose headers it includes. A project never puts its own directory on its include path (AGENTS.md section 3).
- **Every library may include Windows headers** (owner's decision, 4 December 2026). There is no portable core: the server, when there is one, runs on Windows.
- **Namespaces are the project names.** The executable's code is the entry point and nothing else.
- **One test DLL per library.** Each starts with the `SuiteSmoke` placeholder AGENTS.md section 3 asks for, deleted when its first real test lands.
- **Settings.** Every project states every setting of AGENTS.md section 3 in its own file, in four configurations that differ only where section 3 allows. Two settings are added to all of them: `/utf-8`, so that source files are read as what `.editorconfig` says they are; and external headers (`TreatAngleIncludeAsExternal`, external warning level off), so that `/W4 /WX` binds the code written here and not the SDK's or a package's headers, which are included with angle brackets for that reason. The instruction-set floor of R16 is stated as `/arch` in `AdditionalOptions` on both platforms, so that the one setting allowed to differ between them differs in one place.
- **Placement** (owner's decision, 4 December 2026). Each project lives in a folder of its own name. The six libraries and the executable sit at the root; the test projects sit together under `Tests/`, as `Tests/<Library>Tests/`, so the root lists what the game is built from and nothing else. A test project's references therefore start `..\..\`, and so does its path to `packages\`.
- **Output.** Every project builds into `$(SolutionDir)$(Platform)\$(Configuration)\`, which is where CI looks for the test DLLs, with intermediates under `Intermediate\<Project>\` beneath it.

`Build/CheckProjectFiles.py` holds the table of references and fails any edge, or include directory, outside it. `.clang-tidy`'s `HeaderFilterRegex` lists every project, and the same checker fails when one is missing.

## What it forecloses

- A client that reads the world directly, even "for now" in the MVP. Anything the screens need from the server is a message type in `CommonLogic`, which costs more plumbing in the first stages than a direct call would.
- A non-Windows server without first separating the Windows-specific code from the libraries it now lives in.
- Shared code between two libraries of the same level: what both need goes below both.

## How the MvpPlan names map

`MvpPlan.md` was written for three projects. Its `Engine` is now `NeuronClient` (with `WindowsHeaders.h` in `NeuronCore`); its `Simulation` is split between `CommonLogic` (what the client also needs) and `GameLogic` (the truth); its `Client` is `GameApp`. Where a later task does not say which side a type belongs to, the rule above decides: it is in `GameLogic` if it reads the truth, and in `CommonLogic` otherwise.
