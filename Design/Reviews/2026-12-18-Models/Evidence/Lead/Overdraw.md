# Fragments shaded against fragments seen

The lead's count for the revision of 18 December 2026, after the owner said the renderer may be opened. **Software preview, counted on the CPU: not a GPU reading.**

**The question.** The game's lit pass has no depth pre-pass and draws its parts in the draw list's order with a depth test of less-than (`NeuronClient/MeshPipeline.cpp:488-512, 725`). A fragment that a later triangle covers is lit in full and then thrown away. How many are there?

**The method.** A scratch copy of `Tools/ScreenPreview/Render.py`, which rasterizes the same triangles in the same order against the same depth test. The copy counts every fragment of a solid that passes the depth test when it is drawn, lights nothing, and at the end counts the pixels a solid covers. [`Overdraw.diff`](Overdraw.diff) is the whole difference; the repository's file was not edited. The count of visible pixels on `p-start` is 53,078, the figure the material seat's root-cause frames report for the same draw list, which checks the counter.

**What it leaves out.** A GPU shades in 2 x 2 quads, so thin triangles cost more than their pixels; with four samples a pixel that two triangles share is shaded twice. Both raise the real figure. A GPU may also reject fragments early in ways a count in list order does not model. The glow pass is not counted.

| Frame | Fragments shaded | Pixels seen | Shaded for each seen |
|---|---:|---:|---:|
| `Gameplay/p-start`, phone, new station | 83,266 | 53,078 | 1.57 |
| `Gameplay/t-start`, tablet, new station | 357,396 | 226,990 | 1.57 |
| `Gameplay/t-week1`, tablet | 275,498 | 164,562 | 1.67 |
| `Gameplay/t-full`, tablet, full station | 167,792 | 91,581 | 1.83 |
| `Gameplay/t-full-shield`, tablet | 179,839 | 100,536 | 1.79 |
| `Gameplay/p-full`, phone, full station | 33,817 | 18,437 | 1.83 |
| `Arrival/t-arrival-05-bell-072`, tablet | 1,101,401 | 765,284 | 1.44 |
| `Arrival/t-arrival-07-side-103`, tablet | 670,398 | 390,959 | 1.72 |

**What it says.** Between 44% and 83% more lit fragments are computed than are seen: 30% to 45% of the fragments lit end hidden. Each carries the full work of a lit pixel: up to three texture reads, the star's shadow and up to eight lamps' shadows (technical report, section 4, item 6). A depth pre-pass, or drawing the parts front to back, returns that share before any new term is added to the shader, and every new term costs the same share less. It is the backlog's R2. The frame that fills the most pixels, shot 5 of the arrival, has 765,284 lit pixels on the tablet's frame: that, not the base screen, is where a per-pixel term is most expensive.
