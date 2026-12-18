# System view mockups (D200)

Renders the proposed 3D system view of `Design/Game/System-Map-Look.md` 2.18 as still pictures, for the owner's review. They are mockups, not the game: nothing here is linked into it, and the game's renderer will draw the view its own way once the design is approved.

```sh
python3 Tools/SystemViewMockup/Mockup.py /tmp/VectorZeroSystemViewMockups
```

It needs Python 3.10 or later, numpy and Pillow, and the Inter font (`fonts-inter`), as `Tools/ScreenPreview` does. This is a development tool, so R14 does not bind it.

What it draws:

- **Valen's layout on day 2 at 08:26,** 48,360 s into the run, from `CommonLogic::MakeValen`'s positions, written into the script. Only what the seat knows is drawn, so the raiders' base, which the seat does not know on day 2, is not (D58).
- **A perspective camera** looking at a focus on the plane, tilted from the plane's normal and turned about it.
- **2.18's size rule:** 5 mm × (R / R_sun)^0.42 × (S_ref / S)^(1/3), with S the map scale in metres per millimetre at the focus. A body under 0.6 mm is drawn as a point marker.
- **Lit sphere impostors** on the world normal, lit from the star's true direction (D189, D193), with a faint 4% ambient term on the night side, and simplified versions of `PlanetPS.hlsl`'s palettes.
- **Orbit rings** that fade by their size on the screen.
- **The star:** a limb-darkened disc with a glow, or its light at the edge it lies beyond when it is off the view.
- **A procedural nebula and starfield.**
- **Compact tags,** placed greedily.

It prints each view's scale and every body's drawn radius in millimetres.

The D200 concepts are [recorded in Git](https://github.com/Zwaliebaba/VectorZero/blob/c7a5750be499171e754f780fe4317bb2b46d8039/Design/Mockups/D200/). Current player screen previews are indexed in [Mockups](../../Design/Mockups/README.md).
