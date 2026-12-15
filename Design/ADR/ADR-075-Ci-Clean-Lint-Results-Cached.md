# ADR-075 — CI: clean lint results are cached

Status: accepted, 15 December 2026. Task: make CI faster. The owner chose it on the leader's review of the run times, with ADR-074.

## Context

A pull request that changes any header, project file, `.clang-tidy` or anything under `Build/` lints the whole tree (ADR-039): 241 files and about 2,425 s of processor time, or two jobs of about 300 s each after ADR-074. Most of those files are untouched by the change: in the tree as it stands, a median .cpp file depends on 40 of the tree's own headers, and of the headers, only `Tuning.h` reaches most of the tree (179 files); `SystemZoom.h` reaches 7, `BaseScreen.h` 9 and `Renderer.h` 3. A file linted clean against the same source, the same headers, the same command line and the same toolchain is clean again.

## Decision

- **A file found clean is not linted again while its key holds.** `RunClangTidy.py --cache-in` reads the keys of files found clean, and `--cache-out` writes them. A key is a SHA-256 of:
  - the clang-tidy version, `.clang-tidy`, `RunClangTidy.py` itself, the `INCLUDE` variable (which names the toolset's and the SDK's versioned folders) and the runner image's name and version;
  - the file's command line, which names each package by its versioned folder;
  - the file and every header of this tree it includes, transitively. Quoted includes are looked up beside the including file and then in the command's `/I` folders, angled ones in the `/I` folders. A header found in a `/imsvc` folder or under `packages/` is somebody else's, named by its version, and not followed. Includes are followed whether or not they are compiled in, which can only add to a key. The generated shader headers are files of the tree and are followed.
- **A file with no key is always linted.** That is a file with an include that names a macro, which cannot be followed; the tree has none today.
- **Only clean results are kept.** A file with a finding is linted on every run until it is clean. `--cache-out` carries over the restored keys of the tree's other files, so a run that lints a few files does not leave the next run a cache of those few.
- **Main is the safety net.** A push to main reads no cache: it lints every file afresh and writes the keys that the pull requests read. A key that missed something it should have named therefore shows on main, right after the merge, as an ARM64-only break does (ADR-039). Pull requests and manual runs read the cache.
- **In CI** each lint job restores `tidy-clean-<job>-` (its own branch's latest, then main's), lints, and saves under its run's own key, even after a finding.

The keys cost about 5 s for the whole tree.

## What this forecloses

- **A cache of findings.** Nothing but "clean" is remembered, so the cache can hide no finding: at worst a stale key hides a new finding until main lints the tree.
- **Following system headers.** A toolset, SDK or package update reaches every key through `INCLUDE`, the image version or the versioned folders, not through the headers' contents.
- **Reading the cache on main.** Main pays the whole-tree lint so that the cache is checked.

## Amends

- ADR-039's clang-tidy on a pull request: the whole-tree lint skips files clean under the same key.
