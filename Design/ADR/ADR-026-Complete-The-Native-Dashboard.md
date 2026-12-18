# ADR-026 — Complete the native dashboard

Status: accepted, 6 December 2026. Implements D65 and Archive/Interface.md 20 after the native screenshot exposed incomplete visual acceptance.

## Decision

Fix native text measurement at its boundary: clamp and round layout widths safely, and make single-line text an explicit style property shared by measurement and drawing. Add native DirectWrite regression checks for very large widths, exact-width labels and font scaling. A passing layout test with a substitute font is not native rendering evidence.

Retain the existing orthographic camera and simulation. Local framing and visible body footprints make the actual region legible. Improve the existing spherical material pipeline and solar/background layers without a new runtime dependency. Decorative detail has a bounded cost; the user's Shader Model 6.7 upgrade is preserved and applied consistently across x64/ARM64 and Debug/Release. This also sends ARM64's embedded-debug option to DXC, rather than the Shader Model 5.0 FXC compiler that rejects it. Tactical marker offsets use leaders and never modify model coordinates. A shared selection identity connects routes, markers, offscreen indicators, transit rows and the inspector.

Use the common UI kit for dashboard materials and icons. Compact the Regions ladder while keeping full information in the region detail. Filter the standing-order editor through a category index, retaining its draft collection and explicit send/undo behavior.

Add an opt-in WARP adapter and frame readback for a development-only native preview driver. It runs the real screens, DirectWrite and embedded Direct3D shaders over a real HostedRun. Native captures are labeled with adapter, size, scale and revision; they do not prove ARM GPU performance or physical input. For actual application smoke checks, `--dev --software` selects the same WARP adapter explicitly; normal launches retain hardware selection. A Windows-only development debugger launches the actual executable with an isolated saved fixture, observes rendered frames with glyphs, sends navigation/zoom/developer keys to its real HWND and checks a clean exit. This supplements offscreen captures with startup, swap-chain, message-loop and input integration checks. Device acceptance uses the owner's offered ARM64 hardware; the owner deferred that check and asked to establish x64 operation first.

## Consequences

No universe format, physics, sensor visibility, command meaning or physical input minimum changes. No third-party component ships. Rendering, input and DirectWrite changes are checked with native captures and targeted tests as well as the existing CI gates. Native presentation, WARP rendering and physical ARM device results are reported distinctly.

## Amended by SA.9

SA.9 retired the dashboard's screens (D117), on 8 December 2026, and the capture of the native dashboard had already left CI (ADR-039). The native preview driver stays a developer's tool, for the first week's screens (`Tools/ScreenPreview/README.md`).
