# ADR-007 — Text through DirectWrite and a glyph atlas

Status: accepted, 4 December 2026. Written with stage 2 of the MVP plan (S2.2).

## Context

The interface is mostly text: the desk, the ledgers, the reports and the labels on the map. MvpPlan 3.9 asks for text laid out and wrapped by DirectWrite, in Segoe UI, and drawn as quads from an R8 glyph atlas by a pipeline of our own, beside the shapes pipeline. The plan named Direct2D on a WIC bitmap as the way to rasterise a glyph. The owner chose DirectWrite's own glyph-run analysis instead, on 4 December 2026. It rasterises straight to coverage, so Direct2D, WIC and the libraries they need (`d2d1`, `windowscodecs`) are never linked. MvpPlan 3.9 and S2.2 are amended in the same change.

## Decision

**Layout.**

- One `IDWriteTextLayout` per piece of text, style and wrapping width, made from an `IDWriteTextFormat` per size, weight and alignment.
- The face is Segoe UI, which ships with Windows.
- Sizes are in pixels. A DIP is one pixel here, because the interface kit has already turned millimetres into pixels (ADR-008).
- A layout lives as long as it is used in consecutive frames. One that a frame did not use is released at the start of the next.
- The interface kit measures text through the same layouts, so a measured string and a drawn one wrap at the same places.

**Collection.** `TextSystem` hands each layout a text renderer of its own, `GlyphRunCollector`, which receives every glyph run DirectWrite draws. Pixel snapping is on, so each line's baseline lands on a whole pixel. Underlines, strikethroughs and inline objects are not used.

**Rasterisation.**

- A glyph not yet in the atlas is rasterised by `IDWriteFactory2::CreateGlyphRunAnalysis` with:
  - the rendering mode `NATURAL_SYMMETRIC`;
  - natural measuring;
  - grayscale antialiasing;
  - an origin at one of four quarter-pixel offsets.
- A glyph is keyed by its font face, glyph index, size in 1/64 pixel, quarter-pixel step and sideways flag. Its quad goes on the whole pixel below its pen.
- The coverage is read as a `DWRITE_TEXTURE_ALIASED_1x1` texture: one byte a texel, copied into the atlas as it is. Despite its name, this is the texture a grayscale analysis gives its antialiased coverage through, and Skia's DirectWrite scaler reads it the same way ("DWRITE_TEXTURE_ALIASED_1x1 is now misnamed, it must also be used with grayscale", `SkScalerContext_win_dw.cpp`).
- A grayscale analysis has no `DWRITE_TEXTURE_CLEARTYPE_3x1` texture. The first version of this ADR read that one, three bytes a texel averaged to one, and the first run on x64 drew no text at all: every glyph came back with nothing to draw, so the shapes appeared and every label was missing.

**The atlas.**

- One `R8_UNORM` texture, 2048 × 2048 texels, packed in shelves with a one-texel gap.
- Glyphs are never evicted one at a time. When a frame's glyphs no longer fit, the atlas is cleared and filled again from that frame's text alone. A glyph that still does not fit is left out of that frame rather than drawn from a stale slot.
- New glyphs reach the texture by `CopyTextureRegion` from the frame's upload ring, at the 256-byte row pitch and 512-byte placement that D3D12 requires.

**The pipeline.**

- A glyph is a quad on whole pixels, exactly as large as its rectangle in the atlas.
- The pixel shader reads its one texel with `Load`, with no sampler and no filtering, and multiplies the premultiplied colour by it.
- Shapes and text share one root signature and one blend state: premultiplied alpha, with `ONE` and `INV_SRC_ALPHA`.

**What a frame costs is measured, not assumed.** The client times each frame on the CPU and, through timestamp queries, on the GPU. It shows both on the workbench beside the glyph count, and writes them to the debugger (`OutputDebugStringW`). This ADR quotes no figure, because none has been measured yet. S2.2's run records the frame time with 2,000 glyphs on screen, on x64 and on the tablet, and that figure is added here when it has been measured.

## What it costs

- **Grayscale only.** ClearType's subpixel colour fringes are not drawn. They would be wrong on a tablet that is turned, and wrong over anything but an opaque background.
- **Blending is in the back buffer's encoding,** which is not sRGB, so light text on the dark theme reads slightly thinner than DirectWrite's own rendering would draw it. If the run shows that it matters, the fix is a contrast curve on the coverage, not a change of format.
- **Text does not scale as a picture.** A change of size is a new layout and new glyphs. Zoomed labels on the map (stage 5) are re-laid out at each size, not stretched.
- **Every new glyph is one copy,** each with its own 256-byte-aligned rows. The first frame of a new size costs more than the frames after it.

## What it forecloses

- Direct2D and WIC: they are not linked, and nothing in the tree may draw through them.
- Sampled or filtered text, and glyphs placed at fractional vertical positions.
- Fonts other than those installed with Windows (R14 covers fonts as content, and the owner approves any).

## Amended

**9 December 2026: the frame line only when asked.** The client wrote each frame's CPU and GPU time and glyph count to the debugger on every frame, which flooded the debugger's output. It now writes that line, in the same format, only under the launch option `--frame-log` (`LaunchOptions::frameLog`), which the application smoke test passes so that it can count frames and glyphs (`Tools/ScreenPreview/README.md`). An ordinary run, under the debugger or not, writes nothing a frame. The workbench still shows both times and the glyph count, from the same `FrameStats`, and PIX markers (ADR-046) time frames for performance work.
