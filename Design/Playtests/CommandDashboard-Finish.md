# Native dashboard completion — D65

Acceptance follows the approved CommandDashboard concepts and the owner's native screenshot. All software redesign items are implemented. Physical ARM64 acceptance remains with the owner, who has offered a device and then deferred that test until x64 operation is established.

- [x] Native text: visible identity/time; intact status words; captions within assigned rows; scaled DirectWrite regressions, including reuse across frames.
- [x] Main map: readable local spherical worlds, ocean/cloud, rocky and icy surfaces, sunlight, atmosphere, subdued grid/stars and solar light.
- [x] Framing: Local, System and Fit activity; real positions and the fixed 35-degree orthographic camera remain. Collapsed regions have explicit world counts and leaders to their true anchors.
- [x] Tactics: route/row selection, selected-route emphasis, connected labels, overlap/count chooser, labelled offscreen destinations and persistent inspector. Actual receipt remains separate from predicted arrival.
- [x] Dashboard: consistent panel depth, icons, identity, headings, focus and primary-action hierarchy at desktop and tablet sizes.
- [x] Regions: compact summaries; complete reports, places, forces, stores and ages remain in details.
- [x] Standing orders: category navigation, retained drafts, explicit send/undo and one order per changed setting. Selecting and changing categories sends nothing.
- [x] Automated native evidence: real DirectWrite and embedded Direct3D shaders rendered through WARP, with revision/adapter/viewport/scale metadata. PNG colors are checked against GPU readback after explicit WIC format conversion.
- [x] Actual Windows x64 application: Debug and Release startup, rendered frames, navigation/zoom/developer input and clean shutdown through the real window on D3D12 WARP.
- [ ] Device evidence: native ARM64 GPU, touch/pen where present, Windows scaling and performance on the owner's device.

## Validation

The application implementation at `14279a5` passed Debug and Release builds on x64 and ARM64, and the complete native Windows x64 test suites in both configurations. All 221 selected portable regression tests passed as an additional check. Project registration, formatting and native clang-tidy gates passed. The native export correction and final edge-label placement are covered by the PR gates. The existing no-label-over-mark regression now includes offscreen labels as well.

The x64 CI smoke launches the actual `VectorZero.exe --dev --software` with an isolated saved run. It observes rendered frames with nonzero glyphs, drives its real window through Regions/Coming/Map, zoom and developer-navigation keys, and checks exit 0. `application-smoke.json` is published with the native evidence. The software adapter is explicit and requires developer mode; normal launches retain hardware selection.

The actual Debug application passed in [run 47650187233](https://github.com/Zwaliebaba/VectorZero/actions/runs/47650187233): 8 rendered frames, 7 distinct glyph counts, all 7 navigation inputs and exit 0. The final Release application and smoke harness at `f897799` passed [run 47668332177](https://github.com/Zwaliebaba/VectorZero/actions/runs/47668332177), including all native x64 test suites and dashboard captures; both platform builds, formatting, project checks and clang-tidy also passed. The harness paces inputs after continuing each debug event and requires a newly rendered frame before the next input.

Native captures use Segoe UI through DirectWrite and the shipping embedded shaders on D3D12 WARP. Review includes the reported 1916 × 1080 desktop at 150% scaling, tablet and phone sizes, local/system/activity framings, standing orders and command/ship inspectors. WARP results do not establish device performance or physical input behavior.

The first export review caught WIC substituting BGRA for the requested RGBA pixel format. The exporter now converts to the accepted format and verifies decoded PNG samples against the GPU's RGBA readback. The capture background also matches the application's navy clear color.

Native review images and their revision metadata: [PR 39 evidence branch](https://github.com/Zwaliebaba/VectorZero/tree/evidence/dashboard-pr-39). Build/test history: [PR 39](https://github.com/Zwaliebaba/VectorZero/pull/39).

The owner's subsequent planet-size and text-overlap review is covered by [PR 43](https://github.com/Zwaliebaba/VectorZero/pull/43). Displayed planets are 25% smaller, and text placement reserves their full atmospheric extent plus 1 mm. This includes signal-count badges, which use separate pick targets and leaders when displaced. Regressions compare every drawn text rectangle with actual planetary and atmospheric shapes across local/system/activity framings. The PR records its final native Debug/Release runs and current application artifacts.

## Owner's ARM64 check

Download the `VectorZero-Release-ARM64` artifact from the latest successful Release run linked in [PR 43's validation record](https://github.com/Zwaliebaba/VectorZero/pull/43), which includes the planet-size and label fixes. Extract it and, from Command Prompt in that folder, use a separate review run:

```bat
VectorZero.exe --run "%TEMP%\VectorZero-dashboard-review" --dev
```

1. Record the device model, GPU driver and Windows scaling. Check the wordmark, clock, status words and scale captions at the usual scale and one larger scale.
2. Open Map → Local, System and Fit activity. Check planet surfaces, lighting and world-count symbols. Pan/zoom with touch and pen where available; also check orientation changes and 2D/tilted mode.
3. Send a command in this separate run. Check the hollow signal, route/row/inspector selection, arrival versus confirmation and offscreen destinations. Developer controls (9) → ×60 makes travel easier to observe. Check a moving ship's route and reported versus estimated positions.
4. Change options across standing-order categories. Confirm nothing sends until Send; Undo clears all drafts. Check the touch targets and keyboard focus.
5. Report rendering/startup failures, stalls or missed input. If running under a debugger, include the application's CPU/GPU frame timings. Do not mark the device item complete until these observations are recorded.
