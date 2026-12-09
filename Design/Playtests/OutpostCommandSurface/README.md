# Outpost command surface — captures and validation

9 December 2026. Baseline: `fc5fadd`. Implementation branch: `improve/outpost-command-experience`.
The design and remaining work are in [UIImprovementReview](../../UIImprovementReview.md).

These are software previews of the **game's own layout, hit testing and draw list**, using Inter in
place of Segoe UI. They are **not native D3D12/GPU screenshots**. Each image retains that notice.
The default and contextual shots run `SystemScreen` over a real `HostedRun` of the first week;
the screenshot values are produced by that run. No image fixture supplies pretend resource values.

## Before and after

Same scenario (`system-run`), size (`hd`, 1920 × 1080 at 96 dpi) and starting time.
The baseline driver was kept in a detached checkout so later edits could not change the comparison.

| Before | After |
|---|---|
| ![Previous Outpost](before-hd.png) | ![Outpost command surface](after-hd.png) |

Additional inspected states:

- [Active construction and queued Shield](after-hd-operations.png): one Operations source,
  a construction ring, waiting position and next-news forecast.
- [Facility inspection](after-hd-facility.png) and [hover disclosure](after-hover.png).
- [Resource explanation](after-resource-details.png): regional scope, usable stock, reserve and net rate.
- [Phone facility](after-phone-facility.png), [phone Operations](after-phone-operations.png),
  [collapsed Operations](after-phone-collapsed.png) and [build consequences](after-phone-build.png) and [cost/timing disclosure](after-phone-details.png).
- [1280 × 720](after-720p.png), [2560 × 1440](after-qhd.png),
  [3440 × 1440](after-ultrawide.png), and [1280 × 800 touch layout](after-touch.png).

## Reproduction

Use the dependencies and instructions in [Tools/ScreenPreview](../../../Tools/ScreenPreview/README.md).
`SCREEN_PREVIEW_FONTS` optionally points to an existing Inter font directory; no font is shipped
with the game. Captures normally land outside the repository in the ScreenPreview cache.

```sh
python3 Tools/ScreenPreview/Shoot.py --only hd-outpost qhd-outpost 720p-outpost uw-outpost touch-outpost hd-hover hd-facility p-facility hd-operations p-operations p-collapsed p-build-site p-build-details hd-resources
```

The named shots encode input actions, rather than brittle screenshot coordinates. `site:2`
activates the current hit target of the second site; `walls` activates the actual Shield target;
`hover-site:2` sends optional mouse presentation input without selecting the facility.
`advance:2` advances the hosted simulation by two minutes. It does not shorten a construction duration.

The primary desktop presets use nominal 96 dpi; the smaller touch preset uses 144 dpi. The existing
780 × 1688 phone preset is 70 mm wide and the tablet preset is 274 mm wide. Pixel dimensions alone
cannot prove physical text or target size, so the existing millimetre-based tests also remain.

## Verification

- ScreenPreview successfully built **114 portable production sources** with GCC C++23.
- The final relevant portable C++ test methods and results are recorded below after the integrated run.
  The development adapter executes the existing Microsoft unit-test source methods under Linux;
  it is supplementary evidence, not MSVC/vstest or a full Windows solution build.
- Repository project/registration checker: **13 projects clean**; all **6 planted boundary violations** rejected.
- Existing G0Report checker: **9 tests passed**.
- Pinned clang-format **18.1.8**: whole-tree check passed (**377 files**).
- `PlanetPS.hlsl` compiled with DXC **1.10.2611**, `-WX -T ps_6_0 -E main`.
  This is shader syntax validation; the project still compiles embedded shaders through its Windows build.
- Default, contextual, active/queued, hover and resource-detail images were opened and visually inspected.
  The resolution sweep also exercises the real marker/action layout calculations and routed taps.

Portable test evidence: **336/336 methods passed across 24 test files** in the full integrated run. After the final build-picker correction, **95/95 Outpost, System screen and research UI methods passed**, including a new regression that checks the benefit, details link and pinned action occupy separate visible rectangles. The union is **337 relevant methods**. This does not claim that every native Windows suite was run.

## Native and device acceptance

Windows CI on code commit `d728f7b` built **Debug x64** and **Debug ARM64** successfully. The x64
run passed **781 native tests** and the **actual VectorZero.exe application smoke** on WARP.
The full CI gate initially identified three clang-tidy findings; these were corrected without
changing behaviour, and the final gate is tracked on [PR #107](https://github.com/Zwaliebaba/VectorZero/pull/107).
Runs: [x64/tests/smoke](https://github.com/Zwaliebaba/VectorZero/actions/runs/48341982931) and
[ARM64 cross-build](https://github.com/Zwaliebaba/VectorZero/actions/runs/48342315558).


The Cloud machine is Linux. It has no MSVC v145, Windows SDK/vstest runtime, D3D12 desktop or Windows
ARM64 device. The native application was not run locally, and these images cannot establish GPU
appearance, hardware input or performance. Any later Windows CI result is recorded separately.
No claim is made that native/device/performance acceptance has passed.

Repeatable native checks use the existing solution and test commands, without lowering standards:

```powershell
msbuild VectorZero.slnx /p:Configuration=Debug /p:Platform=x64 /m /v:minimal /nologo
python Build\RunTests.py --configuration Debug --platform x64
msbuild VectorZero.slnx /p:Configuration=Debug /p:Platform=ARM64 /m /v:minimal /nologo
```

Run the existing application smoke and NativeDriver instructions in ScreenPreview's README, then
inspect an actual hardware run on desktop and Windows ARM64. Compare CPU/GPU timings at the same
resolution and maximum supported ten-site-plus-Shield state. Verify physical touch/pen, hover,
covered-target blocking, focus traversal, idle cadence and navigation before device acceptance.

## What the evidence does not imply

The world-canvas allocation and the planet's circular pixel area are different measurements.
Screenshots establish the planet's visible hierarchy; they do not prove an unmeasured area percentage.
A reported built footprint is schematic infrastructure, not an operating-output or power reading.
No new ships, facility connections, efficiency figures, staffing controls, balance or construction
rules were introduced. Proposed gameplay improvements remain separate in the review.
