# ADR-074 — CI: the lint's parts by weight, the setup's caches, and what is cancelled

Status: accepted, 15 December 2026. Task: make CI faster. On the leader's review of the run times, the owner chose this change, together with a cache of clean lint results that a separate ADR records.

## Context

These are wall-clock step times from `gh api repos/{owner}/{repo}/actions/runs/<id>/jobs`, from pull request run 49613530142 (C-20, which changed headers and so linted the whole tree) and push run 49587602137 on main.

| Job | Pull request | Main |
|---|---|---|
| clang-tidy 2/2 | 413 s, of which the lint is 347 s | 436 s, of which the lint is 365 s |
| build shape and clang-tidy 1/2 | 306 s, of which the lint is 216 s | 346 s, of which the lint is 261 s |
| x64 logic 1/2 | 296 s: build 88 s, tests 170 s | 234 s |
| x64 app | 216 s: build 118 s, tests 34 s, smoke 27 s | 263 s |
| ARM64 | not run | 218 s: build 183 s |
| whole run, wall clock | about 7 min | about 7.5 min |

Four things set the time.

- **The second half of the lint is the critical path.** The halves were dealt by path. Main's run measured 1,422 s of processor time in one half and 1,003 s in the other, since the heavy files fell unevenly: `SystemScreenTests.cpp` 69 s, `World.cpp` 58 s and `Renderer.cpp` 83 s, against a median of a few seconds.
- **Every Windows job sets itself up for 35 to 50 s.** The checkout takes 10 to 15 s (the lint jobs fetched the whole history), the NuGet restore 9 to 15 s, and the lint jobs' shader compile 19 to 22 s. None of it changes between runs unless its inputs do.
- **The logic legs are bounded by one test, not by their split.** `TheDelayAtTessalyKeepsItsMeasuredCount` took 114 s on main and 162 s on the pull request, alone in its shard. Balancing the two logic legs by duration would save under 30 s, and it would need both legs to read the same durations to keep their parts disjoint and whole. It is not done.
- **Cancelling cost main its check.** The group was the workflow and the ref, so a Release dispatched on main for a device (runs 49570610849 and 49615264717) cancelled main's own push run of the same minute (49570574676 and 49615228912). Those two merges never had main's Debug ARM64 build or the sweeps.

## Decision

- **The lint's parts are packed by weight.** `Build/ClangTidyWeights.json` holds each file's seconds from main's whole-tree run 49587602137. `RunClangTidy.py --part K/N` packs the files heaviest first onto the lightest part, ties broken by path. A file the weights do not name weighs their median. The two halves of that run now weigh 1,213 s each.
  - The weights are committed, not read from a cache, so both jobs pack the same tree the same way. The parts stay disjoint and whole whatever the weights say; stale weights only unbalance them.
  - Within a job the heaviest files start first, so no long file starts last and runs alone at the end.
  - Each job uploads what it measured (`clang-tidy-seconds-K`, from `--weights-out`). To refresh the weights, merge the two files of a whole-tree run on main into `Build/ClangTidyWeights.json`.
  - A change to the weights alone does not make a pull request lint the whole tree.
- **The setup is cached.**
  - The NuGet `packages` folder is cached on the hash of every `packages.config`; a hit skips the restore, in the Windows legs and the lint jobs. The cache leaves out the C++/WinRT projection that the lint generates into the CppWinRT package's folder from the runner's Windows SDK, so a new image never lints against an older SDK's projection.
  - The lint jobs cache the generated shader headers (the `CompiledShader` folder of NeuronClient) on the hash of the shaders and `NeuronClient.vcxproj`; a hit skips the shader compile.
  - The lint jobs check out two commits deep. A pull request's checkout is its merge commit, whose first parent is the base, so `--changed-since` needs nothing older; main and a manual run diff nothing.
- **Only a pull request's runs are cancelled.** The group is the workflow, the event and, for a push, the commit, or otherwise the ref. A newer push to a pull request cancels its older run. Every push to main keeps its own run, and a manual run never cancels a push run.

## Expected effect

On a whole-tree lint each half is about 300 s of lint and about 40 s of setup, so the lint jobs finish with the logic leg or within a minute of it rather than two minutes after. A pull request that changes no header lints only its .cpp files, as before (ADR-039), and is then bounded by the logic leg, about 4.5 to 5 minutes. The measured figures are added here after the first runs.

## What this forecloses

- **Balancing the logic legs by duration.** It is left until the one long test stops bounding them.
- **A third lint part.** It would bring a whole-tree lint under the logic leg, for one more Windows runner on every run. The cache of clean results makes the whole-tree lint rare on a pull request instead.
- **Cancelling main's runs to save runner time.** A merge that is never checked on main is the cost; it is not paid.

## Amends

- ADR-053's `--part K/N`, which dealt the files by path.
- ADR-039's single concurrency group, which cancelled any older run on the same ref.
