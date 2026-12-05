# Map previews (S5.4)

These five pictures are **software previews of the map's draw list, not GPU captures.** They were made on Linux, where the game's Direct3D 12 renderer cannot run, to show the tilted map of D59 and ADR-021 before anyone has run it on a device. A real capture is owed with the owner's device run.

| File | Framing | Camera |
|---|---|---|
| `map-home-tilted.png` | Home | tilted 35° |
| `map-home-flat.png` | Home | Flat |
| `map-regions-tilted.png` | Home and Vesper | tilted 35° |
| `map-regions-flat.png` | Home and Vesper | Flat |
| `map-system-tilted.png` | Whole system | tilted 35° |
| `map-s417-desktop-legend.png` | S4.17: the owner's moment, contact 8 chosen and zoomed in, the legend open; the third pane of a desktop | tilted 35° |
| `map-s417-phone-details.png` | S4.17: the same on a phone, its Details open, the caption in a sheet at the foot | tilted 35° |

## How they were made

1. The real `GameApp::MapScreen` was compiled on Linux, with GCC 13, alongside `CommonLogic` and the portable parts of `NeuronClient`. The interface kit's text measure was a stand-in: about half an em to a character.
2. It was given a sample seat view at Tuesday 07:00, a day into the run:
   - the seat at Halla;
   - one contact in each of the four states: held, on rails, bounded, lost;
   - the Home Guard at Brask, presumed, because an order to it has landed and is unacknowledged;
   - the court ship on its way from Halla to Vesper Works at 0.3 g.
3. It drew a 1,600 × 1,000-pixel map at 6 pixels to the millimetre, on each framing, tilted and then Flat. Flat was chosen by a tap on the map's own Flat button. The draw list of the third frame was written out.
4. A short Python script drew that list with numpy and Pillow:
   - shapes by the same signed distances as `ShapePS.hlsl`;
   - spheres by the same shading, with Lambert's law and an ambient share of 0.22;
   - text in DejaVu Sans, not Segoe UI;
   - premultiplied colour blended over the theme's background, in the draw list's order.

The geometry and the placement of labels are the game's own. Not shown faithfully:
- the font;
- text alignment: button labels are drawn from the left;
- DirectWrite's text layout and the glyph atlas.

The two S4.17 pictures were made the same way, from a hand-built owner's moment (Interface.md 15) like the one `MapScreenTests` uses: Mon 07:03, you aboard the court ship on your way to Vesper Works, contact 8 burning hard and braking 1.5 million km from Vesper, contact 7 in sight further out, the Vesper Guard at Vesper Works and the Home Squadron at Halla. Contact 8 was chosen as a card would choose it, zoomed in five times with "+", and then "Legend" or "Details" was tapped.

The strip under each picture says that it is a preview.
